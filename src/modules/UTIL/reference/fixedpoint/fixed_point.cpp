// Readable reference for fixedpoint/fixedpoint.asm.

#include <float.h>
#include <math.h>
extern "C" {
#include "module/imports.h"
#include "fixedpoint/fixedpoint.h"
#include "files/files.h"
#include "positions/positions.h"
}
#include "tables.h"

namespace {

const int quarterTurn = 0x4000;
const int halfTurn = 0x8000;
unsigned randomSeed = 12345;

enum CompareOptions {
    compareDistance = 1,
    compareBearing = 2,
    comparePrecise = 4,
    compareLevel = 8
};

// Reconstruction helpers. The padding word is outside the number.
__int64 FixedValue(const SIF48& value)
{
    return (__int64)value.i * 65536 + value.f;
}

__int64 FixedValue(const ANGL48& value)
{
    return (__int64)(long)value.hi * 65536 + value.lo;
}

void StoreFixed(SIF48& target, __int64 value)
{
    target.i = (long)(value >> 16);
    target.f = (unsigned short)value;
}

void StoreFixed(ANGL48& target, __int64 value)
{
    target.hi = (unsigned long)(value >> 16);
    target.lo = (unsigned short)value;
}

// Original: UTIL.DLL 0x20aa5916
int InterpolateCosine(int angle)
{
    if (angle == quarterTurn)
        return 0;
    int index = angle / 128;
    int start = cosineTable[index];
    int change = cosineTable[index + 1] - start;
    // Round the falling slope down before reducing to 15 fraction bits.
    return (start + ((change * (angle % 128)) >> 7)) >> 1;
}

// Original: UTIL.DLL 0x20aa5b94
int InterpolateArcSine(int magnitude)
{
    int step = 512;
    int index = magnitude / step;
    if (magnitude >= 0x7e00) {
        step = 32;
        index = 72 + (magnitude & 0x1ff) / step;
    } else if (magnitude >= 0x7800) {
        step = 128;
        index = 60 + (magnitude - 0x7800) / step;
    }
    int start = arcSineTable[index];
    return start + (arcSineTable[index + 1] - start) * (magnitude % step) / step;
}

// Original: UTIL.DLL 0x20aa5c3d
int InterpolateArcTangent(unsigned ratio)
{
    int index = ratio >> 8;
    int start = arcTangentTable[index];
    return start + (arcTangentTable[index + 1] - start) * (ratio & 255) / 256;
}

// Reconstruction helper. The table covers both hemispheres by symmetry.
unsigned Circumference(const SIF48& latitude)
{
    __int64 offset = FixedValue(latitude);
    if (offset < 0)
        offset = -offset;
    int index = (int)(offset >> 33);
    // The interpolation loses the lowest bit of the latitude.
    unsigned fraction = (unsigned)(offset >> 1);
    unsigned fall = longitudeScale[index] - longitudeScale[index + 1];
    return longitudeScale[index] - (unsigned)(((__int64)fall * fraction + (1i64 << 31)) >> 32);
}

// Reconstruction helper for the processor's integer rounding modes.
__int64 Rounded(double value)
{
    // An invalid conversion produces the most negative integer.
    if (!(value >= -9223372036854775808.0 && value < 9223372036854775808.0))
        return -9223372036854775807i64 - 1;

    __int64 whole = (__int64)value;
    double remainder = value - (double)whole;
    switch (_controlfp(0, 0) & _MCW_RC) {
    case _RC_DOWN:
        return whole - (remainder < 0);
    case _RC_UP:
        return whole + (remainder > 0);
    case _RC_NEAR:
        if (fabs(remainder) > 0.5 || (fabs(remainder) == 0.5 && (whole & 1)))
            return whole + (remainder < 0 ? -1 : 1);
    }
    return whole;
}

// Reconstruction helper for FSQRT followed by integer rounding.
unsigned RoundedRoot(__int64 square)
{
    double estimate = sqrt((double)square);
    unsigned control = _controlfp(0, 0);
    if ((control & _MCW_PC) != _PC_64)
        return (unsigned)Rounded(estimate);

    // At extended precision a double estimate can lose the last bits
    // of a large square. Recover the integer part and the exact remainder.
    __int64 root = (__int64)estimate;
    __int64 remainder = square - root * root;
    if (remainder < 0) {
        --root;
        remainder += 2 * root + 1;
    }
    if ((control & _MCW_RC) == _RC_UP)
        return (unsigned)root + (remainder != 0);
    if ((control & _MCW_RC) == _RC_NEAR) {
        // Above 2^31, sqrt(n*n + n) rounds to n + 0.5 in extended
        // precision. The integer conversion then chooses the even neighbor.
        if (root >= 0x80000000u && remainder == root)
            return (unsigned)root + ((unsigned)root & 1);
        return (unsigned)root + (remainder > root);
    }
    return (unsigned)root;
}

} // namespace

