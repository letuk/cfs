"""Assemble one unit and compare its code and initialized data with the retail image.

The object keeps the retail order, so one GLOBAL or FUNCTION annotation fixes the address
of each section. Bytes covered by relocations are compared through the annotated addresses
of the symbols. No link is required.
"""

import argparse
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import uuid
from contextlib import contextmanager

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from reccmp.formats import detect_image

ROOT = Path(__file__).resolve().parents[2]
ANNOTATION = re.compile(r"^(?:;|//) (?:FUNCTION|GLOBAL): (\w+) (0x[0-9a-f]+)\n([^\n]*)", re.M)


def annotations(target, source):
    """Map every annotated name of the module to its retail address."""
    result = {}
    for path in source.rglob("*"):
        if path.suffix not in (".asm", ".inc", ".c", ".cpp") or "reference" in path.parts:
            continue
        for module, address, line in ANNOTATION.findall(path.read_text(encoding="utf-8")):
            if module != target:
                continue
            if path.suffix in (".c", ".cpp"):
                line = re.split(r"[(=;[]", line.replace("__declspec(dllexport)", ""))[0]
                name = re.findall(r"\w+", line)[-1]
            else:
                name = re.match(r"(?:COMM (?:C )?)?(\w+)", line)[1]
            result[name] = int(address, 16)
    return result


def undecorate(name):
    return re.sub(r"@\d+$", "", name.removeprefix("__imp_").removeprefix("_"))


@contextmanager
def temporary_directory(prefix):
    """Create a normal directory; TemporaryDirectory's private DACL blocks ML.EXE."""
    directory = Path(tempfile.gettempdir()) / (prefix + uuid.uuid4().hex)
    directory.mkdir()
    try:
        yield directory
    finally:
        shutil.rmtree(directory, ignore_errors=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("target")
    parser.add_argument("unit", type=Path)
    args = parser.parse_args()

    manifest = (ROOT / f"scripts/build/{args.target}.mak").read_text()
    source = (ROOT / "build" / args.target / re.search(r"^SOURCE=(.+)$", manifest, re.M)[1].replace("\\", "/")).resolve()
    project = (ROOT / "reccmp-project.yml").read_text()
    filename = re.search(rf"^  {args.target}:\n    filename: (\S+)", project, re.M)[1]
    image = detect_image(str(next((ROOT / "original").rglob(filename))))
    known = annotations(args.target, source)

    with temporary_directory("match_") as directory:
        output = Path(directory) / "unit.obj"
        env = dict(os.environ)
        env["PATH"] = str(ROOT / "tools/masm") + os.pathsep + env["PATH"]
        for name in ("ML", "INCLUDE"):
            env.pop(name, None)
        run = subprocess.run([str(ROOT / "tools/masm/ML.EXE"), "/nologo", "/c", "/coff", "/Cx", "/Zd", "/W2",
                              f"/I{source}", f"/I{ROOT / 'include'}", f"/Fo{output}", str(args.unit.resolve())],
                             env=env, cwd=directory, capture_output=True, text=True, errors="replace")
        if run.returncode:
            sys.exit(run.stdout + run.stderr)
        data = output.read_bytes()

    count, table, symbol_count, optional = struct.unpack_from("<2xH4xII H", data)
    strings = table + 18 * symbol_count
    symbols, index = {}, 0
    while index < symbol_count:
        raw, value, section, _, _, auxiliary = struct.unpack_from("<8sIhHBB", data, table + 18 * index)
        zero, offset = struct.unpack("<II", raw)
        name = data[strings + offset:data.index(b"\0", strings + offset)] if not zero else raw.rstrip(b"\0")
        symbols[index] = (undecorate(name.decode("latin-1")), value, section)
        index += 1 + auxiliary

    failures = 0
    unknown = set()
    bases, sections = {}, []
    for number in range(1, count + 1):
        header = struct.unpack_from("<8s6I2HI", data, 20 + optional + 40 * (number - 1))
        name = header[0].rstrip(b"\0").decode()
        if not name.startswith((".text", ".data", ".bss", "_TEXT", "_DATA")):
            continue
        anchors = [(value, known[n]) for n, value, section in symbols.values() if section == number and n in known]
        if not anchors:
            continue
        value, address = min(anchors)
        bases[number] = address - value
        if not header[9] & 0x80:
            sections.append((number, name, header[3], header[4], header[5], header[7]))
    for name, value, section in symbols.values():
        if section in bases and name in known and known[name] != bases[section] + value:
            failures += 1
            if failures > 3:
                continue
            print(f"ADDRESS {name}: {bases[section] + value:#x}, annotated {known[name]:#x}")

    for number, name, size, pointer, relocations, relocation_count in sections:
        base = bases[number]
        rebuilt, retail = bytearray(data[pointer:pointer + size]), image.read(base, size)
        for item in range(relocation_count):
            at, symbol, kind = struct.unpack_from("<IIH", data, relocations + 10 * item)
            label, value, section = symbols[symbol]
            target = bases[section] + value if section in bases else known.get(label)
            if target is None:
                unknown.add(label)
                continue
            addend, = struct.unpack_from("<I", rebuilt, at)
            target += addend - (base + at + 4 if kind == 0x14 else 0)
            struct.pack_into("<I", rebuilt, at, target & 0xffffffff)
        different = [i for i in range(size) if rebuilt[i] != retail[i]]
        print(f"{name} {base:#x}-{base + size:#x}: {size - len(different)}/{size} bytes equal")
        if different:
            failures += 1
            first = base + different[0]
            owner = max((address for address in known.values() if address <= first), default=base)
            print(f"  first difference at {first:#x} in {[n for n, a in known.items() if a == owner]}")
            if name.startswith((".text", "_TEXT")):
                decoder = Cs(CS_ARCH_X86, CS_MODE_32)
                for title, content in (("retail", retail), ("rebuilt", bytes(rebuilt))):
                    start = owner - base
                    lines = [f"{i.address:x} {i.mnemonic} {i.op_str}" for i in
                             decoder.disasm(content[start:start + 0x400], owner)]
                    near = next((k for k, line in enumerate(lines) if int(line.split()[0], 16) > first), len(lines))
                    print(f"  {title}:", *lines[max(0, near - 3):near + 4], sep="\n    ")
    for label in sorted(unknown):
        print(f"UNKNOWN {label}")
        failures += 1
    print("IDENTICAL" if not failures else f"{failures} problems")
    return bool(failures)


if __name__ == "__main__":
    sys.exit(main())
