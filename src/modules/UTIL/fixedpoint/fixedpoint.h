#ifndef UTIL_FIXEDPOINT_H
#define UTIL_FIXEDPOINT_H

#include "module/imports.h"

// Assembler, fixedpoint/fixedpoint.asm. Angles have 16 bits for a full turn, sines, cosines
// and factors 15 fraction bits.
void ModuleInit(void); // 0x20aa5860
void ModuleDeinit(void); // 0x20aa5892

void MultiplyFixed48(const SIF48* value, short factor, SIF48* product); // 0x20aa5893
int VectorLength(short x, short y); // 0x20aa58f5
void SinCos(unsigned short angle, short* sine, short* cosine); // 0x20aa5966
void DivideFixed48(const SIF48* value, unsigned short divisor, SIF48* quotient); // 0x20aa59fe
unsigned SquareRoot64(const __int64* square); // 0x20aa5a5b
unsigned SquareRoot32(unsigned square); // 0x20aa5aa1
unsigned SquareRoot16(unsigned short square); // 0x20aa5ace
void RotatePoint(int x, int y, short sine, short cosine, int* rotatedX, int* rotatedY); // 0x20aa5af5
int ArcSine(short sine, short cosine); // 0x20aa5b4e
int VectorAngle(int x, int y); // 0x20aa5c6d
void MetersToLongitude(const SIF48* meters, const SIF48* latitude, ANGL48* longitude); // 0x20aa5ce9
void ShortMetersToLongitude(const int* meters, const SIF48* latitude, ANGL48* longitude); // 0x20aa5daf
void LongitudeToMeters(const ANGL48* longitude, const SIF48* latitude, SIF48* meters); // 0x20aa5ddf
void RotateVector(const short* angles, const short* vector, int* rotated); // 0x20aa5eee
void ConvertPosition24(const void* source, LATLONALT* target); // 0x20aa6005
void ComparePositions(const LATLONALT* from, const LATLONALT* to, unsigned char options, unsigned* distance, unsigned short* bearing, unsigned char* scale); // 0x20aa6041
void ComparePoints(const int* from, const int* to, unsigned char options, unsigned* distance, unsigned short* bearing); // 0x20aa61c9
int Random(void); // 0x20aa6295
int Random32(void); // 0x20aa62bc
void AddPositions(LATLONALT* sum, const LATLONALT* a, const LATLONALT* b); // 0x20aa62d4
void SubtractPositions(LATLONALT* difference, const LATLONALT* a, const LATLONALT* b); // 0x20aa6329
void CopyPosition(LATLONALT* target, const LATLONALT* source); // 0x20aa637e
int EqualPositions(const LATLONALT* a, const LATLONALT* b); // 0x20aa6398
void ShiftRight48(SIF48* target, const SIF48* source, int bits); // 0x20aa63f5
int RoundToInteger(double value); // 0x20aa6424
unsigned RoundToUnsigned(double value); // 0x20aa643d

#endif
