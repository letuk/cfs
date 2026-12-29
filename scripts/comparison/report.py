"""Run reccmp for the built targets and write an overview of all of them.

For each target in reccmp-project.yml with a build in build/<target>/ this writes
<target>.html (searchable differences), .json and .log to build/reports.
index.html and OVERVIEW.md there summarize all targets. Targets that were not
selected keep the results of their last run.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import datetime
import hashlib
import html
import json
from pathlib import Path
import subprocess
import sys

from reccmp.formats import detect_image
from reccmp.project.config import BuildFile, BuildFileTarget, ProjectFile, UserFile, UserFileTarget
from reccmp.types import EntityType

import assembler_symbols

ROOT = Path(__file__).resolve().parents[2]
ORIGINAL = ROOT / "original"
BUILD = ROOT / "build"
REPORTS = BUILD / "reports"
RECCMP = ROOT / ".venv/Scripts/reccmp-reccmp.exe"
TITLE = "Combat Flight Simulator reconstruction"
NOTE = ("Functions counts what reccmp pairs with a rebuilt function. "
        "It does not measure the reconstructed share of the binary. "
        "Effective also counts functions that differ only in ways reccmp considers equivalent.")
GROUPS = (("Host and simulation", ("src/COMBATFS", "src/sim")), ("Modules", ("src/modules",)), ("Gauges", ("src/gauges",)))
COLUMNS = (("Code bytes", "code"), ("Functions", "functions"), ("Exact", "exact"), ("Effective", "effective"),
           ("Open", "open"), ("Average match", "average"), ("Compared", "date"))

STYLE = """
:root { color-scheme: light dark; --line: #8884; --bar: #2e9e5b; --rest: #8883; }
body { font: 15px/1.4 system-ui, sans-serif; max-width: 72em; margin: 2em auto; padding: 0 1em; }
h1 { margin-bottom: .2em; }
.note, small { opacity: .75; }
table { border-collapse: collapse; width: 100%; font-variant-numeric: tabular-nums; }
th, td { border-bottom: 1px solid var(--line); padding: .4em .7em; text-align: right; white-space: nowrap; }
th:first-child, td:first-child, th:nth-child(2), td:nth-child(2) { text-align: left; }
.group th { padding-top: 1.6em; font-size: 1.1em; }
tfoot td { font-weight: 600; }
.bar { display: inline-block; width: 9em; height: .7em; margin-right: .6em; border-radius: .35em; overflow: hidden; background: var(--rest); }
.bar i { display: block; height: 100%; background: var(--bar); }
"""


def find_original(target):
    """Find the retail image by name and verify its hash."""
    for path in sorted(ORIGINAL.rglob(target.filename)):
        if hashlib.sha256(path.read_bytes()).hexdigest() == target.hash.sha256:
            return path
    return None


def write_paths(targets, originals):
    """Write the local reccmp files and return the targets with a complete build."""
    UserFile(targets={name: UserFileTarget(path=path) for name, path in originals.items() if path}
             ).write_file(ROOT / "reccmp-user.yml")
    built = {}
    for name, target in targets.items():
        image, pdb = BUILD / name / target.filename, BUILD / name / f"{name}.pdb"
        if image.is_file() and pdb.is_file():
            built[name] = BuildFileTarget(path=image, pdb=pdb)
    BuildFile(project=ROOT, targets=built).write_file(ROOT / "reccmp-build.yml")
    BuildFile(project=ROOT, targets=built).write_file(BUILD / "reccmp-build.yml")
    return built


def compare(name):
    """Return whether reccmp succeeded. Its output goes to the log."""
    outputs = {kind: REPORTS / f"{name}.{kind}" for kind in ("html", "json")}
    for path in outputs.values():
        path.unlink(missing_ok=True)
    command = [str(RECCMP), "--target", name, "--no-color"]
    for kind, path in outputs.items():
        command += [f"--{kind}", str(path)]
    result = subprocess.run(command, cwd=BUILD, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    (REPORTS / f"{name}.log").write_bytes(result.stdout)
    return result.returncode == 0 and all(path.is_file() for path in outputs.values())


def summarize(name, target, original):
    """Collect the numbers of one target, or None for the scores without a report."""
    row = {"name": name, "file": target.filename, "source": target.source_root[0].as_posix(),
           "code": next(iter(detect_image(original).sections)).virtual_size if original else 0, "functions": None}
    path = REPORTS / f"{name}.json"
    if path.is_file():
        report = json.loads(path.read_bytes())
        entries = [entry for entry in report["data"]
                   if entry["type"] == EntityType.FUNCTION.value and entry.get("recomp") and not entry.get("stub")]
        row.update(functions=len(entries), exact=sum(entry["matching"] == 1 for entry in entries),
                   effective=sum(entry["matching"] == 1 or bool(entry.get("effective")) for entry in entries),
                   score=sum(entry["matching"] for entry in entries),
                   date=datetime.datetime.fromtimestamp(report["timestamp"]).strftime("%Y-%m-%d %H:%M"))
    return row


def percent(value, total):
    """Round down, so that only complete targets show 100%."""
    return f"{int(1000 * value / total + 1e-6) / 10:.1f}%" if total else "-"


def cells(row):
    """Format the columns of one row."""
    if row["functions"] is None:
        return [f"{row['code']:,}" if row["code"] else "-"] + ["-"] * (len(COLUMNS) - 1)
    values = dict(row, code=f"{row['code']:,}", open=row["functions"] - row["effective"],
                  average=percent(row["score"], row["functions"]))
    return [str(values[key]) for _, key in COLUMNS]


def write_overview(rows):
    stamp = datetime.datetime.now().strftime("%Y-%m-%d %H:%M")
    titles = [title for title, _ in COLUMNS]
    compared = [row for row in rows if row["functions"] is not None]
    total = {key: sum(row[key] for row in compared) for key in ("code", "functions", "exact", "effective", "score")}
    total["date"] = ""

    markdown = [f"# {TITLE}", "", f"Generated {stamp}. {NOTE}"]
    body = []
    for group, sources in GROUPS:
        members = [row for row in rows if row["source"].startswith(sources)]
        if not members:
            continue
        markdown += ["", f"## {group}", "", "| Target | Exact share | " + " | ".join(titles) + " |",
                     "| --- |" + " ---: |" * (len(titles) + 1)]
        body.append(f"<tr class='group'><th colspan='{len(titles) + 2}'>{group}</th></tr>")
        for row in members:
            values = cells(row)
            name, file = html.escape(row["name"]), html.escape(row["file"])
            if row["functions"] is None:
                share, bar = "not compared", "<small>not compared</small>"
                markdown.append(f"| {row['file']} | {share} | " + " | ".join(values) + " |")
                link = file
            else:
                share = percent(row["exact"], row["functions"])
                markdown.append(f"| [{row['file']}]({row['name']}.html) | {share} | " + " | ".join(values) + " |")
                bar = f"<span class='bar'><i style='width:{share}'></i></span>{share}"
                link = f"<a href='{name}.html'>{file}</a>"
            body.append(f"<tr><td>{link}</td><td>{bar}</td>" + "".join(f"<td>{value}</td>" for value in values) + "</tr>")
    share, values = percent(total["exact"], total["functions"]), cells(total)
    markdown += ["", f"Total: {total['exact']} of {total['functions']} functions exact ({share}), "
                     f"average match {percent(total['score'], total['functions'])}."]
    (REPORTS / "OVERVIEW.md").write_text("\n".join(markdown) + "\n", encoding="utf-8")

    (REPORTS / "index.html").write_text(
        f"<!doctype html>\n<html lang='en'><meta charset='utf-8'><title>{TITLE}</title><style>{STYLE}</style>\n"
        f"<h1>{TITLE}</h1><p class='note'>Generated {stamp}. {NOTE}</p>\n<table><thead><tr><th>Target</th><th>Exact share</th>"
        + "".join(f"<th>{title}</th>" for title in titles) + "</tr></thead>\n<tbody>" + "\n".join(body)
        + f"</tbody>\n<tfoot><tr><td>Total</td><td><span class='bar'><i style='width:{share}'></i></span>{share}</td>"
        + "".join(f"<td>{value}</td>" for value in values) + "</tr></tfoot></table></html>\n", encoding="utf-8")


def main():
    targets = ProjectFile.from_file(ROOT / "reccmp-project.yml").targets
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("targets", nargs="*", type=str.upper, metavar="TARGET",
                        help=f"any of {', '.join(targets)} (default: all built targets)")
    args = parser.parse_args()
    if unknown := [name for name in args.targets if name not in targets]:
        parser.error(f"unknown target {', '.join(unknown)}; known: {', '.join(targets)}")

    REPORTS.mkdir(parents=True, exist_ok=True)
    originals = {name: find_original(target) for name, target in targets.items()}
    built = write_paths(targets, originals)
    failed = False
    selected = []
    for name in args.targets or targets:
        if not originals[name]:
            print(f"{name}: no {targets[name].filename} with the expected hash in original/", file=sys.stderr)
        elif name not in built:
            print(f"{name}: not built, run build.cmd {name}", file=sys.stderr)
        else:
            selected.append(name)
            continue
        failed = True

    # reccmp reads annotations from C and C++ only.
    for name in selected:
        source = ROOT / targets[name].source_root[0]
        if any(source.rglob("*.asm")):
            assembler_symbols.main(name, source, BUILD / name / "assembler.csv")

    with ThreadPoolExecutor(4) as pool:
        for name, succeeded in zip(selected, pool.map(compare, selected)):
            if not succeeded:
                print(f"{name}: reccmp failed, see build/reports/{name}.log", file=sys.stderr)
                failed = True

    rows = [summarize(name, target, originals[name]) for name, target in targets.items()]
    write_overview(rows)
    for row in rows:
        if row["name"] in selected and row["functions"] is not None:
            print(f"{row['name']:9} {row['exact']:4} of {row['functions']:4} exact, average {percent(row['score'], row['functions'])}")
    print("Overview: build/reports/index.html")
    return failed


if __name__ == "__main__":
    sys.exit(main())
