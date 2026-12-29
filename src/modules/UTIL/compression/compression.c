#include "compression/compression.h"

// Original: UTIL.DLL 0x20aa4c00
// FUNCTION: UTIL 0x20aa4c00
unsigned Compress1(unsigned char* source, unsigned sourceSize, unsigned char* target, unsigned targetSize)
{
    return Mrci1MaxCompress(source, sourceSize, target, targetSize);
}

// Original: UTIL.DLL 0x20aa4c20
// FUNCTION: UTIL 0x20aa4c20
unsigned Compress2(unsigned char* source, unsigned sourceSize, unsigned char* target, unsigned targetSize)
{
    return Mrci2MaxCompress(source, sourceSize, target, targetSize);
}

// Original: UTIL.DLL 0x20aa4c40
// FUNCTION: UTIL 0x20aa4c40
unsigned Decompress1(unsigned char* source, unsigned sourceSize, unsigned char* target, unsigned targetSize)
{
    return Mrci1Decompress(source, sourceSize, target, targetSize);
}

// Original: UTIL.DLL 0x20aa4c60
// FUNCTION: UTIL 0x20aa4c60
unsigned Decompress2(unsigned char* source, unsigned sourceSize, unsigned char* target, unsigned targetSize)
{
    return Mrci2Decompress(source, sourceSize, target, targetSize);
}
