"""Write the FUNCTION and GLOBAL annotations of assembler sources as a data source for reccmp."""
from pathlib import Path
import re
import sys

FUNCTION = re.compile(r"^; FUNCTION: (\w+) (0x[0-9a-f]+)\n(\w+) PROC\b(.*)", re.M)
GLOBAL = re.compile(r"^; GLOBAL: (\w+) (0x[0-9a-f]+)\n(?:COMM (?:C )?)?(\w+)[ :]", re.M)
CONTINUATION = re.compile(r"\\\n\s*")
PARAMETER = re.compile(r"\w+:(BYTE|WORD|DWORD|QWORD)\b")


def main(target, source, output):
    rows = ["address|type|name|symbol"]
    for path in sorted(Path(source).rglob("*")):
        if path.suffix not in (".asm", ".inc"):
            continue
        text = path.read_text(encoding="utf-8")
        functions = FUNCTION.findall(CONTINUATION.sub(" ", text))
        variables = GLOBAL.findall(text)
        if len(functions) != text.count("; FUNCTION: ") or len(variables) != text.count("; GLOBAL: "):
            raise ValueError(f"{path}: annotation without a definition")
        for module, address, name, header in functions:
            if module == target:
                size = sum(8 if kind == "QWORD" else 4 for kind in PARAMETER.findall(header))
                rows.append(f"{address}|function|{name}|_{name}@{size}")
        for module, address, name in variables:
            if module == target:
                rows.append(f"{address}|global|{name}|_{name}")
    Path(output).write_text("\n".join(rows) + "\n")


if __name__ == "__main__":
    main(*sys.argv[1:])
