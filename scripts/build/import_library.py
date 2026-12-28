"""Build a VC5 x86 import library with separately ordered hint/name records.

Only direct IAT references can use these data-only members. Keep the vendor
members for imports that need executable thunks, descriptors and terminators.
"""

import argparse
from pathlib import Path
from struct import pack, unpack_from
import sys
import tomllib

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "analysis"))
from coff import archive_members, coff_sections


DIR32NB = 7  # IMAGE_REL_I386_DIR32NB
DATA_DWORD = 0xc0300040
DATA_WORD = 0xc0200040


def data_object(sections, externals):
    """Write an x86 import object. Only lookup and address slots need relocations."""
    # COFF file header followed by one 40-byte header per section.
    start = 20 + 40 * len(sections)
    headers = bytearray()
    data = bytearray()
    for name, blob in sections:
        raw = start + len(data)
        data += blob
        reloc = 0
        flags = DATA_WORD
        if name in (".idata$4", ".idata$5"):
            flags = DATA_DWORD
            reloc = start + len(data)
            data += pack("<IIH", 0, 1, DIR32NB)  # symbol 1 is the pool
        headers += pack("<8s6I2HI", name.encode(), 0, 0, len(blob), raw, reloc, 0,
                        int(bool(reloc)), 0, flags)

    symbols = bytearray()
    strings = bytearray()
    for name, section in externals:
        symbols += pack("<IIIhHBB", 0, 4 + len(strings), 0, section, 0, 2, 0)
        strings += name.encode("ascii") + b"\0"
    header = pack("<HHIIIHH", 0x14c, len(sections), 0, start + len(data), len(externals), 0, 0x100)
    return header + headers + data + symbols + pack("<I", 4 + len(strings)) + strings


def external_symbols(member):
    """Include absolute and common symbols used by VC5 CRT startup."""
    start, count = unpack_from("<II", member, 8)
    strings = member[start + 18 * count:]
    i = 0
    while i < count:
        name, value, section, _, storage, aux = unpack_from("<8sIhHBB", member, start + 18 * i)
        if storage == 2 and (section > 0 or section == -1 or (section == 0 and value)):
            if name[:4] == bytes(4):
                offset = int.from_bytes(name[4:], "little")
                name = strings[offset:].split(b"\0", 1)[0]
            yield name.rstrip(b"\0")
        i += 1 + aux


def archive_record(name, data):
    if len(name) > 16:
        raise ValueError(f"Expected a short archive member name: {name}")
    header = f"{name:<16}{0:<12}{0:<6}{0:<6}{100666:<8}{len(data):<10}\x60\n"
    return header.encode("ascii") + data + (b"\n" if len(data) % 2 else b"")


def import_archive(members):
    """Write a COFF archive using the big-endian first linker member."""
    body = bytearray()
    offsets = []
    strings = bytearray()
    long_names = bytearray()
    for name, member in members:
        for symbol in external_symbols(member):
            offsets.append(len(body))
            strings += symbol + b"\0"
        if len(name) >= 16:
            reference = f"/{len(long_names)}"
            long_names += name.encode("ascii") + b"\0"
        else:
            reference = name + "/"
        body += archive_record(reference, member)

    signature = b"!<arch>\n"
    index_size = 4 + 4 * len(offsets) + len(strings)
    names = archive_record("//", long_names) if long_names else b""
    start = len(signature) + 60 + index_size + index_size % 2 + len(names)
    index = pack(">I", len(offsets)) + b"".join(pack(">I", start + n) for n in offsets)
    return signature + archive_record("/", index + strings) + names + body


def ordered_library(library, dll, layout, requests):
    members = list(archive_members(library))
    selected = {}
    groups = layout if isinstance(layout, dict) else {"": layout}
    order = [name for group in groups.values() for name in group]
    if not order or any(not group for group in groups.values()) or len(order) != len(set(order)):
        raise ValueError(f"Expected a nonempty list of distinct names for {dll}")
    for i, (filename, member) in enumerate(members):
        sections = {name: (data, syms) for name, data, _, syms in coff_sections(member)}
        if ".idata$5" not in sections or ".idata$6" not in sections:
            continue
        record = sections[".idata$6"][0]
        name = record[2:].split(b"\0", 1)[0].decode("ascii")
        if name not in order:
            continue
        symbol, = sections[".idata$5"][1][0]
        if filename != dll + ".dll" or not symbol.startswith("__imp_") or name in selected:
            raise ValueError(f"Unexpected import member for {name}")
        selected[name] = (i, symbol, record)

    missing = set(order) - selected.keys()
    if missing:
        raise ValueError(f"Missing library imports: {sorted(missing)}")
    symbols = {symbol for _, symbol, _ in selected.values()}
    if symbols.difference(requests):
        raise ValueError(f"Missing linker requests: {sorted(symbols.difference(requests))}")

    for group, names in groups.items():
        label = "__hint_names_" + dll
        pool = b"".join(selected[name][2] for name in names)
        # A single run travels with its first requested slot. Named runs
        # are requested separately to interleave them with vendor thunks.
        if group:
            label += "_" + group
            if label not in requests:
                raise ValueError(f"Missing linker request for {label}")
            section = ".idata$7" if group == "tail" else ".idata$6"
            members.append((dll + ".dll", data_object([(section, pool)], [(label, 1)])))
            owner = None
        else:
            owner = next(s for s in requests if s in symbols)

        offset = 0
        for name in names:
            index, symbol, record = selected[name]
            sections = [(".idata$5", pack("<I", offset)), (".idata$4", pack("<I", offset))]
            if symbol == owner:
                sections.append((".idata$6", pool))
            externals = [(symbol, 1), (label, 3 if symbol == owner else 0),
                         ("__IMPORT_DESCRIPTOR_" + dll, 0)]
            members[index] = members[index][0], data_object(sections, externals)
            offset += len(record)
    return import_archive(members)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("library", type=Path)
    parser.add_argument("layout", type=Path)
    parser.add_argument("requests", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--dll", help="DLL stem when the input library has a different name")
    args = parser.parse_args()
    dll = (args.dll or args.library.stem).upper()
    order = tomllib.loads(args.layout.read_text(encoding="utf-8"))[dll]
    requests = [line.removeprefix("/include:") for line in args.requests.read_text().splitlines()]
    args.output.write_bytes(ordered_library(args.library.read_bytes(), dll, order, requests))
