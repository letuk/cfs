"""Write an annotated disassembly of all code of an x86 module and a list of its entries.

Entries come from the exported Linkage table, call targets, pointers to code in the data
and, optionally, a list of further addresses (for example from ExportFunctions.java).
"""

import argparse
import re
import struct
from pathlib import Path

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from reccmp.formats import detect_image


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image")
    parser.add_argument("output", type=Path, help="Output path without extension")
    parser.add_argument("--functions", type=Path, help="Ghidra export with '// Entry: <address>' lines")
    args = parser.parse_args()

    image = detect_image(args.image)
    sections = {section.name: section for section in image.sections}
    code = sections[".text"]
    start = code.virtual_address
    end = start + code.virtual_size
    text = bytes(image.read(start, code.virtual_size))
    data = sections[".data"]
    size = min(data.virtual_size, data.size_of_raw_data)
    words = [word for word, in struct.iter_unpack("<I", bytes(image.read(data.virtual_address, size // 4 * 4)))]

    engine = Cs(CS_ARCH_X86, CS_MODE_32)
    engine.skipdata = True
    instructions = list(engine.disasm(text, start))
    calls, jumps = set(), set()
    for instruction in instructions:
        if re.fullmatch(r"0x[0-9a-f]+", instruction.op_str):
            target = int(instruction.op_str, 16)
            if instruction.mnemonic == "call":
                calls.add(target)
            elif instruction.mnemonic.startswith(("j", "loop")):
                jumps.add(target)

    linkage = {}
    export = next((item for item in getattr(image, "exports", []) if item[1] == b"Linkage"), None)
    if export:
        base = (export[0] - data.virtual_address) // 4
        for index, word in enumerate(words[base:base + 128]):
            if start <= word < end:
                linkage.setdefault(word, index * 4)
            elif index > 6 and word:
                break
    pointers = {word for word in words if start <= word < end}
    known = set()
    if args.functions:
        known = {int(value, 16) for value in re.findall(r"^// Entry: ([0-9a-f]+)", args.functions.read_text(), re.M)}
    entries = {address for address in calls | set(linkage) | known if start <= address < end}

    imports = {f"dword ptr [{entry.addr:#x}]": f"{entry.module}!{entry.name or '#' + str(entry.ordinal)}"
               for entry in image.imports}
    lines = []
    for instruction in instructions:
        address = instruction.address
        if address in entries:
            slot = f"  (Linkage +{linkage[address]:#x})" if address in linkage else ""
            lines.append(f"\n; ==== {address:#x}{slot}")
        elif address in jumps:
            lines.append(f"L{address:08x}:")
        elif address in pointers:
            lines.append(f"P{address:08x}:")
        target = imports.get(instruction.op_str)
        suffix = f" ; {target}" if target else ""
        lines.append(f"  {address:08x}  {instruction.mnemonic:7} {instruction.op_str}{suffix}")
    args.output.with_suffix(".asm").write_text("\n".join(lines) + "\n")
    args.output.with_suffix(".entries").write_text("".join(f"{entry:#x}\n" for entry in sorted(entries)))
    print(f"{len(entries)} entries, {len(instructions)} instructions")


if __name__ == "__main__":
    main()
