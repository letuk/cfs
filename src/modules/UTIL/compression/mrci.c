#include "compression/compression.h"
#include <setjmp.h>
#include <string.h>
#include <stdlib.h>

enum {
    BLOCK_SIZE = 512,
    WINDOW_SIZE = 0x113f,
    HASH_SIZE = 0x2000
};

// Both formats share one bit stream and one dictionary.
// GLOBAL: UTIL 0x20aa8878
static unsigned g_bytesLeft;

// GLOBAL: UTIL 0x20aa8880
static unsigned g_previous[WINDOW_SIZE];

// GLOBAL: UTIL 0x20aacd7c
static unsigned char* g_cursor;

// GLOBAL: UTIL 0x20aacd80
static unsigned g_bits;

// GLOBAL: UTIL 0x20aacd84
static unsigned g_bitCount;

// GLOBAL: UTIL 0x20aacd88
static unsigned g_head[HASH_SIZE];

// GLOBAL: UTIL 0x20ab4d88
static jmp_buf g_overflow;

static void ResetDictionary(void);
static void WriteByte(unsigned value);
static void WriteLiteral1(unsigned value);
static void WriteBits(unsigned bits, unsigned count);
static void WriteMatch1(unsigned distance, unsigned length);
static void WriteLength(unsigned length);
static void WriteLiteral2(unsigned value);
static void WriteMatch2(unsigned distance, unsigned length);
static unsigned ReadBit(void);
static unsigned ReadBits(unsigned count);
static void CopyMatch(unsigned char** output, unsigned distance, unsigned length);

// Original: UTIL.DLL 0x20aa3e10
// FUNCTION: UTIL 0x20aa3e10
unsigned Mrci1MaxCompress(unsigned char* source, unsigned sourceSize, unsigned char* target, unsigned targetSize)
{
    unsigned position, blockEnd, candidate, match, length;
    unsigned char* lastByte;

    g_bitCount = 8;
    g_bits = 0;
    g_cursor = target;
    g_bytesLeft = min(sourceSize, targetSize);
    if (g_bytesLeft < 4)
        return -1;

    *g_cursor++ = 'D';
    *g_cursor++ = 'S';
    *g_cursor++ = 0;
    *g_cursor++ = 1;
    g_bytesLeft -= 4;
    if (!sourceSize--)
        return 0;

    ResetDictionary();
    if (setjmp(g_overflow))
        return -1;

    // Search the most recent occurrence of each two-byte hash first.
    position = 0;
    length = 0;
    for (blockEnd = BLOCK_SIZE - 1; blockEnd <= sourceSize + BLOCK_SIZE - 1; blockEnd += BLOCK_SIZE) {
        if (blockEnd > sourceSize)
            blockEnd = sourceSize;
        lastByte = source + blockEnd;

        while (position < blockEnd) {
            unsigned hash = (source[position] + (source[position + 1] << 8)) & (HASH_SIZE - 1);
            candidate = g_head[hash];
            g_head[hash] = position;
            g_previous[position % WINDOW_SIZE] = candidate;

            for (; candidate < position; candidate = g_previous[candidate % WINDOW_SIZE]) {
                unsigned char* current;
                unsigned char* previous;
                unsigned count;

                if (position - candidate > WINDOW_SIZE - 1)
                    break;
                current = source + position;
                previous = source + candidate;
                if (current[length] == previous[length] &&
                    current[0] + (current[1] << 8) == previous[0] + (previous[1] << 8)) {
                    current += 2;
                    previous += 2;
                    while (current <= lastByte && *current == *previous++)
                        ++current;
                    count = current - (source + position);
                    if (count > length) {
                        length = count;
                        match = candidate;
                        if (current > lastByte)
                            break;
                    }
                }
            }

            if (length >= 2) {
                WriteMatch1(position - match, length);
                if (position + length >= sourceSize) {
                    position += length;
                    length = 0;
                    break;
                }
                // Index the rest of the match for the next search. Its start is the window slot from here on.
                match = ++position % WINDOW_SIZE;
                --length;
                while (length) {
                    hash = (source[position] + (source[position + 1] << 8)) & (HASH_SIZE - 1);
                    candidate = g_head[hash];
                    g_head[hash] = position++;
                    g_previous[match++] = candidate;
                    if (match >= WINDOW_SIZE)
                        match = 0;
                    --length;
                }
            } else {
                WriteLiteral1(source[position++]);
                length = 0;
            }
        }

        // Retail hashes the final byte with its successor, even past the input.
        if (position == blockEnd) {
            unsigned hash = (source[position] + (source[position + 1] << 8)) & (HASH_SIZE - 1);
            candidate = g_head[hash];
            g_head[hash] = position;
            g_previous[position % WINDOW_SIZE] = candidate;
            WriteLiteral1(source[position++]);
        }
        WriteMatch1(WINDOW_SIZE, 0); // End of block.
    }

    if (g_bitCount != 8)
        WriteByte(g_bits);
    if ((unsigned)(g_cursor - target) <= sourceSize)
        return g_cursor - target;
    return -1;
}