extern "C" {

// Original: UTIL.DLL 0x20aa5860
void ModuleInit(void)
{
    randomSeed = ImportTable.api.link->application_time_get();
    InitializeRandomFraction();
    InitializeChecksum();
}

// Original: UTIL.DLL 0x20aa5892
void ModuleDeinit(void)
{
}

// Original: UTIL.DLL 0x20aa5893
void MultiplyFixed48(const SIF48* value, short factor, SIF48* product)
{
    // The full product has 32 fraction bits and occupies the padding too.
    unsigned __int64 result = (unsigned __int64)(FixedValue(*value) * factor) << 1;
    product->pad = (unsigned short)result;
    product->f = (unsigned short)(result >> 16);
    product->i = (long)(result >> 32);
}

// Original: UTIL.DLL 0x20aa58f5
int VectorLength(short x, short y)
{
    unsigned square = (unsigned)(x * x) + y * y;
    return square ? SquareRoot32(square) : 0;
}

// Original: UTIL.DLL 0x20aa5966
void SinCos(unsigned short angle, short* sine, short* cosine)
{
    int signedAngle = (short)angle;
    int magnitude = signedAngle < 0 ? -signedAngle : signedAngle;
    // The negative half turn is treated as one unit short of a half turn.
    if (magnitude == halfTurn)
        --magnitude;
    int acute = magnitude > quarterTurn ? halfTurn - magnitude : magnitude;
    int s = InterpolateCosine(quarterTurn - acute);
    int c = InterpolateCosine(acute);
    if (sine)
        *sine = (short)(signedAngle < 0 ? -s : s);
    if (cosine)
        *cosine = (short)(magnitude > quarterTurn ? -c : c);
}

// Original: UTIL.DLL 0x20aa59fe
void DivideFixed48(const SIF48* value, unsigned short divisor, SIF48* quotient)
{
    __int64 number = FixedValue(*value);
    __int64 magnitude = number < 0 ? -number : number;
    __int64 result = (magnitude * 32768) / divisor;
    // The high word is sign extended before the last shift. Bit 46 is
    // duplicated into bit 47, even for a positive quotient.
    if (result & (1i64 << 46))
        result |= 1i64 << 47;
    else
        result &= ~(1i64 << 47);
    StoreFixed(*quotient, number < 0 ? -result : result);
}

// Original: UTIL.DLL 0x20aa5a5b
unsigned SquareRoot64(const __int64* square)
{
    if (*square >= 0)
        return RoundedRoot(*square);
    // For the upper half of the unsigned range, retail drops two bits
    // before taking the root and doubles the rounded result.
    return 2 * RoundedRoot((unsigned __int64)*square >> 2);
}

// Original: UTIL.DLL 0x20aa5aa1
unsigned SquareRoot32(unsigned square)
{
    unsigned root = RoundedRoot(square);
    return root > 65535 ? 65535 : root;
}

// Original: UTIL.DLL 0x20aa5ace
unsigned SquareRoot16(unsigned short square)
{
    unsigned root = RoundedRoot(square);
    return root > 255 ? 255 : root;
}

// Original: UTIL.DLL 0x20aa5af5
void RotatePoint(int x, int y, short sine, short cosine, int* rotatedX, int* rotatedY)
{
    // Each product is truncated separately.
    int xc = (int)((__int64)x * cosine >> 15);
    int ys = (int)((__int64)y * sine >> 15);
    int yc = (int)((__int64)y * cosine >> 15);
    int xs = (int)((__int64)x * sine >> 15);
    *rotatedX = (unsigned)xc - ys;
    *rotatedY = (unsigned)yc + xs;
}

// Original: UTIL.DLL 0x20aa5b4e
int ArcSine(short sine, short cosine)
{
    // At -32768 the last table wraps to its first entry.
    int angle = InterpolateArcSine(sine < 0 ? -sine : sine);
    if (sine < 0)
        angle = -angle;
    return cosine < 0 ? halfTurn - angle : angle;
}

// Original: UTIL.DLL 0x20aa5c6d
int VectorAngle(int x, int y)
{
    unsigned east = x < 0 ? 0u - x : x;
    unsigned north = y < 0 ? 0u - y : y;
    int angle = quarterTurn / 2;
    if (east != north) {
        unsigned smaller = east < north ? east : north;
        unsigned larger = east < north ? north : east;
        unsigned ratio = (unsigned)(((__int64)smaller << 16) / larger);
        angle = InterpolateArcTangent(ratio);
        if (north > east)
            angle = quarterTurn - angle;
    }
    int offset = quadrant[2 * (x >= 0) + (y >= 0)] << 8;
    if (!(offset & quarterTurn))
        angle = quarterTurn - angle;
    return angle - offset;
}

// Original: UTIL.DLL 0x20aa5ce9
void MetersToLongitude(const SIF48* meters, const SIF48* latitude, ANGL48* longitude)
{
    __int64 distance = FixedValue(*meters);
    __int64 magnitude = distance < 0 ? -distance : distance;
    unsigned circumference = Circumference(*latitude);
    // The first division must fit a 32-bit quotient. A full turn faults.
    if ((magnitude >> 16) >= circumference) {
        RaiseException(EXCEPTION_INT_DIVIDE_BY_ZERO, 0, 0, NULL);
        return;
    }
    __int64 numerator = magnitude << 16;
    unsigned whole = (unsigned)(numerator / circumference);
    unsigned fraction = (unsigned)(((numerator % circumference) << 16) / circumference);
    // For negative distances the whole part is complemented even when
    // the fraction is zero. This makes an exact result one unit too low.
    if (distance < 0) {
        whole = ~whole;
        fraction = (unsigned short)(0u - fraction);
    }
    longitude->hi = whole;
    longitude->lo = (unsigned short)fraction;
}

// Original: UTIL.DLL 0x20aa5daf
void ShortMetersToLongitude(const int* meters, const SIF48* latitude, ANGL48* longitude)
{
    // The input already has 16 fraction bits.
    SIF48 distance;
    StoreFixed(distance, *meters);
    MetersToLongitude(&distance, latitude, longitude);
}

// Original: UTIL.DLL 0x20aa5ddf
void LongitudeToMeters(const ANGL48* longitude, const SIF48* latitude, SIF48* meters)
{
    __int64 turns = FixedValue(*longitude);
    __int64 magnitude = turns < 0 ? -turns : turns;
    unsigned circumference = Circumference(*latitude);
    __int64 distance = (__int64)(magnitude >> 32) * circumference;
    distance += ((__int64)(unsigned)magnitude * circumference) >> 32;
    StoreFixed(*meters, turns < 0 ? -distance : distance);
}

// Original: UTIL.DLL 0x20aa5eee
void RotateVector(const short* angles, const short* vector, int* rotated)
{
    short sine, cosine;
    SinCos(angles[1], &sine, &cosine);
    // Rotate about z and retain 16 fraction bits.
    int firstX = 2u * (vector[0] * cosine - vector[1] * sine);
    int firstY = 2u * (vector[1] * cosine + vector[0] * sine);

    SinCos(angles[0], &sine, &cosine);
    // Rotate about x, discarding the low 16 bits of each intermediate product.
    int secondZ = 2u * (vector[2] * cosine + (int)((__int64)firstY * sine >> 16));
    int finalY = 2u * ((int)((__int64)firstY * cosine >> 16) - vector[2] * sine);

    SinCos(angles[2], &sine, &cosine);
    __int64 finalZ = (__int64)secondZ * cosine - (__int64)firstX * sine;
    __int64 xCosine = (__int64)firstX * cosine;
    __int64 zSine = (__int64)secondZ * sine;
    __int64 finalX = xCosine + zSine;
    // The last addition drops the carry out of the low 32 bits.
    if ((unsigned)finalX < (unsigned)xCosine)
        finalX -= 1i64 << 32;
    rotated[0] = (int)(finalX >> 15);
    rotated[2] = (int)(finalZ >> 15);
    rotated[1] = finalY;
}

// Original: UTIL.DLL 0x20aa6005
void ConvertPosition24(const void* source, LATLONALT* target)
{
    const unsigned char* bytes = (const unsigned char*)source;
    target->lat.f = target->lon.lo = target->alt.f = 0;
    int latitude = bytes[0] + (bytes[1] << 8) + (signed char)bytes[2] * 65536;
    target->lat.i = latitude * 2;
    target->lon.hi = (bytes[3] << 8) | (bytes[4] << 16) | ((unsigned)bytes[5] << 24);
    target->alt.i = (short)(bytes[6] | (bytes[7] << 8));
}

} // extern "C"

