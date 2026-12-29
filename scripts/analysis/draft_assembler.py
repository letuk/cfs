"""Write a MASM draft of one assembler object of a retail module.

The draft assembles to the retail bytes and is only the starting point for readable source.
Names come from the FUNCTION and GLOBAL annotations of the module, members of the shared
state and of callback tables from the C headers. Aligned calls become the macros of
include/fs6/module_calls.inc, and MASM prologues become PROC USES, parameters and LOCAL.
Generated labels (at_...), arguments (argumentN) and locals (localN) still need real names,
structures, constants and comments. `--structures` prints the members that the code uses as
STRUCT definitions for a services.inc.
"""

import argparse
import re
import struct
from collections import defaultdict
from pathlib import Path

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from reccmp.formats import detect_image

from annotate_module import fields

ROOT = Path(__file__).resolve().parents[2]
ANNOTATION = re.compile(r"^(?:;|//) (FUNCTION|GLOBAL): (\w+) (0x[0-9a-fA-F]+)\n([^\n]*)", re.M)
SIZES = {"byte": 1, "word": 2, "dword": 4, "qword": 8, "fword": 6, "tbyte": 10}
DIRECTIVES = {1: "DB", 2: "DW", 4: "DD"}
WORD_TYPES = {"short": 2, "char": 1, "long": 4, "int": 4, "unsigned": 4, "float": 4}
STATE_POINTER = "edi"
STATE_START = 0x18 # The module header in front is not used through this pointer.
# Member names of the assembler structures for those of include/fs6/global.h
MEMBERS = {"f": "fraction", "i": "whole", "lo": "fraction", "hi": "whole", "pad": "filler", "llapbh": "lla"}


def number(value):
    if value < 0:
        return "-" + number(-value)
    if value < 10:
        return str(value)
    text = f"{value:x}h"
    return text if text[0].isdigit() else "0" + text


class Module:
    def __init__(self, target):
        project = (ROOT / "reccmp-project.yml").read_text()
        entry = re.search(rf"^  {target}:\n    filename: (\S+)\n    source-root: (\S+)", project, re.M)
        self.target = target
        self.source = ROOT / entry[2]
        self.image = detect_image(str(next((ROOT / "original").rglob(entry[1]))))
        self.names, self.types, self.functions = {}, {}, set()
        for path in sorted(self.source.rglob("*")):
            if path.suffix not in (".c", ".cpp", ".h", ".asm", ".inc") or "reference" in path.parts:
                continue
            for kind, module, address, line in ANNOTATION.findall(path.read_text(encoding="utf-8")):
                if module != target:
                    continue
                address = int(address, 16)
                if path.suffix in (".asm", ".inc"):
                    name = re.match(r"(?:COMM (?:C )?)?(\w+)", line)[1]
                else:
                    head = re.split(r"[(=;[]", re.sub(r"__declspec\(\w+\)|\bstatic\b|\bconst\b", "", line))[0]
                    name = re.findall(r"\w+", head)[-1]
                    self.types[address] = "pointer" if "*" in head else head.split(name)[0].strip()
                self.names[address] = name
                if kind == "FUNCTION":
                    self.functions.add(address)
        self.variables = sorted(set(self.names) - self.functions)
        self.tables = self.read_tables()
        self.structures = self.read_structures()
        self.used = defaultdict(set)
        self.references = set()

    def read_tables(self):
        """Map the address of each import pointer to its record, its type and its members."""
        exports = {(name.decode() if isinstance(name, bytes) else name): address
                   for address, name in self.image.exports}
        header = (self.source / "module/imports.h").read_text()
        services = (self.source / "module/services.h").read_text()
        body = re.search(r"typedef struct \w*Imports \{(.*?)^\}", header, re.M | re.S)[1]
        result = {}
        for index, (kind, pointer, pointed, name) in enumerate(re.findall(
                r"^\s+(?:struct \{ int module; (\w+)\* (\w+); \}|(ModuleImport)) (\w+);", body, re.M)):
            if pointed:
                continue
            if kind in ("FS6API", "GLOBAL"):
                members = fields("fs6api.h" if kind == "FS6API" else "global.h", kind)
            else:
                part = re.search(rf"typedef struct {kind} \{{(.*?)^\}} {kind};", services, re.M | re.S)[1]
                members = {int(offset, 16): member for member, offset in
                           re.findall(r"\(\*(\w+)\)\(.*?\); // \+(0x[0-9a-f]+)", part)}
            result[exports["ImportTable"] + 8 * index + 4] = (name, pointer, kind, members)
        return result

    def read_structures(self):
        """Sizes of all members in the STRUCT definitions that already exist for the module."""
        result = {}
        for path in sorted(self.source.rglob("*.inc")):
            for name, body in re.findall(r"^(\w+) STRUCT\b[^\n]*\n(.*?)^\1 ENDS", path.read_text(encoding="utf-8"),
                                         re.M | re.S):
                result[name] = dict(re.findall(r"^\s+(\w+) (\w+) [?\d<]", body, re.M))
        return result

    def member_size(self, structure, path):
        for part in path.split("."):
            structure = self.structures.get(structure, {}).get(part, "")
        return {"DB": 1, "DW": 2, "DD": 4}.get(structure)

    def width(self, address):
        """Element size of a variable according to its C type, or 0 for a structure."""
        kind = self.types.get(address, "")
        return 4 if kind == "pointer" else WORD_TYPES.get(kind.split()[-1] if kind else "", 0)

    def variable(self, address):
        """Name an address by the closest annotated variable in front of it."""
        if address in self.names:
            self.references.add(address)
            return self.names[address], 0
        owner = max((start for start in self.variables if start <= address), default=None)
        if not owner:
            return number(address), 0
        self.references.add(owner)
        return self.names[owner], address - owner


