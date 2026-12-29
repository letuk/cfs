#ifndef UTIL_COMPRESSION_H
#define UTIL_COMPRESSION_H

// Microsoft Realtime Compression Interface as in DoubleSpace ("DS", type 1) and
// DriveSpace ("JM", type 2). All functions return the size of the result or -1.
unsigned Mrci1MaxCompress(unsigned char* source, unsigned sourceSize, unsigned char* target, unsigned targetSize); // 0x20aa3e10
unsigned Mrci2MaxCompress(unsigned char* source, unsigned sourceSize, unsigned char* target, unsigned targetSize); // 0x20aa43d0
unsigned Mrci1Decompress(unsigned char* source, unsigned sourceSize, unsigned char* target, unsigned targetSize); // 0x20aa4780
unsigned Mrci2Decompress(unsigned char* source, unsigned sourceSize, unsigned char* target, unsigned targetSize); // 0x20aa4a80

unsigned Compress1(unsigned char* source, unsigned sourceSize, unsigned char* target, unsigned targetSize); // 0x20aa4c00
unsigned Compress2(unsigned char* source, unsigned sourceSize, unsigned char* target, unsigned targetSize); // 0x20aa4c20
unsigned Decompress1(unsigned char* source, unsigned sourceSize, unsigned char* target, unsigned targetSize); // 0x20aa4c40
unsigned Decompress2(unsigned char* source, unsigned sourceSize, unsigned char* target, unsigned targetSize); // 0x20aa4c60

#endif
