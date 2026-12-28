"""Inventory table entry VAs against source/library annotations, not completion."""

import argparse
import json
from pathlib import Path
import re


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('table', type=Path, help='Extracted table JSON with members/value/procedure')
    parser.add_argument('source', type=Path)
    parser.add_argument('--module', required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    table = json.loads(args.table.read_text())
    pattern = re.compile(r'^// (FUNCTION|LIBRARY): ' + re.escape(args.module) +
                         r' (0x[0-9a-fA-F]+)\b', re.M)
    annotations = {}
    for path in sorted(args.source.rglob('*')):
        if path.suffix not in ('.h', '.c', '.cpp'):
            continue
        for kind, address in pattern.findall(path.read_text()):
            annotations.setdefault(int(address, 16), []).append({
                'kind': kind, 'file': str(path.relative_to(args.source))})
    targets = {}
    for member in table['members']:
        if 'procedure' not in member or int(member['value'], 16) == 0:
            continue
        address = int(member['value'], 16)
        row = targets.setdefault(address, {'address': f'{address:#010x}',
            'members': [], 'annotations': annotations.get(address, [])})
        row['members'].append(member['name'])
    rows = sorted(targets.values(), key=lambda row: row['address'])
    output = {'module': args.module, 'table': str(args.table),
        'distinct_targets': len(rows),
        'annotated_targets': sum(bool(row['annotations']) for row in rows),
        'unannotated_targets': sum(not row['annotations'] for row in rows),
        'note': 'Annotation inventory only; does not prove complete implementation, ABI binding or matching.',
        'targets': rows}
    args.output.write_text(json.dumps(output, indent=2) + '\n')
    print(f"{output['annotated_targets']} annotated / {output['distinct_targets']} distinct targets; "
          f"{output['unannotated_targets']} have no source/library annotation.")
    print(output['note'])


if __name__ == '__main__':
    main()