// Original: UTIL.DLL 0x20aa4140
// FUNCTION: UTIL 0x20aa4140
static void ResetDictionary(void)
{
    memset(g_head, -1, sizeof(g_head));
}

// Original: UTIL.DLL 0x20aa4160
// FUNCTION: UTIL 0x20aa4160
static void WriteByte(unsigned value)
{
    if (!g_bytesLeft--)
        longjmp(g_overflow, 1);
    *g_cursor++ = (unsigned char)value;
}

// Original: UTIL.DLL 0x20aa41a0
// FUNCTION: UTIL 0x20aa41a0
static void WriteLiteral1(unsigned value)
{
    WriteBits(((value & 0x80) ? 1 : 2) | (value << 2), 9);
}

// Original: UTIL.DLL 0x20aa41d0
// FUNCTION: UTIL 0x20aa41d0
static void WriteBits(unsigned bits, unsigned count)
{
    do {
        if (count > g_bitCount) {
            count -= g_bitCount;
            g_bits |= bits << (8 - g_bitCount);
            bits >>= g_bitCount;
            WriteByte(g_bits);
            g_bitCount = 8;
            g_bits = 0;
        } else {
            g_bits |= (bits & ((1U << count) - 1)) << (8 - g_bitCount);
            g_bitCount -= count;
            if (!g_bitCount) {
                WriteByte(g_bits);
                g_bitCount = 8;
                g_bits = 0;
            }
            return;
        }
    } while (count);
}

// Original: UTIL.DLL 0x20aa4270
// FUNCTION: UTIL 0x20aa4270
static void WriteMatch1(unsigned distance, unsigned length)
{
    if (distance <= 63)
        WriteBits(distance << 2, 8);
    else if (distance <= 319)
        WriteBits(((distance - 64) * 8) | 3, 11);
    else
        WriteBits(((distance - 320) * 8) | 7, 15);
    if (length)
        WriteLength(length);
}

// Original: UTIL.DLL 0x20aa42c0
// FUNCTION: UTIL 0x20aa42c0
static void WriteLength(unsigned length)
{
    unsigned prefix, prefixBits, extraBits, extra;

    // A run of zero bits followed by one selects the range of the length.
    // The shortest range has no extra bits and leaves the value uninitialized.
    if (length <= 2) {
        prefix = 1;
        prefixBits = 1;
        extraBits = 0;
    } else if (length <= 4) {
        prefix = 2;
        prefixBits = 2;
        extra = length - 3;
        extraBits = 1;
    } else if (length <= 8) {
        prefix = 4;
        prefixBits = 3;
        extra = length - 5;
        extraBits = 2;
    } else if (length <= 16) {
        prefix = 8;
        prefixBits = 4;
        extra = length - 9;
        extraBits = 3;
    } else if (length <= 32) {
        prefix = 16;
        prefixBits = 5;
        extra = length - 17;
        extraBits = 4;
    } else if (length <= 64) {
        prefix = 32;
        prefixBits = 6;
        extra = length - 33;
        extraBits = 5;
    } else if (length <= 128) {
        prefix = 64;
        prefixBits = 7;
        extra = length - 65;
        extraBits = 6;
    } else if (length <= 256) {
        prefix = 128;
        prefixBits = 8;
        extra = length - 129;
        extraBits = 7;
    } else {
        prefix = 256;
        prefixBits = 9;
        extra = length - 257;
        extraBits = 8;
    }
    WriteBits(prefix, prefixBits);
    if (extraBits)
        WriteBits(extra, extraBits);
}

