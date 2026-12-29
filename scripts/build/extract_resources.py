"""Extract bitmaps, icons, cursors and trailers from a PE image for the resource compiler."""

import argparse
from pathlib import Path
from struct import pack, unpack_from


CURSOR, BITMAP, ICON, GROUP_CURSOR, GROUP_ICON = 1, 2, 3, 12, 14
KINDS = {"bitmap": BITMAP, "cursor": GROUP_CURSOR, "icon": GROUP_ICON}


class Image:
    def __init__(self, data: bytes):
        self.data = data
        pe = unpack_from("<I", data, 0x3c)[0]
        if data[:2] != b"MZ" or data[pe:pe + 4] != b"PE\0\0":
            raise ValueError("Expected a PE image")
        count, optional_size = unpack_from("<H12xH", data, pe + 6)
        table = pe + 24 + optional_size
        # Virtual address, raw size and raw offset of each section.
        self.sections = [unpack_from("<III", data, table + 40 * i + 12) for i in range(count)]
        self.root = self.offset(unpack_from("<I", data, pe + 24 + 112)[0])

    def offset(self, rva: int) -> int:
        for address, size, raw in self.sections:
            if address <= rva < address + size:
                return raw + rva - address
        raise ValueError(f"RVA {rva:#x} has no file data")

    def children(self, directory: int) -> dict:
        named, numeric = unpack_from("<HH", self.data, directory + 12)
        entries = (unpack_from("<II", self.data, directory + 16 + 8 * i)
                   for i in range(named, named + numeric))
        return {ident: self.root + (child & 0x7fffffff) for ident, child in entries}

    def resource(self, kind: int, ident: int) -> tuple[int, int]:
        """Return the file offset and size of a resource with one language."""
        languages = self.children(self.children(self.children(self.root)[kind])[ident])
        if len(languages) != 1:
            raise ValueError(f"Resource {kind}/{ident} has {len(languages)} languages")
        rva, size = unpack_from("<II", self.data, *languages.values())
        return self.offset(rva), size

    def payload(self, kind: int, ident: int) -> bytes:
        start, size = self.resource(kind, ident)
        return self.data[start:start + size]

    def trailer(self, kind: int, ident: int) -> bytes:
        """Return the data between a resource and its DWORD alignment."""
        start, size = self.resource(kind, ident)
        marker, length = unpack_from("<BH", self.data, start + size)
        if marker != 1:
            raise ValueError(f"Resource {kind}/{ident} has no trailer")
        return self.data[start + size + 3:start + size + 3 + length]


def bitmap_file(dib: bytes) -> bytes:
    header, bits, compression, used = unpack_from("<I10xHI12xI", dib)
    if header < 40 or compression > 2:
        raise ValueError("Expected a DIB without color masks")
    colors = used or (1 << bits if bits <= 8 else 0)
    return b"BM" + pack("<IHHI", 14 + len(dib), 0, 0, 14 + header + 4 * colors) + dib


def group_file(image: Image, kind: int, ident: int) -> bytes:
    """Rebuild an .ico or .cur file from a group and its images."""
    group = image.payload(kind, ident)
    reserved, file_type, count = unpack_from("<HHH", group)
    directory = bytearray(pack("<HHH", reserved, file_type, count))
    images = bytearray()
    for i in range(count):
        entry = group[6 + 14 * i:20 + 14 * i]
        data = image.payload(CURSOR if kind == GROUP_CURSOR else ICON, unpack_from("<H", entry, 12)[0])
        if kind == GROUP_CURSOR:
            # The group stores 16-bit sizes with a doubled height. The hotspot
            # moves from the start of the image to the file directory.
            width, height, _, bits = unpack_from("<HHHH", entry)
            colors = 1 << bits if bits < 8 else 0
            fields = pack("<BBBB", width & 0xff, height // 2 & 0xff, colors, 0) + data[:4]
            data = data[4:]
        else:
            fields = entry[:8]
        directory += fields + pack("<II", len(data), 6 + 16 * count + len(images))
        images += data
    return bytes(directory + images)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path)
    parser.add_argument("output", type=Path, help="Output directory")
    parser.add_argument("--resource", nargs=3, action="append", default=[],
                        metavar=("KIND", "ID", "FILE"), help="KIND is bitmap, icon or cursor")
    parser.add_argument("--all-bitmaps", action="store_true",
                        help="Write every numbered bitmap as <ID>.bmp")
    parser.add_argument("--trailer", nargs=3, action="append", default=[],
                        metavar=("TYPE", "ID", "FILE"))
    args = parser.parse_args()
    image = Image(args.image.read_bytes())
    args.output.mkdir(parents=True, exist_ok=True)
    for name, ident, file in args.resource:
        kind = KINDS[name]
        data = (bitmap_file(image.payload(kind, int(ident))) if kind == BITMAP
                else group_file(image, kind, int(ident)))
        (args.output / file).write_bytes(data)
    if args.all_bitmaps:
        for ident in image.children(image.children(image.root)[BITMAP]):
            (args.output / f"{ident}.bmp").write_bytes(bitmap_file(image.payload(BITMAP, ident)))
    for kind, ident, file in args.trailer:
        (args.output / file).write_bytes(image.trailer(int(kind), int(ident)))
