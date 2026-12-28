"""Recover plain x86 C ABI data declarations from a cvdump -t text export.

Reject unsupported records instead of replacing fields with guessed padding.
Anonymous aggregate nesting is reconstructed from overlapping field ranges;
the output checks every size and member offset against the PDB evidence.
"""

import argparse
from pathlib import Path
import re


PRIMITIVES = {
    'T_VOID': ('void', 0), 'T_CHAR': ('char', 1), 'T_RCHAR': ('char', 1),
    'T_UCHAR': ('unsigned char', 1), 'T_SHORT': ('short', 2),
    'T_USHORT': ('unsigned short', 2), 'T_INT4': ('int', 4),
    'T_LONG': ('long', 4), 'T_ULONG': ('unsigned long', 4),
    'T_REAL32': ('float', 4), 'T_REAL64': ('double', 8),
    'T_32PVOID': ('void*', 4), 'T_32PRCHAR': ('char*', 4),
    'T_32PUCHAR': ('unsigned char*', 4),
}


def primitive(type_id):
    name = type_id.split('(')[0]
    if name in PRIMITIVES:
        return PRIMITIVES[name]
    pointer = re.fullmatch(r'T_32P(\w+)', name)
    if pointer and 'T_' + pointer[1] in PRIMITIVES:
        target, _ = PRIMITIVES['T_' + pointer[1]]
        return target + '*', 4
    raise ValueError(f'Unsupported primitive type {type_id}')


