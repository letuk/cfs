"""Unpack a file of a Microsoft setup disk in KWAJ format, method 3 (LZ77 and Huffman codes)."""
import struct
import sys

SIGNATURE = b"KWAJ\x88\xf0\x27\xd1"


class EndOfData(Exception):
    pass


class BitReader:
    def __init__(self, data):
        self.data = data
        self.position = 0

    def read(self, count):
        if self.position + count > len(self.data) * 8:
            raise EndOfData
        start = self.position >> 3
        window = int.from_bytes(self.data[start : start + 4].ljust(4, b"\0"), "big")
        self.position += count
        return window >> (32 - (self.position - count & 7) - count) & (1 << count) - 1


def read_lengths(bits, kind, count):
    """Read the code lengths of one Huffman table."""
    if kind == 0:
        return [count.bit_length() - 1] * count
    if kind == 3:
        return [bits.read(4) for _ in range(count)]
    lengths = [bits.read(4)]
    while len(lengths) < count:
        length = lengths[-1]
        if kind == 1:
            if bits.read(1):
                length = bits.read(4) if bits.read(1) else length + 1
        else:
            step = bits.read(2)
            length = bits.read(4) if step == 3 else length + step - 1
        lengths.append(length)
    return lengths


def build_codes(lengths):
    codes = {}
    code = 0
    for length in range(1, 17):
        for symbol, symbol_length in enumerate(lengths):
            if symbol_length == length:
                codes[length, code] = symbol
                code += 1
        code <<= 1
    return codes


def read_symbol(bits, codes):
    code = 0
    for length in range(1, 17):
        code = code << 1 | bits.read(1)
        if (length, code) in codes:
            return codes[length, code]
    raise ValueError("invalid code")


def unpack(data):
    method, offset = struct.unpack_from("<HH", data, 8)
    if data[:8] != SIGNATURE or method != 3:
        raise ValueError("not a KWAJ file with method 3")
    bits = BitReader(data[offset:])
    kinds = [bits.read(4) for _ in range(6)]
    match, match_after_run, run, distance, literal = (
        build_codes(read_lengths(bits, kind, count))
        for kind, count in zip(kinds, (16, 16, 32, 64, 256))
    )
    output = bytearray(b" " * 4096)
    after_run = False
    try:
        while True:
            length = read_symbol(bits, match_after_run if after_run else match)
            if length:
                back = (read_symbol(bits, distance) << 6 | bits.read(6)) or 4096
                for _ in range(length + 2):
                    output.append(output[-back])
                after_run = False
            else:
                count = read_symbol(bits, run) + 1
                for _ in range(count):
                    output.append(read_symbol(bits, literal))
                after_run = count != 32
    except EndOfData:
        return bytes(output[4096:])


if __name__ == "__main__":
    with open(sys.argv[1], "rb") as source:
        unpacked = unpack(source.read())
    with open(sys.argv[2], "wb") as target:
        target.write(unpacked)
