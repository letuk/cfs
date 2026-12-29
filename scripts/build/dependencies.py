"""Emit NMAKE rules for transitive project includes from the module build directory."""
from functools import cache
from pathlib import Path
import os
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
SDK = ROOT / "include"
INCLUDE = re.compile(r'^\s*#\s*include\s*(?:"([^"]+)"|<(fs6/[^>]+)>)', re.M)
ASSEMBLER_INCLUDE = re.compile(r"^\s*INCLUDE\s+(\S+)()", re.M | re.I)
ASSEMBLER = (".asm", ".inc")


@cache
def includes(path):
    result = []
    pattern = ASSEMBLER_INCLUDE if path.suffix in ASSEMBLER else INCLUDE
    for local, public in pattern.findall(path.read_text(encoding="utf-8")):
        if public:
            header = SDK / public
        else:
            header = path.parent / local
            if not header.is_file():
                header = source / local
            if path.suffix in ASSEMBLER and not header.is_file():
                header = SDK / local
        if not header.is_file():
            raise FileNotFoundError(f"{path}: missing {local or public}")
        result.append(header.resolve())
    return result


def dependencies(unit):
    pending, visited = [unit], set()
    while pending:
        path = pending.pop()
        if path not in visited:
            visited.add(path)
            pending.extend(includes(path))
    return sorted(os.path.relpath(path) for path in visited)


def common_objects(units, order_file):
    """Keep VC5 COMMON storage after regular .bss while controlling its order.

    LINK /ORDER moves named COMMON symbols ahead of all ordinary .bss.
    Without /ORDER it allocates them in reverse object and COFF symbol order.
    Compile each tentative definition separately to avoid the compiler's
    symbol-table ordering. The original C files retain ownership and types.
    """
    definitions = {}
    for unit in units:
        headers = []
        for number, line in enumerate(unit.read_text(encoding="utf-8").splitlines(), 1):
            line = line.strip()
            if not line or line.startswith("//"):
                continue
            if match := re.fullmatch(r'#include "([^"]+)"', line):
                header = unit.parent / match[1]
                if header.is_file():
                    line = f'#include "{header.relative_to(source).as_posix()}"'
                headers.append(line)
                continue
            match = re.fullmatch(
                r"(?!extern\b|static\b|typedef\b)\w+(?:\s+\w+)*?\s*\**\s+\b(\w+)(?:\[\w+\])?;",
                line,
            )
            if not match or match[1] in definitions:
                raise ValueError(f"{unit}:{number}: expected one unique C data definition")
            definitions[match[1]] = (unit, headers.copy(), number, line)

    order = order_file.read_text().split()
    if sorted(order) != sorted(definitions):
        raise ValueError(f"{order_file}: list every COMMON variable exactly once")
    for symbol in reversed(order):
        unit, headers, number, line = definitions[symbol]
        generated = Path(f"common_{symbol}.c")
        filename = Path(os.path.relpath(unit)).as_posix()
        text = "\n".join([*headers, f'#line {number} "{filename}"', line, ""])
        if not generated.exists() or generated.read_text() != text:
            generated.write_text(text)
        yield generated, unit


if __name__ == "__main__":
    target = sys.argv[1]
    makefile = ROOT / "scripts/build" / (target + ".mak")
    manifest = makefile.read_text()
    source = Path(re.search(r"^SOURCE=(.+)$", manifest, re.M)[1]).resolve()
    units = {}
    # Only indented entries in the object list, never generated .obj targets.
    objects = re.findall(r"^[ \t]+(\w+)\.obj\b", manifest, re.M)
    common = re.search(r"^COMMON_UNITS=(.+)$", manifest, re.M)
    common_units = common[1].split() if common else []
    for path in source.rglob("*"):
        if path.suffix in (".c", ".cpp", ".asm") and path.stem in objects + common_units:
            if path.stem in units:
                raise ValueError(f"Duplicate object name: {path} and {units[path.stem]}")
            units[path.stem] = path

    rules = []
    sources = [(units[name], units[name]) for name in objects]
    if common_units:
        order = Path(re.search(r"^COMMON_ORDER=(.+)$", manifest, re.M)[1])
        parts = list(common_objects([units[name] for name in common_units], order))
        rules.append("COMMON_OBJECTS=" + " \\\n    ".join(f"{p.stem}.obj" for p, _ in parts))
        sources.extend(parts)
    for compilation, unit in sources:
        deps = dependencies(unit)
        if compilation != unit:
            deps.append(compilation.name)
        deps.extend("$(BUILD)\\" + filename for filename in
                    (makefile.name, "common.mak", "environment.cmd", "dependencies.py"))
        rules.append(f"{compilation.stem}.obj: " + " \\\n    ".join(deps))
        if unit.suffix == ".asm":
            rules.append(f"\tml $(AFLAGS) /Fo$@ {os.path.relpath(unit)}")
        else:
            rules.append(f"\tcl $(CFLAGS) /Fo$@ {os.path.relpath(compilation)}")
    Path("dependencies.mak").write_text("\n".join(rules) + "\n")
