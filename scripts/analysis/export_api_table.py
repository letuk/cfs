"""Map a PDB-defined x86 API structure onto a table in another PE image."""

import argparse
import json
from pathlib import Path
import re
import struct
import subprocess

from reccmp.cvdump.runner import Cvdump
from reccmp.formats import detect_image


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image")
    parser.add_argument("pdb")
    parser.add_argument("structure")
    parser.add_argument("address", type=lambda value: int(value, 0))
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    dump = subprocess.run(Cvdump(args.pdb).types().cmd_line(), check=True,
                          stdout=subprocess.PIPE).stdout.decode("utf-8", errors="replace")
    records = {int(number, 16): record for number, record in re.findall(
        r"^(0x[0-9a-f]+) : (.*?)(?=^0x[0-9a-f]+ :|\Z)", dump, re.M | re.S | re.I)}
    structures = [record for record in records.values()
                  if "LF_STRUCTURE" in record and "FORWARD REF" not in record
                  and re.search(r"class name = " + re.escape(args.structure) + r",", record)]
    if len(structures) != 1:
        raise ValueError(f"Expected one complete {args.structure} structure, found {len(structures)}")
    definition = structures[0]
    field_list = int(re.search(r"field list type (0x[0-9a-f]+)", definition, re.I)[1], 16)
    expected_members = int(re.search(r"# members = (\d+)", definition)[1])
    size = int(re.search(r"Size = (\d+)", definition)[1])
    fields = re.findall(r"LF_MEMBER, public, type = ([^,\n]+), offset = (\d+)\s+"
                        r"member name = '([^']+)'", records[field_list])
    if len(fields) != expected_members:
        raise ValueError("Incomplete field list; follow LF_INDEX continuation records before using this table")
    image = detect_image(args.image)
    table = image.read(args.address, size)
    members = []
    for type_id, offset, name in fields:
        offset = int(offset)
        value = struct.unpack_from("<I", table, offset)[0]
        member = {"name": name, "offset": offset, "type": type_id,
                  "table_address": f"{args.address + offset:#010x}", "value": f"{value:#010x}"}
        if type_id.lower().startswith("0x"):
            pointer = records[int(type_id, 16)]
            pointee = re.search(r"Element type : (0x[0-9a-f]+)", pointer, re.I)
            if "LF_POINTER" in pointer and pointee:
                target = records[int(pointee[1], 16)]
                if "LF_PROCEDURE" in target:
                    member["procedure"] = target.strip()
                    arguments = re.search(r"Arg list type = (0x[0-9a-f]+)", target, re.I)
                    if arguments:
                        member["arguments"] = records[int(arguments[1], 16)].strip()
        members.append(member)
    output = {"image": args.image, "pdb": args.pdb, "structure": args.structure,
              "address": f"{args.address:#010x}", "size": size, "members": members}
    args.output.write_text(json.dumps(output, indent=2) + "\n")
    print(f"Mapped {len(members)} {args.structure} members ({size} bytes) to {args.address:#010x}.")
    for member in members:
        if member["name"].startswith("string_"):
            print(f"{member['table_address']}: {member['name']} -> {member['value']}")


if __name__ == "__main__":
    main()