// Original: UTIL.DLL 0x20aa43d0
// FUNCTION: UTIL 0x20aa43d0
unsigned Mrci2MaxCompress(unsigned char* source, unsigned sourceSize, unsigned char* target, unsigned targetSize)
{
    unsigned position, blockEnd, candidate, match, length;
    unsigned char* lastByte;

    g_bitCount = 8;
    g_bits = 0;
    g_cursor = target;
    g_bytesLeft = min(sourceSize, targetSize);
    if (g_bytesLeft < 4)
        return -1;

    *g_cursor++ = 'J';
    *g_cursor++ = 'M';
    *g_cursor++ = 0;
    *g_cursor++ = 1;
    g_bytesLeft -= 4;
    if (!sourceSize--)
        return 0;

    ResetDictionary();
    if (setjmp(g_overflow))
        return -1;

    // Search the most recent occurrence of each two-byte hash first.
    position = 0;
    length = 0;
    for (blockEnd = BLOCK_SIZE - 1; blockEnd <= sourceSize + BLOCK_SIZE - 1; blockEnd += BLOCK_SIZE) {
        if (blockEnd > sourceSize)
            blockEnd = sourceSize;
        lastByte = source + blockEnd;

        while (position < blockEnd) {
            unsigned hash = (source[position] + (source[position + 1] << 8)) & (HASH_SIZE - 1);
            candidate = g_head[hash];
            g_head[hash] = position;
            g_previous[position % WINDOW_SIZE] = candidate;

            for (; candidate < position; candidate = g_previous[candidate % WINDOW_SIZE]) {
                unsigned char* current;
                unsigned char* previous;
                unsigned count;

                if (position - candidate > WINDOW_SIZE - 1)
                    break;
                current = source + position;
                previous = source + candidate;
                if (current[length] == previous[length] &&
                    current[0] + (current[1] << 8) == previous[0] + (previous[1] << 8)) {
                    current += 2;
                    previous += 2;
                    while (current <= lastByte && *current == *previous++)
                        ++current;
                    count = current - (source + position);
                    if (count > length) {
                        length = count;
                        match = candidate;
                        if (current > lastByte)
                            break;
                    }
                }
            }

            if (length >= 3) {
                WriteMatch2(position - match, length);
                if (position + length >= sourceSize) {
                    position += length;
                    length = 0;
                    break;
                }
                // Index the rest of the match for the next search. Its start is the window slot from here on.
                match = ++position % WINDOW_SIZE;
                --length;
                while (length) {
                    hash = (source[position] + (source[position + 1] << 8)) & (HASH_SIZE - 1);
                    candidate = g_head[hash];
                    g_head[hash] = position++;
                    g_previous[match++] = candidate;
                    if (match >= WINDOW_SIZE)
                        match = 0;
                    --length;
                }
            } else {
                WriteLiteral2(source[position++]);
                length = 0;
            }
        }

        // Retail hashes the final byte with its successor, even past the input.
        if (position == blockEnd) {
            unsigned hash = (source[position] + (source[position + 1] << 8)) & (HASH_SIZE - 1);
            candidate = g_head[hash];
            g_head[hash] = position;
            g_previous[position % WINDOW_SIZE] = candidate;
            WriteLiteral2(source[position++]);
        }
        WriteMatch2(WINDOW_SIZE, 0); // End of block.
    }

    if (g_bitCount != 8)
        WriteByte(g_bits);
    if ((unsigned)(g_cursor - target) <= sourceSize)
        return g_cursor - target;
    return -1;
}

// Original: UTIL.DLL 0x20aa4700
// FUNCTION: UTIL 0x20aa4700
static void WriteLiteral2(unsigned value)
{
    if (value & 0x80) {
        WriteBits((value << 2) | 3, 9);
        return;
    }
    WriteBits(value * 2, 8);
}

// Original: UTIL.DLL 0x20aa4730
// FUNCTION: UTIL 0x20aa4730
static void WriteMatch2(unsigned distance, unsigned length)
{
    if (distance <= 63)
        WriteBits((distance << 3) | 1, 9);
    else if (distance <= 319)
        WriteBits(((distance - 64) << 4) | 5, 12);
    else
        WriteBits(((distance - 320) << 4) | 13, 16);
    if (length)
        WriteLength(length - 1);
}