namespace {

// Reconstruction helpers for the two distance functions.
int PositionDelta(__int64 difference, unsigned char options, unsigned char& scale)
{
    int whole = (int)(difference >> 16);
    if ((options & comparePrecise) && whole == (short)whole) {
        --scale;
        return (int)difference;
    }
    return whole;
}

unsigned Distance(int east, int up, int north)
{
    unsigned __int64 square = (__int64)east * east;
    square += (__int64)up * up;
    square += (__int64)north * north;
    __int64 total = (__int64)square;
    return SquareRoot64(&total);
}

} // namespace

extern "C" {

// Original: UTIL.DLL 0x20aa6041
void ComparePositions(const LATLONALT* from, const LATLONALT* to, unsigned char options,
                      unsigned* distance, unsigned short* bearing, unsigned char* scale)
{
    // Each axis chooses its own precision. The count includes a skipped altitude.
    unsigned char unscaled = 3;
    int north = PositionDelta(FixedValue(to->lat) - FixedValue(from->lat), options, unscaled);
    int up = 0;
    if (!(options & compareLevel))
        up = PositionDelta(FixedValue(to->alt) - FixedValue(from->alt), options, unscaled);

    ANGL48 longitude;
    SIF48 meters;
    StoreFixed(longitude, FixedValue(to->lon) - FixedValue(from->lon));
    LongitudeToMeters(&longitude, &from->lat, &meters);
    int east = PositionDelta(FixedValue(meters), options, unscaled);

    unsigned length = options & compareDistance ? Distance(east, up, north) : 0;
    int angle = 0;
    if (options & compareBearing) {
        // The reversed test doubles only large positive differences.
        // Both components then wrap negative and the loop stops.
        if (east >= 0x40010000 && north >= 0x40010000)
            angle = VectorAngle(2u * east, 2u * north);
        else
            angle = VectorAngle(east, north);
    }
    *distance = length;
    *bearing = (unsigned short)angle;
    *scale = unscaled;
}

// Original: UTIL.DLL 0x20aa61c9
void ComparePoints(const int* from, const int* to, unsigned char options,
                   unsigned* distance, unsigned short* bearing)
{
    int east = (unsigned)to[0] - from[0];
    int up = options & compareLevel ? 0 : (unsigned)to[1] - from[1];
    int north = (unsigned)to[2] - from[2];
    int angle = 0;
    if (options & compareBearing) {
        // Small horizontal differences are doubled once for the bearing alone.
        if (east >= -0x3fff0000 && east < 0x40000000 &&
            north >= -0x3fff0000 && north < 0x40000000)
            angle = VectorAngle(east * 2, north * 2);
        else
            angle = VectorAngle(east, north);
    }
    unsigned length = options & compareDistance ? Distance(east, up, north) : 0;
    *distance = (length + 128) >> 8;
    *bearing = (unsigned short)angle;
}

// Original: UTIL.DLL 0x20aa6295
int Random(void)
{
    randomSeed = (unsigned)(((__int64)randomSeed * 2416 + 374441) % 1771875);
    return randomSeed;
}

// Original: UTIL.DLL 0x20aa62bc
int Random32(void)
{
    unsigned high = Random();
    return (high << 16) | (unsigned short)Random();
}

// Original: UTIL.DLL 0x20aa62d4
void AddPositions(LATLONALT* sum, const LATLONALT* a, const LATLONALT* b)
{
    StoreFixed(sum->lat, FixedValue(a->lat) + FixedValue(b->lat));
    StoreFixed(sum->lon, FixedValue(a->lon) + FixedValue(b->lon));
    StoreFixed(sum->alt, FixedValue(a->alt) + FixedValue(b->alt));
}

// Original: UTIL.DLL 0x20aa6329
void SubtractPositions(LATLONALT* difference, const LATLONALT* a, const LATLONALT* b)
{
    StoreFixed(difference->lat, FixedValue(a->lat) - FixedValue(b->lat));
    StoreFixed(difference->lon, FixedValue(a->lon) - FixedValue(b->lon));
    StoreFixed(difference->alt, FixedValue(a->alt) - FixedValue(b->alt));
}

// Original: UTIL.DLL 0x20aa637e
void CopyPosition(LATLONALT* target, const LATLONALT* source)
{
    *target = *source;
}

// Original: UTIL.DLL 0x20aa6398
int EqualPositions(const LATLONALT* a, const LATLONALT* b)
{
    return FixedValue(a->lat) == FixedValue(b->lat) &&
           FixedValue(a->lon) == FixedValue(b->lon) &&
           FixedValue(a->alt) == FixedValue(b->alt);
}

// Original: UTIL.DLL 0x20aa63f5
void ShiftRight48(SIF48* target, const SIF48* source, int bits)
{
    StoreFixed(*target, FixedValue(*source) >> (bits & 31));
}

// Original: UTIL.DLL 0x20aa6424
int RoundToInteger(double value)
{
    __int64 result = Rounded(value);
    if (result < -2147483647 - 1 || result > 2147483647)
        return -2147483647 - 1;
    return (int)result;
}

// Original: UTIL.DLL 0x20aa643d
unsigned RoundToUnsigned(double value)
{
    return (unsigned)Rounded(value);
}

} // extern "C"
