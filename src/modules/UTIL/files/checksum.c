#include "module/functions.h"

// Not static: retail places the table behind the variables of all objects.
// GLOBAL: UTIL 0x20ab4de0
unsigned g_crcTable[256];

// Original: UTIL.DLL 0x20aa20a0
// FUNCTION: UTIL 0x20aa20a0
void InitializeChecksum(void)
{
    unsigned i;
    for (i = 0; i < 256; ++i) {
        unsigned crc = i;
        int bits = 8;
        do {
            if (crc & 1)
                crc = (crc >> 1) ^ 0xedb88320;
            else
                crc >>= 1;
        } while (--bits);
        g_crcTable[i] = crc;
    }
}

// Original: UTIL.DLL 0x20aa20e0
// FUNCTION: UTIL 0x20aa20e0
unsigned CalculateChecksum(const unsigned char* data, unsigned size)
{
    const unsigned char* cursor = data;
    unsigned crc = ~0u;
    while (size--) {
        crc = (crc >> 8) ^ g_crcTable[(crc & 0xff) ^ *cursor];
        ++cursor;
    }
    return ~crc;
}
