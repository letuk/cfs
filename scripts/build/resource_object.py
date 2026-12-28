"""Compile numeric Win32 .res records to a localized x86 COFF resource object."""

import argparse
from pathlib import Path
from struct import Struct, pack


HEADER = Struct("<IIHHHH6xH8x")
COFF_HEADER = Struct("<HHIIIHH")
SECTION = Struct("<8s6I2HI")
TRAILER_HEADER = Struct("<BH")
IMAGE_REL_I386_DIR32NB = 7
READ_ONLY_DATA = 0x40000040


def read_resources(data: bytes) -> dict:
    records = {}
    offset = 0
    while offset < len(data):
        if len(data) - offset < HEADER.size:
            raise ValueError(f"Truncated resource header at {offset:#x}")
        size, header, type_tag, kind, name_tag, ident, language = HEADER.unpack_from(data, offset)
        if (type_tag, name_tag) != (0xffff, 0xffff):
            raise ValueError(f"Expected numeric resource type and ID at {offset:#x}")
        end = offset + header + size
        aligned = (end + 3) & ~3
        if header < HEADER.size or header % 4 or aligned > len(data):
            raise ValueError(f"Invalid resource size at {offset:#x}")
        key = kind, ident, language
        if key == (0, 0, 0) and not size and not offset:
            offset = aligned
            continue
        if not kind or key in records:
            raise ValueError(f"Invalid or duplicate resource {key}")
        records[key] = data[offset + header:end]
        offset = aligned
    if not records or len(records) >= 0xffff:
        raise ValueError("Expected 1 to 65534 resources")
    return records


def alignment_bytes(length: int, alignment: int, pattern: bytes) -> bytes:
    """Restart the fill pattern at each resource or section boundary."""
    if not pattern or alignment <= 0 or alignment & (alignment - 1):
        raise ValueError("Expected a nonempty fill pattern and power-of-two alignment")
    count = -length % alignment
    repeats, tail = divmod(count, len(pattern))
    return pattern * repeats + pattern[:tail]


def resource_object(data: bytes, codepage: int, version: int, trailers: dict,
                    file_alignment: int = 4, padding: bytes = b"\0") -> bytes:
    records = read_resources(data)
    if trailers.keys() - records.keys():
        raise ValueError("Trailer specified for an absent resource")
    # Each directory level is sorted numerically. A directory offset is
    # relative to the root, while a data entry holds an image-relative RVA.
    children = {}
    for key in sorted(records):
        for depth in range(3):
            children.setdefault(key[:depth], set()).add(key[depth])

    offsets = {}
    cursor = 0
    for path in sorted(children, key=lambda p: (len(p), p)):
        offsets[path] = cursor
        cursor += 16 + 8 * len(children[path])
    for key in sorted(records):
        offsets[key] = cursor
        cursor += 16

    directory = bytearray()
    payload = bytearray()
    relocations = bytearray()
    for path, offset in offsets.items():
        if path in children:
            entries = children[path]
            directory += pack("<IIHHHH", 0, 0, version, 0, 0, len(entries))
            for ident in sorted(entries):
                child = (*path, ident)
                flag = 0x80000000 if child in children else 0
                directory += pack("<II", ident, offsets[child] | flag)
            continue

        blob = records[path]
        directory += pack("<IIII", len(payload), len(blob), codepage, 0)
        relocations += pack("<IIH", offset, 0, IMAGE_REL_I386_DIR32NB)
        payload += blob
        # The trailer shares the resource's alignment but is excluded from
        # the size reported to FindResource / SizeofResource.
        if path in trailers:
            trailer = trailers[path]
            if not 0 < len(trailer) <= 0xffff:
                raise ValueError(f"Invalid trailer length for {path}")
            payload += TRAILER_HEADER.pack(1, len(trailer))
            payload += trailer
        payload += alignment_bytes(len(payload), 4, padding)
    payload += alignment_bytes(len(directory) + len(payload), file_alignment, padding)

    # LINK concatenates both contributions and resolves each data RVA
    # against the static symbol for the start of the second section.
    start = COFF_HEADER.size + 2 * SECTION.size
    reloc_at = start + len(directory)
    data_at = reloc_at + len(relocations)
    header = COFF_HEADER.pack(0x14c, 2, 0, data_at + len(payload), 1, 0, 0x100)
    header += SECTION.pack(b".rsrc$01", 0, 0, len(directory), start, reloc_at, 0,
                           len(records), 0, READ_ONLY_DATA)
    header += SECTION.pack(b".rsrc$02", 0, 0, len(payload), data_at, 0, 0,
                           0, 0, READ_ONLY_DATA)
    symbol = pack("<8sIhHBB", b".rsrc$02", 0, 2, 0, 3, 0)
    return header + directory + relocations + payload + symbol + pack("<I", 4)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--codepage", type=int, required=True)
    parser.add_argument("--version", type=int, required=True, help="Directory major version")
    parser.add_argument("--trailer", nargs=4, action="append", default=[],
                        metavar=("TYPE", "ID", "LANG", "FILE"),
                        help="Append a length-prefixed data file before DWORD alignment")
    parser.add_argument("--file-alignment", type=int, default=4)
    parser.add_argument("--padding", default="\0", help="ASCII fill pattern for alignment")
    args = parser.parse_args()
    trailers = {}
    for kind, ident, language, file in args.trailer:
        key = int(kind), int(ident), int(language)
        if key in trailers:
            parser.error(f"Duplicate trailer for {key}")
        trailers[key] = Path(file).read_bytes()
    args.output.write_bytes(resource_object(args.source.read_bytes(), args.codepage,
                                            args.version, trailers,
                                            args.file_alignment, args.padding.encode("ascii")))