class Draft:
    def __init__(self, module, start, end, tables):
        self.module, self.start, self.end = module, start, end
        self.tables = tables
        engine = Cs(CS_ARCH_X86, CS_MODE_32)
        self.code = []
        position = start
        while position < end:
            table = next((item for item in tables if item[0] <= position < item[1]), None)
            if table:
                position = table[1]
                continue
            item = next(engine.disasm(bytes(module.image.read(position, 16)), position))
            self.code.append(item)
            position += item.size
        self.entries = sorted(a for a in module.functions if start <= a < end)
        self.entries += [i for i in {int(c.op_str, 16) for c in self.code
                                     if c.mnemonic == "call" and re.fullmatch(r"0x[0-9a-f]+", c.op_str)}
                         if start <= i < end and i not in self.entries]
        self.entries.sort()
        self.targets = {int(c.op_str, 16) for c in self.code if c.mnemonic != "call"
                        and re.fullmatch(r"0x[0-9a-f]+", c.op_str) and c.mnemonic[0] in "jl"}
        self.lines = []

    def owner(self, address):
        return max((entry for entry in self.entries if entry <= address), default=self.start)

    def label(self, address):
        return self.module.names.get(address) or f"at_{address:x}"

    def code_name(self, address):
        self.module.references.add(address)
        return self.module.names.get(address) or f"Function_{address:x}"

    def operand(self, text, state):
        match = re.fullmatch(r"(?:(\w+) ptr )?(?:(\w+):)?\[(.*)\]", text)
        if not match:
            if re.fullmatch(r"-?(0x[0-9a-f]+|\d+)", text):
                value = int(text, 0)
                if value in self.module.names or self.module.variables[0] <= value < self.data_end():
                    if value in self.module.functions:
                        return "OFFSET " + self.code_name(value)
                    name, offset = self.module.variable(value)
                    return f"OFFSET {name}" + (f" + {number(offset)}" if offset else "")
                return number(value)
            return text
        size, _, inside = match.groups()
        prefix = f"{size.upper()} PTR " if size else ""
        terms = re.findall(r"([+-]?)\s*([\w*]+)", inside)
        base = [term for _, term in terms if not term[0].isdigit()]
        if len(base) == 2 and "*" not in inside:
            base.reverse() # MASM encodes the second register as the base.
        offset = sum((-1 if sign == "-" else 1) * int(term, 0) for sign, term in terms if term[0].isdigit())
        if base == ["ebp"] and self.frame:
            name = self.slot(offset, SIZES.get(size, 4))
            if name:
                typed = name.split("[")[0]
                length = self.locals[typed][1] if typed in self.locals else 4
                return ("" if length == SIZES.get(size) else prefix) + name
        if offset in self.module.tables and not base:
            name, pointer, _, _ = self.module.tables[offset]
            return f"ImportTable.{name}.{pointer}"
        if self.module.start <= offset < self.data_end():
            name, delta = self.module.variable(offset)
            if self.module.width(offset - delta) == SIZES.get(size):
                prefix = ""
            index = "+".join(base)
            return prefix + name + (f"[{index}]" if index else "") + (f"[{number(delta)}]" if delta else "")
        if base == [STATE_POINTER] and state and offset >= STATE_START:
            members = self.module.tables[self.state_table()][3]
            named = max((o for o in members if o <= offset), default=0)
            self.module.used["GLOBAL"].add((named, SIZES.get(size, 4)))
            delta = offset - named
            member = ".".join(MEMBERS.get(part, part) for part in members[named].split("."))
            if member.startswith("elapsed_seconds"):
                member = members[named]
            if self.module.member_size("GLOBAL", member) == SIZES.get(size):
                prefix = ""
            return f"{prefix}[{STATE_POINTER}].GLOBAL.{member}" + (f"[{number(delta)}]" if delta else "")
        index = "+".join(base)
        if offset:
            index += ("+" if offset > 0 else "") + number(offset)
        return f"{prefix}[{index}]"

    def state_table(self):
        return next(a for a, item in self.module.tables.items() if item[2] == "GLOBAL")

    def data_end(self):
        data = next(s for s in self.module.image.sections if s.name == ".data")
        return data.virtual_address + data.virtual_size

    def slot(self, offset, size):
        if offset >= 8 and self.arguments:
            index = (offset - 8) // 4
            return f"argument{index + 1}" + (f"[{offset % 4}]" if offset % 4 else "")
        if offset < 0:
            inside = [name for name, (start, length) in self.locals.items() if start <= offset < start + length]
            if inside:
                delta = offset - self.locals[inside[0]][0]
                return inside[0] + (f"[{delta}]" if delta else "")
        return None

    def prologue(self, index):
        """Recognize what MASM generates for PROC USES, parameters and LOCAL."""
        code, at = self.code, index
        self.frame, self.saved, self.locals, self.arguments = False, [], {}, 0
        size = 0
        if (code[at].mnemonic, code[at].op_str) == ("push", "ebp") and code[at + 1].op_str == "ebp, esp":
            self.frame, at = True, at + 2
            if code[at].mnemonic == "add" and (match := re.fullmatch(r"esp, -(\w+)", code[at].op_str)):
                size, at = int(match[1], 0), at + 1
        body = [c for c in code[index:] if self.owner(c.address) == code[index].address]
        registers = []
        while at < len(code) and code[at].mnemonic == "push" and re.fullmatch(r"e?[abcds][xip]", code[at].op_str):
            registers.append(code[at].op_str)
            at += 1
        returns = [k for k, c in enumerate(body) if c.mnemonic == "ret"]
        if not returns:
            return index if not self.frame else at
        # The registers saved by USES are popped in reverse order in front of every ret.
        tail = returns[-1] - (1 if self.frame else 0)
        count = 0
        while count < len(registers) and tail - 1 - count >= 0 and body[tail - 1 - count].mnemonic == "pop":
            count += 1
        while count and [body[tail - k].op_str for k in range(count, 0, -1)] != registers[:count][::-1]:
            count -= 1
        self.saved = registers[:count]
        if self.frame:
            self.arguments = max((int(body[k].op_str or "0", 0) // 4 for k in returns), default=0)
            accesses = {-int(o, 0): max(SIZES.get(s, 4), 1) for c in body for s, o in
                        re.findall(r"(\w+) ptr \[ebp - (\w+)\]", c.op_str)}
            for c in body:
                for o in re.findall(r"^\w+, \[ebp - (\w+)\]", c.op_str):
                    accesses.setdefault(-int(o, 0), 4)
            starts = sorted(set(accesses) | {-size}) if size else []
            for start, following in zip(starts, starts[1:] + [0]):
                self.locals[f"local{-start}"] = (start, following - start)
        elif not self.saved:
            return index
        return index + (2 if self.frame else 0) + (1 if size else 0) + len(self.saved)

    def epilogue(self, index):
        """Length of the sequence that MASM generates for ret inside of a PROC with a prologue."""
        expected = [("pop", name) for name in self.saved[::-1]] + ([("leave", "")] if self.frame else [])
        if not expected or index + len(expected) >= len(self.code):
            return 0
        part = [(c.mnemonic, c.op_str) for c in self.code[index:index + len(expected)]]
        return len(expected) + 1 if part == expected and self.code[index + len(expected)].mnemonic == "ret" else 0

    def aligned(self, index):
        part = [(c.mnemonic, c.op_str) for c in self.code[index:index + 4]]
        return part == [("mov", "dword ptr [esp - 7], 0x4050607"), ("and", "esp, 0xfffffffc"),
                        ("sub", "esp, 4"), ("and", "dword ptr [esp], 7")]

    def link(self, index):
        """Module call behind the arguments: nop, nop, mov eax, call [eax]."""
        part = self.code[index:index + 4]
        if [c.mnemonic for c in part] != ["nop", "nop", "mov", "call"]:
            return None
        pointer = re.fullmatch(r"eax, dword ptr \[(0x[0-9a-f]+)\]", part[2].op_str)
        slot = re.fullmatch(r"dword ptr \[eax(?: \+ (\w+))?\]", part[3].op_str)
        if not pointer or not slot:
            return None
        name, _, kind, members = self.module.tables[int(pointer[1], 16)]
        offset = int(slot[1] or "0", 0)
        self.module.used[kind].add((offset, 4))
        return name, kind, members.get(offset, f"unknown{offset:x}")

    def call(self, index, state):
        """Fold an aligned call whose arguments are only pushed."""
        at, arguments = index + 4, []
        while at < len(self.code):
            item = self.code[at]
            if item.address in self.targets:
                return None
            if item.mnemonic == "push":
                arguments.append(self.pushed(item, state))
            elif (item.mnemonic == "lea" and item.op_str.startswith("eax, ") and
                  (self.code[at + 1].mnemonic, self.code[at + 1].op_str) == ("push", "eax")):
                arguments.append("ADDR " + self.operand(item.op_str[5:], state).replace("DWORD PTR ", ""))
                at += 1
            else:
                break
            at += 1
        restore = ("add", "esp, dword ptr [esp]")
        if link := self.link(at):
            end = self.code[at + 4]
            name, kind, member = link
            head = f"CALL_API {member}" if kind == "FS6API" else f"CALL_MODULE {name}, {kind}, {member}"
            at += 5
        elif self.code[at].mnemonic == "call" and re.fullmatch(r"0x[0-9a-f]+", self.code[at].op_str):
            end = self.code[at + 1]
            head = "CALL_ALIGNED " + self.code_name(int(self.code[at].op_str, 16))
            at += 2
        else:
            return None
        if (end.mnemonic, end.op_str) != restore:
            return None
        return ", ".join([head] + arguments[::-1]), at

    def pushed(self, item, state):
        """MASM uses 32 bits for a small constant if it depends on labels, such as a table size."""
        value = self.operand(item.op_str, state)
        if item.bytes[0] == 0x68 and item.bytes[2:5] == b"\0\0\0" and item.bytes[1] < 0x80:
            name = self.code_name(self.owner(item.address))
            return f"{value} + ({name} - {name})"
        return value

    def emit(self, text):
        self.lines.append("    " + text)

    def instruction(self, item, state):
        name = item.mnemonic
        if name.split()[-1] in ("movsb", "movsw", "movsd", "stosb", "stosw", "stosd", "lodsb", "lodsw", "lodsd",
                                "scasb", "scasw", "scasd", "cmpsb", "cmpsw", "cmpsd") or name in ("aam", "aad"):
            return name
        if re.fullmatch(r"0x[0-9a-f]+", item.op_str) and (name == "call" or name[0] == "j" or name.startswith("loop")):
            target = int(item.op_str, 16)
            return f"{name:7} " + (self.code_name(target) if name == "call" or target in self.entries
                                   else self.label(target))
        if name == "push" and item.bytes[0] == 0x68:
            return f"{name:7} {self.pushed(item, state)}"
        operands = [self.operand(part.strip(), state) for part in item.op_str.split(", ")] if item.op_str else []
        if name == "xchg" and "[" not in item.op_str:
            operands.reverse() # The same exchange, but MASM encodes the first operand as the register field.
        if len(operands) == 2 and name[:4] not in ("movz", "movs", "bt") and "cl" not in operands:
            sizes = [self.register_size(part) for part in operands]
            if any(sizes): # The register gives the size of the memory operand.
                kind = {1: "BYTE", 2: "WORD", 4: "DWORD"}[max(size or 0 for size in sizes)]
                operands = [re.sub(rf"^{kind} PTR (?=\[[^\]]*\]$)", "", part) for part in operands]
        return f"{name:7} {', '.join(operands)}".rstrip()

    @staticmethod
    def register_size(text):
        if re.fullmatch(r"[abcd][hl]", text):
            return 1
        if re.fullmatch(r"e?([abcd]x|[sd]i|[sb]p)", text):
            return 4 if text[0] == "e" else 2
        return None

    def write(self):
        index, state, current = 0, True, None
        entries = {address: position for position, address in enumerate(c.address for c in self.code)}
        tables = sorted(self.tables)
        while index < len(self.code):
            item = self.code[index]
            while tables and tables[0][0] <= item.address:
                self.data(*tables.pop(0))
            if item.address in self.entries:
                if current:
                    self.lines += [f"{current} ENDP", ""]
                current = self.code_name(item.address)
                body = self.prologue(index)
                self.lines.append(f"; FUNCTION: {self.module.target} {item.address:#x}")
                header = f"{current} PROC"
                if self.saved:
                    header += " USES " + " ".join(self.saved)
                if self.arguments:
                    header += ", " + ", ".join(f"argument{n + 1}:DWORD" for n in range(self.arguments))
                self.lines.append(header)
                for name, (start, length) in sorted(self.locals.items(), key=lambda entry: -entry[1][0]):
                    kind = {1: "BYTE", 2: "WORD", 4: "DWORD"}.get(length)
                    self.lines.append(f"    LOCAL {name}:{kind}" if kind else f"    LOCAL {name}[{length}]:BYTE")
                state = True
                if body != index:
                    index = body
                    continue
            elif item.address in self.targets:
                owners = {self.owner(c.address) for c in self.code if c.op_str == f"{item.address:#x}"}
                outside = owners != {self.owner(item.address)}
                self.lines += ["", self.label(item.address) + ("::" if outside else ":")]
            if length := self.epilogue(index):
                inside = self.code[index + 1:index + length]
                if not any(c.address in self.targets for c in inside):
                    self.emit("ret")
                    index += length
                    continue
            if item.mnemonic == "ret":
                self.emit("retn" + (f" {number(int(item.op_str, 0))}" if item.op_str else "")
                          if self.saved or self.frame else "ret" + (f" {item.op_str}" if item.op_str else ""))
                index += 1
                continue
            if self.aligned(index):
                if folded := self.call(index, state):
                    self.emit(folded[0])
                    index = folded[1]
                else:
                    self.emit("ALIGN_STACK")
                    index += 4
                continue
            if (item.mnemonic, item.op_str) == ("add", "esp, dword ptr [esp]"):
                self.emit("RESTORE_STACK")
                index += 1
                continue
            if link := self.link(index):
                self.emit(f"CALL_LINK {', '.join(link)}")
                index += 4
                continue
            self.emit(self.instruction(item, state))
            if item.op_str.startswith(STATE_POINTER + ",") and item.mnemonic not in ("cmp", "test"):
                state = item.op_str == f"{STATE_POINTER}, dword ptr [{self.state_table():#x}]"
            elif item.mnemonic == "pop" and item.op_str == STATE_POINTER:
                state = True
            index += 1
        if current:
            self.lines.append(f"{current} ENDP")
        for table in tables:
            self.data(*table)
        return "\n".join(self.lines) + "\n"

    def data(self, start, end):
        """Write initialized data. Pointers follow the relocations of the image."""
        module = self.module
        starts = sorted({a for a in module.variables if start <= a < end} | {start})
        for address, following in zip(starts, starts[1:] + [end]):
            name = module.names.get(address, f"data_{address:x}")
            kind = module.types.get(address, "")
            width = module.width(address) or (1 if (following - address) % 2 else 2)
            if not module.width(address):
                self.lines.append(f"; C type {kind or 'unknown'}")
            self.lines.append(f"; GLOBAL: {module.target} {address:#x}")
            values, position = [], address
            while position < following:
                if position in module.relocations and position + 4 <= following:
                    value, = struct.unpack("<I", module.image.read(position, 4))
                    known, delta = module.variable(value)
                    values.append((4, f"OFFSET {known}" + (f" + {number(delta)}" if delta else "")))
                    position += 4
                    continue
                size = width if position + width <= following else 1
                value = int.from_bytes(module.image.read(position, size), "little")
                values.append((size, number(value)))
                position += size
            if len(values) > 1 and set(values) == {(width, "0")}:
                self.lines += [f"{name} {DIRECTIVES[width]} {len(values)} DUP (0)", ""]
                continue
            head, group, last = f"{name} ", [], None
            for size, value in values + [(None, None)]:
                if group and (size != last or len(group) == 12):
                    self.lines.append(f"{head}{DIRECTIVES[last]} {', '.join(group)}")
                    head, group = " " * len(head), []
                group.append(value)
                last = size
            self.lines.append("")


def externals(module, ranges):
    """Declare the referenced names of other objects. Their addresses help to find the owner."""
    for address in sorted(module.references):
        name = module.names.get(address, f"Function_{address:x}")
        if name == "ImportTable" or any(start <= address < end for start, end in ranges if start):
            continue
        kind = {1: "BYTE", 2: "WORD", 4: "DWORD"}.get(module.width(address), "BYTE")
        yield f"EXTERNDEF {name}:{kind} ; {address:#x}" if address in module.variables else f"{name} PROTO ; {address:#x}"


def structures(module):
    """Print every used callback table with its unnamed slots as padding."""
    for kind, used in module.used.items():
        members = next(item[3] for item in module.tables.values() if item[2] == kind)
        print(f"{kind} STRUCT")
        position = 0
        for offset, size in sorted(used):
            if offset < position:
                continue
            if offset > position:
                gap = offset - position
                print(f"    unknown{position:x} " + (f"DD {gap // 4} DUP (?)" if gap % 4 == 0 else f"DB {gap} DUP (?)"))
            print(f"    {members.get(offset, f'unknown{offset:x}')} {DIRECTIVES[size]} ? ; +{number(offset)}")
            position = offset + size
        print(f"{kind} ENDS\n")


def span(text):
    start, end = text.split("-")
    return int(start, 16), int(end, 16)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("target", help="Target of reccmp-project.yml")
    parser.add_argument("--code", type=span, help="Code of the object as start-end, exclusive end")
    parser.add_argument("--tables", type=span, nargs="*", default=[], help="Data ranges inside of the code")
    parser.add_argument("--data", type=span, help="Initialized data of the object")
    parser.add_argument("--structures", action="store_true", help="Print used members instead of the draft")
    args = parser.parse_args()

    module = Module(args.target)
    module.start = next(iter(module.image.sections)).virtual_address
    module.relocations = set(module.image.relocations)
    code = args.code or (module.start, module.start)
    draft = Draft(module, *code, args.tables)
    if args.data:
        names = [module.names[a] for a in module.variables if args.data[0] <= a < args.data[1]]
        draft.lines.append(".data\n")
        draft.lines += ["PUBLIC " + ", ".join(names[i:i + 5]) for i in range(0, len(names), 5)] + [""]
        draft.data(*args.data)
    if args.code:
        draft.lines += [".code", ""]
    text = draft.write()
    if args.structures:
        structures(module)
    else:
        print("INCLUDE module\\common.inc\n")
        foreign = "".join(line + "\n" for line in externals(module, [code, args.data or (0, 0)]))
        print(foreign + "\n" * bool(foreign) + text + "\nEND")


if __name__ == "__main__":
    main()
