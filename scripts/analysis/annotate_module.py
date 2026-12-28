"""Write an annotated disassembly of an FS6 module for source reconstruction.

Code is found by recursive descent from the entry list. Members reached through
the ImportTable pointers are labeled with the shared SDK headers: GLOBAL fields,
FS6API functions and slot offsets of other modules. Register tracking is linear
within a basic block and resets at labels, so an absent label proves nothing.
"""

import argparse
from pathlib import Path
import re
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from reccmp.formats import detect_image

ROOT = Path(__file__).resolve().parents[2]
VOLATILE = {"eax", "ecx", "edx"}
REGISTERS = VOLATILE | {"ebx", "esi", "edi", "ebp"}


def fields(header, structure):
    """Flatten the documented member offsets of one or more nested structures."""
    text = (ROOT / "include/fs6" / header).read_text()
    structures = {}
    for name, body in re.findall(r"^struct (\w+)\n\{\n(.*?)^\};", text, re.M | re.S):
        structures[name] = [(kind.strip(), member, int(offset)) for kind, member, offset in re.findall(
            r"^\s+([\w ]+?[ *]*)\(?\*?(\w+)(?:\[\w+\])*\)?(?:\([^;]*\))?; // \+(\d+)", body, re.M)]

    def expand(name, base, prefix, depth):
        for kind, member, offset in structures.get(name, ()):
            yield base + offset, prefix + member
            if depth and kind in structures:
                yield from expand(kind, base + offset, prefix + member + ".", depth - 1)

    result = {}
    for offset, name in expand(structure, 0, "", 3):
        result[offset] = name
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("image")
    parser.add_argument("entries", type=Path, help="Function entry VAs, one per line")
    parser.add_argument("output", type=Path)
    args = parser.parse_args()

    image = detect_image(args.image)
    decoder = Cs(CS_ARCH_X86, CS_MODE_32)
    text = next(iter(image.sections))
    start, size = text.virtual_address, text.virtual_size
    code = image.read(start, size)
    exports = {(name.decode() if isinstance(name, bytes) else name): address for address, name in image.exports}
    tables = {1: fields("fs6api.h", "FS6API"), 2: fields("global.h", "GLOBAL")}
    modules, at = {}, exports["ImportTable"]
    while module := struct.unpack("<I", image.read(at, 4))[0]:
        modules[at + 4] = module
        at += 8
    imports = {entry.addr: f"{entry.module}!{entry.name or entry.ordinal}" for entry in image.imports}
    linkage = {}
    for index in range(0x200):
        value, = struct.unpack("<I", image.read(exports["Linkage"] + 4 * index, 4))
        if index >= 6 and not start <= value < start + size:
            break
        linkage.setdefault(value, 4 * index)

    entries = sorted({int(line.split()[0], 16) for line in args.entries.read_text().splitlines() if line.strip()})
    known, instructions, labels, words, pending = set(entries), {}, set(), {}, list(entries)
    while pending:
        position = pending.pop()
        while start <= position < start + size and position not in instructions:
            instruction = next(decoder.disasm(code[position - start:position - start + 16], position), None)
            if instruction is None:
                break
            instructions[position] = instruction
            operand, mnemonic = instruction.op_str, instruction.mnemonic
            if mnemonic[0] == "j" or mnemonic == "call" or mnemonic.startswith("loop"):
                if operand.startswith("0x"):
                    pending.append(int(operand, 16))
                    if mnemonic != "call":
                        labels.add(int(operand, 16))
                elif mnemonic == "jmp" and (match := re.search(r"\*4 \+ (0x[0-9a-f]+)", operand)):
                    table = int(match[1], 16)
                    while start <= table < start + size - 3 and table not in instructions:
                        value, = struct.unpack("<I", image.read(table, 4))
                        if not start <= value < start + size:
                            break
                        words[table] = value
                        labels.add(value)
                        pending.append(value)
                        table += 4
                if mnemonic == "jmp":
                    break
            if mnemonic in ("ret", "retf"):
                break
            position += instruction.size

    def string(address):
        try:
            data = image.read(address, 80)
        except Exception:
            return None
        match = re.match(rb"[\x20-\x7e\t\r\n]{1,79}\0", data)
        return repr(match[0][:-1].decode()) if match and len(match[0]) > 2 else None

    lines, registers = [], {}
    position = start
    while position < start + size:
        if position in known:
            slot = f"  (Linkage +{linkage[position]:#x})" if position in linkage else ""
            lines.append(f"\n; ==== {position:#010x}{slot}")
            registers = {}
        elif position in labels:
            lines.append(f"L{position:08x}:")
            registers = {}
        if position in words:
            lines.append(f"  {position:08x}  dd {words[position]:#x}")
            position += 4
            continue
        if position not in instructions:
            end = position + 1
            while end < start + size and end not in instructions and end not in words and end not in known:
                end += 1
            data = code[position - start:end - start]
            if data.strip(b"\x90\xcc"):
                lines.append(f"  {position:08x}  db {data.hex(' ')}")
            position = end
            continue
        instruction = instructions[position]
        operand, mnemonic, notes = instruction.op_str, instruction.mnemonic, []
        for base, offset in re.findall(r"\[(\w+)(?: \+ (0x[0-9a-f]+|\d+))?\]", operand):
            if base in registers:
                module, offset = registers[base], int(offset or "0", 0)
                name = tables.get(module, {}).get(offset)
                notes.append(f"{ {1: 'API', 2: 'GLOBAL'}.get(module, f'module{module}')}.{name or f'+{offset:#x}'}")
        for value in re.findall(r"0x[0-9a-f]+", operand):
            value = int(value, 16)
            if value in imports:
                notes.append(imports[value])
            elif value in modules:
                notes.append(f"&module{modules[value]}")
            elif value > start + size and "[" not in operand and (literal := string(value)):
                notes.append(literal)
        target = operand.split(",")[0]
        lines.append(f"  {position:08x}  {mnemonic:7} {operand}" + (f"  ; {', '.join(notes)}" if notes else ""))
        source = re.fullmatch(r"(\w+), dword ptr \[(0x[0-9a-f]+)\]", operand)
        if mnemonic == "mov" and source and int(source[2], 16) in modules:
            registers[source[1]] = modules[int(source[2], 16)]
        elif mnemonic == "call":
            registers = {name: value for name, value in registers.items() if name not in VOLATILE}
        elif target in registers and mnemonic not in ("cmp", "test", "push"):
            del registers[target]
        position += instruction.size
    args.output.write_text("\n".join(lines) + "\n")


if __name__ == "__main__":
    main()