class Exporter:
    def __init__(self, text, external):
        self.records = {int(m[1], 16): m[2] for m in re.finditer(
            r'(?m)^0x([0-9a-f]+) : (.*?)(?=^0x[0-9a-f]+ :|\Z)', text, re.S)}
        self.external = set(external)
        self.definitions = {}
        self.forward = set()
        self.kinds = {}

    def record(self, type_id):
        number = int(type_id, 16)
        record = self.records[number]
        if 'FORWARD REF' in record:
            definition = re.search(r'UDT\((0x[0-9a-f]+)\)', record, re.I)
            if definition:
                return self.record(definition[1])
        return number, record

    def size(self, type_id):
        if not type_id.startswith('0x'):
            return primitive(type_id)[1]
        _, record = self.record(type_id)
        if 'LF_POINTER' in record or 'LF_ENUM' in record:
            return 4
        if 'LF_ARRAY' in record:
            return int(re.search(r'length = (\d+)', record)[1])
        return int(re.search(r'Size = (\d+)', record)[1])

    def declaration(self, type_id, name, indirect=False):
        if not type_id.startswith('0x'):
            return primitive(type_id)[0] + ' ' + name
        number, record = self.record(type_id)
        if 'LF_ARRAY' in record:
            element = re.search(r'Element type = (\S+)', record)[1]
            count, remainder = divmod(self.size(type_id), self.size(element))
            if remainder:
                raise ValueError('Non-integral array length')
            return self.declaration(element, f'{name}[{count}]')
        if 'LF_POINTER' in record:
            if 'Pointer (NEAR32)' not in record:
                raise ValueError('Only plain x86 data/function pointers are supported')
            element = re.search(r'Element type : (\S+)', record)[1]
            needs_parentheses = False
            if element.startswith('0x'):
                _, target = self.record(element)
                needs_parentheses = 'LF_PROCEDURE' in target or 'LF_ARRAY' in target
            declarator = f'(*{name})' if needs_parentheses else '*' + name
            return self.declaration(element, declarator, True)
        if 'LF_PROCEDURE' in record:
            if not indirect or 'Call type = STD Near' not in record:
                raise ValueError('Unsupported procedure ABI')
            result = re.search(r'Return type = (\S+),', record)[1]
            count = int(re.search(r'# Parms = (\d+),', record)[1])
            arguments = self.records[int(re.search(r'Arg list type = (0x[0-9a-f]+)', record)[1], 16)]
            types = re.findall(r'list\[\d+\] = (\S+)', arguments)
            if len(types) != count:
                raise ValueError('Procedure argument count does not match its type list')
            parameters = ', '.join(self.declaration(t, f'arg{i}') for i, t in enumerate(types))
            return self.declaration(result, name + '(' + parameters + ')')
        if 'LF_STRUCTURE' in record or 'LF_UNION' in record:
            kind = 'union' if 'LF_UNION' in record else 'struct'
            tag = re.search(r'class name = ([^,\n]+)', record)[1]
            if not re.fullmatch(r'[A-Za-z_]\w*', tag):
                raise ValueError(f'Unsupported aggregate name: {tag}')
            if tag not in self.external:
                if indirect:
                    self.forward.add((kind, tag))
                else:
                    if 'FORWARD REF' in record:
                        raise ValueError(f'Incomplete aggregate used by value: {tag}')
                    self.aggregate(number, record, kind, tag)
            return tag + ' ' + name
        if 'LF_ENUM' in record:
            tag = re.search(r'enum name = ([^,\n]+)', record)[1]
            field_list = int(re.search(r'field list type 0x([0-9a-f]+)', record)[1], 16)
            values = re.findall(r'LF_ENUMERATE, public, value = ([^,\n]+), name = \'([^\']+)\'',
                                self.records[field_list])
            if len(values) != int(re.search(r'# members = (\d+)', record)[1]):
                raise ValueError(f'Incomplete enum {tag}')
            if tag not in self.definitions and tag not in self.external:
                values = [(re.sub(r'^\(LF_\w+\)\s+(-?\d+)(?:\(0x[0-9a-fA-F]+\))?$', r'\1', value), name)
                          for value, name in values]
                if any(not re.fullmatch(r'-?\d+', value) for value, _ in values):
                    raise ValueError(f'Unsupported enum numeric leaf in {tag}')
                self.definitions[tag] = ['typedef enum ' + tag, '{'] + [
                    f'    {name} = {value},' for value, name in values] + ['} ' + tag + ';', '']
            return tag + ' ' + name
        raise ValueError(f'Unsupported type {type_id}: {record[:80]}')

    def aggregate(self, number, record, kind, tag):
        if tag in self.definitions:
            return
        self.kinds[tag] = kind
        field_list = int(re.search(r'field list type 0x([0-9a-f]+)', record)[1], 16)
        field_record = self.records[field_list]
        fields = [(t, int(offset), name) for t, offset, name in re.findall(
            r'LF_MEMBER, public, type = ([^,\n]+), offset = (\d+)\s+'
            r'member name = \'([^\']+)\'', field_record)]
        if len(fields) != int(re.search(r'# members = (\d+)', record)[1]):
            raise ValueError(f'Incomplete or unsupported aggregate {tag}')
        declarations = {name: self.declaration(t, name) for t, _, name in fields}
        if len(declarations) != len(fields):
            raise ValueError(f'Duplicate member names in {tag}')

        def lines_for_lane(lane, indent):
            return [indent + declarations[name] + f'; // +{offset}' for _, offset, name in lane]

        def union_lines(group, indent):
            lanes = []
            ends = []
            for field in sorted(group, key=lambda f: f[1]):
                t, offset, _ = field
                lane = next((i for i, end in enumerate(ends) if end <= offset), len(lanes))
                if lane == len(lanes):
                    lanes.append([])
                    ends.append(0)
                lanes[lane].append(field)
                ends[lane] = offset + self.size(t)
            if any(lane[0][1] != min(f[1] for f in group) for lane in lanes):
                raise ValueError(f'Unsupported overlapping layout in {tag}')
            result = []
            for lane in lanes:
                if len(lane) == 1:
                    result += lines_for_lane(lane, indent)
                else:
                    result += [indent + 'struct', indent + '{']
                    result += lines_for_lane(lane, indent + '    ')
                    result += [indent + '};']
            return result

        output = [f'// PDB type 0x{number:x}; anonymous aggregate nesting is reconstructed.',
                  kind + ' ' + tag, '{']
        if kind == 'union':
            output += union_lines(fields, '    ')
        else:
            # Connected overlapping byte ranges form anonymous unions.
            groups = []
            end = 0
            for field in sorted(fields, key=lambda f: f[1]):
                t, offset, _ = field
                if not groups or offset >= end:
                    groups.append([])
                groups[-1].append(field)
                end = max(end, offset + self.size(t))
            for group in groups:
                if len(group) == 1:
                    output += lines_for_lane(group, '    ')
                else:
                    output += ['    union', '    {'] + union_lines(group, '        ') + ['    };']
        output += ['};', '', f'typedef char VerifyPdb_{tag}[', f'    sizeof({tag}) == {self.size(hex(number))} &&']
        output += [f'    offsetof({tag}, {name}) == {offset} &&' for _, offset, name in fields]
        output += ['    1 ? 1 : -1];', '']
        self.definitions[tag] = output


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('dump', type=Path)
    parser.add_argument('type', help='Complete PDB type index, e.g. 0x12fe')
    parser.add_argument('output', type=Path)
    parser.add_argument('--external', action='append', default=[])
    parser.add_argument('--include', action='append', default=[])
    parser.add_argument('--pack', type=int, choices=[1, 2, 4, 8], default=4)
    args = parser.parse_args()
    exporter = Exporter(args.dump.read_text(), args.external)
    exporter.declaration(args.type, '')
    guard = re.sub(r'\W', '_', args.output.name.upper())
    lines = [f'#ifndef RECOVERED_{guard}', f'#define RECOVERED_{guard}', '',
             '// Shared x86 C ABI data recovered from a cvdump type export.',
             '// Generated by scripts/analysis/export_data_types.py; member names/types are original.',
             '// Callback pointers use the project default /Gz (verified STD Near ABI).',
             '#include <stddef.h>']
    lines += [f'#include "{name}"' for name in args.include]
    lines += ['', f'#pragma pack(push, {args.pack})', '']
    # Typedef every aggregate tag so the header also parses as C.
    tags = set(exporter.forward) | {(kind, tag) for tag, kind in exporter.kinds.items()}
    lines += [f'typedef {kind} {tag} {tag};' for kind, tag in sorted(tags)]
    lines += ['']
    for definition in exporter.definitions.values():
        lines += definition
    lines += ['#pragma pack(pop)', '', '#endif', '']
    args.output.write_text('\n'.join(lines))
    print(f'Exported {len(exporter.definitions)} data definitions to {args.output}.')


if __name__ == '__main__':
    main()