// Original: UTIL.DLL 0x20aa4780
// FUNCTION: UTIL 0x20aa4780
unsigned Mrci1Decompress(unsigned char* source, unsigned sourceSize, unsigned char* target, unsigned targetSize)
{
    unsigned char* output;
    unsigned code, distance, extraBits, length;

    g_bits = 0;
    g_bitCount = 0;
    g_cursor = source;
    g_bytesLeft = sourceSize;
    if (sourceSize <= 4 || *g_cursor++ != 'D' || *g_cursor++ != 'S')
        return -1;

    g_bytesLeft -= 4;
    g_cursor += 2;
    output = target;
    if (setjmp(g_overflow))
        return -1;

    // Retail checks output capacity only at block markers and trusts match distances.
    for (;;) {
        code = ReadBits(2);
        if (code == 1) {
            *output++ = ReadBits(7) | 0x80;
            continue;
        }
        if (code == 2) {
            *output++ = ReadBits(7);
            continue;
        }

        if (code == 0)
            distance = ReadBits(6);
        else if (ReadBit() == 0)
            distance = ReadBits(8) + 64;
        else
            distance = ReadBits(12) + 320;

        if (distance == WINDOW_SIZE) {
            if ((unsigned)(output - target) >= targetSize)
                return output - target;
            continue;
        }

        extraBits = 0;
        while (!ReadBit())
            ++extraBits;
        if (extraBits)
            length = ReadBits(extraBits) + (1U << extraBits) + 1;
        else
            length = 2;
        CopyMatch(&output, distance, length);
    }
}

// Original: UTIL.DLL 0x20aa4900
// FUNCTION: UTIL 0x20aa4900
static unsigned ReadBit(void)
{
    unsigned bit;

    if (g_bitCount) {
        --g_bitCount;
        bit = g_bits & 1;
        g_bits >>= 1;
        return bit;
    }
    if (!g_bytesLeft--)
        longjmp(g_overflow, 1);
    g_bitCount = 7;
    g_bits = *g_cursor++;
    bit = g_bits & 1;
    g_bits >>= 1;
    return bit;
}

// Original: UTIL.DLL 0x20aa4970
// FUNCTION: UTIL 0x20aa4970
static unsigned ReadBits(unsigned count)
{
    unsigned result, shift, remaining;

    if (count <= g_bitCount) {
        result = g_bits;
        g_bitCount -= count;
        g_bits >>= count;
    } else {
        result = 0;
        shift = 0;
        remaining = count;
        do {
            if (!g_bitCount) {
                if (!g_bytesLeft--)
                    longjmp(g_overflow, 1);
                g_bitCount = 8;
                g_bits = *g_cursor++;
            }
            result |= g_bits << shift;
            if (g_bitCount >= remaining) {
                g_bitCount -= remaining;
                g_bits >>= remaining;
                break;
            }
            remaining -= g_bitCount;
            shift += g_bitCount;
            g_bitCount = 0;
        } while (remaining);
    }
    return result & ((1U << count) - 1);
}

// Original: UTIL.DLL 0x20aa4a40
// FUNCTION: UTIL 0x20aa4a40
static void CopyMatch(unsigned char** output, unsigned distance, unsigned length)
{
    unsigned char* target = *output;
    unsigned char* source = target - distance;

    // Forward copying allows the match to repeat its own output.
    *output += length;
    while (length--)
        *target++ = *source++;
}

// Original: UTIL.DLL 0x20aa4a80
// FUNCTION: UTIL 0x20aa4a80
unsigned Mrci2Decompress(unsigned char* source, unsigned sourceSize, unsigned char* target, unsigned targetSize)
{
    unsigned char* output;
    unsigned code, distance, extraBits, length;

    g_bits = 0;
    g_bitCount = 0;
    g_cursor = source;
    g_bytesLeft = sourceSize;
    if (sourceSize <= 4 || *g_cursor++ != 'J' || *g_cursor++ != 'M')
        return -1;

    g_bytesLeft -= 4;
    g_cursor += 2;
    output = target;
    if (setjmp(g_overflow))
        return -1;

    // Retail checks output capacity only at block markers and trusts match distances.
    for (;;) {
        code = ReadBit();
        if (code == 0) {
            *output++ = ReadBits(7);
            continue;
        }
        code = ReadBit();
        if (code == 1) {
            *output++ = ReadBits(7) | 0x80;
            continue;
        }

        if (ReadBit() == 0)
            distance = ReadBits(6);
        else if (ReadBit() == 0)
            distance = ReadBits(8) + 64;
        else
            distance = ReadBits(12) + 320;

        if (distance == WINDOW_SIZE) {
            if ((unsigned)(output - target) >= targetSize)
                return output - target;
            continue;
        }

        extraBits = 0;
        while (!ReadBit())
            ++extraBits;
        if (extraBits)
            length = ReadBits(extraBits) + (1U << extraBits) + 1;
        else
            length = 2;
        CopyMatch(&output, distance, length + 1);
    }
}
