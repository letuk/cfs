// Readable version of parsing/value_parser.asm. All decimal scanners
// produce a signed 48.16 value, with arithmetic modulo 2^64.

extern "C" {
#include "module/linkage.h"
#include "coordinates/coordinate_text.h"
}
#include "reference/formats.h"

namespace {

enum Status {
    Success = 0, Unsupported = 1, NoDestination = 2,
    InvalidCharacter = 4, BelowMinimum = 5, AboveMaximum = 6,
    Misplaced = 8, NoDigits = 9, DecimalPoint = 10,
    TooLarge = 11, TooSmall = 12, DigitsDropped = 13,
    MinusOrSymbol = 14, InvalidTransponder = 15, InvalidDirection = 16
};

enum Syntax {
    UnsignedInteger, SignedInteger, UnsignedDecimal, SignedDecimal
};

// Reconstruction helper. The limits are a pair of destination values.
template<class T>
int Store(T number, void* value, const void* limits, int status)
{
    const T* range = (const T*)limits;
    if (range) {
        if (number < range[0])
            return BelowMinimum;
        if (number > range[1])
            return AboveMaximum;
    }
    *(T*)value = number;
    return status;
}

// Original: NUMERIC.DLL 0x20a23b15
int CheckNumberSyntax(const char* text)
{
    bool sign = false;
    bool point = false;
    bool digit = false;
    bool trailingSpace = false;

    for (; *text; ++text) {
        unsigned char ch = *text;
        if (ch > '9')
            return InvalidCharacter;
        if (ch >= '0') {
            if (trailingSpace)
                return InvalidCharacter;
            digit = true;
        } else if (ch == '-') {
            // Retail tests an unset flag here. A second minus or a minus
            // after a plus is accepted before the first digit.
            if (digit)
                return Misplaced;
            sign = true;
        } else if (ch == '+') {
            if (sign || digit)
                return Misplaced;
            sign = true;
        } else if (ch == g_decimalPoint) {
            if (point)
                return Misplaced;
            point = true;
        } else if (ch == ' ' || ch == '\t') {
            if (digit)
                trailingSpace = true;
        } else {
            return InvalidCharacter;
        }
    }
    return digit ? Success : NoDigits;
}

// Original: NUMERIC.DLL 0x20a23bec
int RejectDecimalPoint(const char* text)
{
    for (; *text; ++text)
        if (*text == g_decimalPoint)
            return DecimalPoint;
    return Success;
}

// Original: NUMERIC.DLL 0x20a23c13
int RejectMinus(const char* text)
{
    for (; *text; ++text)
        if (*text == '-')
            return MinusOrSymbol;
    return Success;
}

// Original: NUMERIC.DLL 0x20a23c36
int CheckOctalDigits(const char* text)
{
    for (; *text; ++text)
        if (*text < '0' || *text > '7')
            return InvalidCharacter;
    return Success;
}

// Original: NUMERIC.DLL 0x20a234c3
int ParseDecimal(const char*& cursor, UInt64& number)
{
    UInt64 whole = 0;
    bool negative = false;
    int status = Success;

    // The converter uses a literal period. The comma branch is unreachable.
    while (*cursor && *cursor != '.') {
        char ch = *cursor++;
        if (ch == '-')
            negative = true;
        else if (ch >= '0' && ch <= '9')
            whole = whole * 10 + (ch - '0');
    }

    UInt32 fraction = 0;
    if (*cursor == '.') {
        ++cursor;
        // Every remaining byte contributes its low nibble, including
        // whitespace and signs admitted by the syntax check.
        unsigned place = 1000;
        while (*cursor) {
            unsigned digit = *cursor++ & 15;
            if (!place && digit)
                status = DigitsDropped;
            fraction += digit * place;
            place /= 10;
        }
    } else {
        ++cursor; // The whole-number loop consumes the terminator.
    }
    number = (whole << 16) | (UInt16)((fraction << 16) / 10000);
    if (negative)
        number = 0 - number;
    return status;
}

// Original: NUMERIC.DLL 0x20a23a45 (ParseUnsignedInteger)
// Original: NUMERIC.DLL 0x20a23a84 (ParseSignedInteger)
// Original: NUMERIC.DLL 0x20a23ab8 (ParseUnsignedDecimal)
// Original: NUMERIC.DLL 0x20a23aec (ParseSignedDecimal)
int ReadNumber(const char* text, Syntax syntax, UInt64& number)
{
    int status = CheckNumberSyntax(text);
    if (status)
        return status;
    if (syntax == UnsignedInteger || syntax == SignedInteger) {
        status = RejectDecimalPoint(text);
        if (status)
            return status;
    }
    if (syntax == UnsignedInteger || syntax == UnsignedDecimal) {
        status = RejectMinus(text);
        if (status)
            return status;
    }
    return ParseDecimal(text, number);
}

// Original: NUMERIC.DLL 0x20a23469
UInt64 FeetToMeters(long feet)
{
    // Round the unsigned magnitude to 16 fractional bits before negation.
    UInt32 magnitude = feet < 0 ? 0u - (UInt32)feet : (UInt32)feet;
    UInt64 meters = ((UInt64)magnitude * 0x4e07625f + 0x8000) >> 16;
    return feet < 0 ? 0 - meters : meters;
}

// Original: NUMERIC.DLL 0x20a23a1e
bool IsDigit(char ch)
{
    return ch >= '0' && ch <= '9';
}

// Original: NUMERIC.DLL 0x20a23991
bool SkipBlanks(const char*& cursor)
{
    const char* start = cursor;
    while (*cursor == ' ' || *cursor == '\t' || (UInt8)*cursor == 0xbb)
        ++cursor;
    return start != cursor;
}

enum Symbol {
    Plus = 0, Minus = 1, Positive = 2, Negative = 3,
    DefaultEast = 4, DefaultWest = 5, Degrees = 6, Minutes = 7, Seconds = 8
};

struct Marker {
    UInt8 character;
    Symbol code;
};

const Marker signs[] = { {'+', Plus}, {'-', Minus} };
const Marker components[] = {
    {0xb9, Degrees}, {'\'', Minutes}, {'"', Seconds}, {'*', Degrees}
};
const Marker latitude[] = {
    {'N', Positive}, {'n', Positive}, {'S', Negative}, {'s', Negative}
};
const Marker longitude[] = {
    {'E', Positive}, {'e', Positive}, {'W', Negative}, {'w', Negative}
};

// Original: NUMERIC.DLL 0x20a239cd
int FindSymbol(const char*& cursor, const Marker* table, unsigned count, Symbol fallback)
{
    // The lookup retains the original character across SkipBlanks.
    UInt8 ch = *cursor;
    if (!ch)
        return fallback;
    SkipBlanks(cursor);
    if (IsDigit(ch))
        return fallback;
    for (unsigned i = 0; i < count; ++i) {
        if (table[i].character == ch) {
            ++cursor;
            return table[i].code;
        }
    }
    return MinusOrSymbol;
}

struct AngleNumber {
    UInt32 whole;
    UInt32 fraction;
};

// Original: NUMERIC.DLL 0x20a2386f
int ParseAngleNumber(const char*& cursor, AngleNumber& number)
{
    number.whole = 0;
    number.fraction = 0;
    SkipBlanks(cursor);
    int sign = FindSymbol(cursor, signs, 2, Plus);
    if (sign == MinusOrSymbol)
        return Success;
    if (sign == Minus)
        return MinusOrSymbol;

    while (IsDigit(*cursor))
        number.whole = number.whole * 10 + (*cursor++ - '0');
    if (!*cursor || *cursor != g_decimalPoint)
        return Success;
    ++cursor;
    unsigned place = 1000;
    while (IsDigit(*cursor)) {
        number.fraction += (*cursor++ - '0') * place;
        place /= 10;
    }
    number.fraction = (number.fraction << 16) / 10000;
    return Success;
}

struct AngleParts {
    UInt32 degrees;
    UInt32 minutes;
    UInt32 minuteFraction;
    UInt32 seconds;
    UInt32 secondFraction;
};

// Original: NUMERIC.DLL 0x20a236be
int ParseAnglePart(const char*& cursor, AngleParts& parts, Symbol expected)
{
    SkipBlanks(cursor);
    if (!*cursor)
        return Success;
    AngleNumber number;
    int status = ParseAngleNumber(cursor, number);
    if (status)
        return status;

    SkipBlanks(cursor);
    // An explicit marker can override the next expected unit, even if
    // this overwrites a component that was already read.
    switch (FindSymbol(cursor, components, 4, expected)) {
    case Degrees:
        parts.degrees = number.whole;
        break;
    case Minutes:
        parts.minutes = number.whole;
        parts.minuteFraction = number.fraction;
        break;
    case Seconds:
        parts.seconds = number.whole;
        parts.secondFraction = (number.fraction * 10000 + 0x8000) >> 16;
        break;
    default:
        return InvalidCharacter;
    }
    return Success;
}

struct AngleScales {
    UInt64 degrees;
    UInt64 minutes;
    UInt64 seconds;
    UInt64 tenThousandths;
};

// The factors include the intermediate shifts in AngleToFixed.
const AngleScales longitudeScales = {
    0x0b60b60b60b60b6ui64, 0x308b91419ca252aui64,
    0x33c812681e8b02dui64, 0x54d6bf8a3b0d8ui64
};
const AngleScales latitudeScales = {
    0x1b21a8e38e38eui64, 0x73c2d097b425eui64,
    0x7b7a781948b0fui64, 0xca4e97b6bcbui64
};

// Original: NUMERIC.DLL 0x20a23805
UInt64 AddScaledUnit(UInt64 total, UInt32 quantity, unsigned bits, UInt64 scale)
{
    return total + (quantity & ((1u << bits) - 1)) * scale;
}

// Original: NUMERIC.DLL 0x20a2383b
UInt64 RoundShiftRight(UInt64 total, unsigned bits)
{
    if (!bits)
        return total;
    return ((total >> (bits - 1)) + 1) >> 1;
}

// Original: NUMERIC.DLL 0x20a2376b
int AngleToFixed(const AngleParts& parts, const AngleScales& scales,
                 unsigned degreeLimit, UInt64& result)
{
    if (parts.secondFraction > 9999 || parts.seconds >= 60 ||
        parts.minutes >= 60 || parts.degrees >= degreeLimit)
        return TooLarge;

    result = AddScaledUnit(0, parts.secondFraction, 14, scales.tenThousandths);
    result = RoundShiftRight(result, 6);
    result = AddScaledUnit(result, parts.seconds, 6, scales.seconds);
    result = RoundShiftRight(result, 6);
    result = AddScaledUnit(result, parts.minutes, 6, scales.minutes);
    result = RoundShiftRight(result, 8);
    result = AddScaledUnit(result, parts.degrees, 9, scales.degrees);
    return Success;
}

// Original: NUMERIC.DLL 0x20a235c3
int ParseAngle(const char* cursor, bool northSouth, UInt64& result)
{
    GLOBAL* state = ImportTable.global.state;
    Symbol fallback;
    if (northSouth)
        fallback = state->hemisphere_NS == 2 ? Positive : Negative;
    else
        fallback = state->hemisphere_EW == 1 ? DefaultWest : DefaultEast;

    SkipBlanks(cursor);
    int direction = FindSymbol(cursor, northSouth ? latitude : longitude, 4, fallback);
    if (direction == MinusOrSymbol)
        return InvalidDirection;

    AngleParts parts = { 0 };
    int status = ParseAnglePart(cursor, parts, Degrees);
    if (status)
        return status;
    status = ParseAnglePart(cursor, parts, Minutes);
    if (status)
        return status;
    if (parts.minuteFraction) {
        // Fractional minutes supply the seconds. Ignore trailing text.
        UInt32 seconds = parts.minuteFraction * 60;
        parts.seconds = seconds >> 16;
        parts.secondFraction = ((seconds & 0xffff) * 10000 + 0x8000) >> 16;
    } else {
        status = ParseAnglePart(cursor, parts, Seconds);
        if (status)
            return status;
    }
    status = AngleToFixed(parts, northSouth ? latitudeScales : longitudeScales,
                          northSouth ? 90 : 180, result);
    if (!status && direction != Positive && direction != DefaultEast)
        result = 0 - result;
    return status;
}


// Original: NUMERIC.DLL 0x20a21a50 (ParseLongitude)
// Original: NUMERIC.DLL 0x20a21b09 (ParseLatitude)
// Original: NUMERIC.DLL 0x20a233d1 (ParseLongitudeSeconds)
// Original: NUMERIC.DLL 0x20a233ea (ParseLatitudeSeconds)
// Original: NUMERIC.DLL 0x20a21bbc (ParsePositionFeet)
// Original: NUMERIC.DLL 0x20a21c5e (ParsePositionMeters)
// Original: NUMERIC.DLL 0x20a23032 (ParsePositionWholeFeet)
// Original: NUMERIC.DLL 0x20a230d4 (ParsePositionWholeMeters)
int ParseCoordinate(const char* text, Format format, void* value, const void* limits)
{
    bool northSouth = format == Latitude || format == LatitudeSeconds;
    bool angle = northSouth || format == Longitude || format == LongitudeSeconds;
    UInt64 number;
    int status;
    if (angle) {
        status = ParseAngle(text, northSouth, number);
        if (status)
            return status;
        // Round the discarded low word. Carry out of the fraction is lost.
        number = (number & ~((UInt64)0xffffffff)) |
                 ((UInt32)number + 0x8000u);
        number >>= 16;
    } else {
        // The whole-meter format still uses the decimal scanner.
        status = ReadNumber(text, format == PositionWholeFeet ? SignedInteger : SignedDecimal, number);
        if (status && status != DigitsDropped)
            return status;
        if (format == PositionFeet || format == PositionWholeFeet) {
            long high = (long)(number >> 32);
            if (high < -65535 || high > 65535)
                return TooLarge;
            number = FeetToMeters((long)(number >> 16));
        }
    }

    // SIF48 and ANGL48 have the same layout. The padding word is untouched.
    long whole = (long)(number >> 16);
    UInt16 fraction = (UInt16)number;
    const SIF48* range = (const SIF48*)limits;
    if (range) {
        if (whole < range[0].i)
            return BelowMinimum;
        if (whole == range[0].i) {
            if (angle ? (short)fraction < (short)range[0].f : fraction < range[0].f)
                return BelowMinimum;
        }
        // Latitude tests the whole part unsigned for above, then signed for below.
        // With a positive result and negative maximum it falls through to the fraction.
        if (northSouth ? (UInt32)whole > (UInt32)range[1].i : whole > range[1].i)
            return AboveMaximum;
        if (whole >= range[1].i) {
            // Angles compare the upper fraction unsigned and include it. The upper
            // position limit is exclusive, even for an exact match.
            if (angle ? fraction > range[1].f : fraction >= range[1].f)
                return AboveMaximum;
        }
    }
    SIF48* result = (SIF48*)value;
    result->i = whole;
    result->f = fraction;
    return status;
}

// Original: NUMERIC.DLL 0x20a2128b (ParseUnsigned16)
// Original: NUMERIC.DLL 0x20a2157e (ParseByte)
// Original: NUMERIC.DLL 0x20a216a0 (ParseLevel)
// Original: NUMERIC.DLL 0x20a21706 (ParsePercent)
// Original: NUMERIC.DLL 0x20a21d8e (ParseSixDigits)
// Original: NUMERIC.DLL 0x20a21dff (ParseSevenDigits)
// Original: NUMERIC.DLL 0x20a21fdf (ParseOneDigit)
// Original: NUMERIC.DLL 0x20a22048 (ParseTwoDigits)
// Original: NUMERIC.DLL 0x20a220b1 (ParseThreeDigits)
// Original: NUMERIC.DLL 0x20a2211d (ParseFourDigits)
int ParseInteger(const char* text, Format format, void* value, const void* limits)
{
    UInt64 number;
    int status = ReadNumber(text, UnsignedInteger, number);
    if (status)
        return status;
    if (number >> 48)
        return TooLarge;
    UInt32 whole = (UInt32)(number >> 16);
    switch (format) {
    case Byte:
    case Level:
    case Percent:
        if (whole > (format == Byte ? 255u : format == Level ? 10u : 100u))
            return TooLarge;
        return Store((UInt8)whole, value, limits, Success);
    case SixDigits:
    case SevenDigits:
        if (whole > (format == SixDigits ? 999999u : 9999999u))
            return TooLarge;
        return Store(whole, value, limits, Success);
    default:
        const unsigned bounds[] = { 9, 99, 999, 9999 };
        unsigned bound = format == Unsigned16 ? 65535 : bounds[format - OneDigit];
        if (whole > bound)
            return TooLarge;
        return Store((UInt16)whole, value, limits, Success);
    }
}

// Original: NUMERIC.DLL 0x20a21815
int ParseSigned16(const char* text, void* value, const void* limits)
{
    UInt64 number;
    int status = ReadNumber(text, SignedInteger, number);
    if (status)
        return status;
    if ((__int64)number != (long)number)
        return TooLarge;
    return Store((short)(number >> 16), value, limits, Success);
}

// Original: NUMERIC.DLL 0x20a21cf5
int ParseTransponder(const char* text, void* value, const void* limits)
{
    int status = CheckOctalDigits(text);
    if (status)
        return status;
    UInt64 number;
    status = ReadNumber(text, UnsignedInteger, number);
    if (status)
        return status;
    UInt64 code = number >> 16;
    if (code > 7777)
        return InvalidTransponder;

    UInt16 packed = 0;
    for (unsigned shift = 0; shift < 16; shift += 4) {
        packed |= (UInt16)((code % 10) << shift);
        code /= 10;
    }
    return Store(packed, value, limits, Success);
}

// Original: NUMERIC.DLL 0x20a212ef (ParseFixed32)
// Original: NUMERIC.DLL 0x20a21352 (ParseBiasedFixed32)
// Original: NUMERIC.DLL 0x20a21e70 (ParseSmallFixed32)
// Original: NUMERIC.DLL 0x20a22d29 (ParseDistanceMeters)
int ParseFixed32(const char* text, Format format, void* value, const void* limits)
{
    UInt64 number;
    int status = ReadNumber(text, UnsignedDecimal, number);
    if (status && status != DigitsDropped)
        return status;
    if (number >> 32 || (format == SmallFixed32 && number >> 16 > 99))
        return TooLarge;
    if (format == BiasedFixed32)
        return Store((long)(number - 0x40000000), value, limits, status);
    return Store((UInt32)number, value, limits, status);
}

// Original: NUMERIC.DLL 0x20a21503
int ParseHeightFeet(const char* text, void* value, const void* limits)
{
    UInt64 number;
    int status = ReadNumber(text, UnsignedDecimal, number);
    if (status)
        return status;
    if ((number >> 16) > 100000)
        return TooLarge;
    return Store((UInt16)(FeetToMeters((long)(number >> 16)) >> 16), value, limits, Success);
}

// Original: NUMERIC.DLL 0x20a21611
int ParseLengthFeet(const char* text, void* value, const void* limits)
{
    UInt64 number;
    int status = ReadNumber(text, SignedInteger, number);
    if (status)
        return status;
    unsigned high = (unsigned)(number >> 48);
    long feet = (long)(number >> 16);
    if ((high != 0 && high != 0xffff) || feet < -55061424 || feet > 55061424)
        return TooLarge;
    return Store((long)(FeetToMeters(feet) >> 8), value, limits, Success);
}

// Original: NUMERIC.DLL 0x20a213bb (ParseAltitudeFeet)
// Original: NUMERIC.DLL 0x20a21ee4 (ParseLengthMeters)
// Original: NUMERIC.DLL 0x20a21f5c (ParseAltitudeMeters)
int ParseLength(const char* text, Format format, void* value, const void* limits)
{
    UInt64 number;
    int status = ReadNumber(text, SignedDecimal, number);
    if (status && status != DigitsDropped)
        return status;
    long high = (long)(number >> 32);
    if (high < -65535 || high > 65535)
        return TooLarge;

    // The feet path takes the low 32 bits of 16.16 meters. The metric
    // path produces 24.8 meters. Both subtract the same ground altitude.
    UInt32 meters = format == AltitudeFeet ? (UInt32)FeetToMeters((long)(number >> 16))
                                          : (UInt32)(number >> 8);
    if (format != LengthMeters)
        meters -= ImportTable.global.state->ground_alt;
    return Store((long)meters, value, limits, status);
}

// Original: NUMERIC.DLL 0x20a22c9d
int ParseDistanceFeet(const char* text, void* value, const void* limits)
{
    UInt64 number;
    int status = ReadNumber(text, UnsignedDecimal, number);
    if (status && status != DigitsDropped)
        return status;
    if (number > 0x3000047b1ui64)
        return TooLarge;
    UInt64 meters = FeetToMeters((long)(number >> 16));
    if (meters >> 32)
        return TooLarge;
    return Store((UInt32)meters, value, limits, status);
}

// Original: NUMERIC.DLL 0x20a2144b (ParseMagneticHeading)
// Original: NUMERIC.DLL 0x20a21781 (ParseTrueHeading)
// Original: NUMERIC.DLL 0x20a22189 (ParseHeadingDegrees)
// Original: NUMERIC.DLL 0x20a22a8e (ParseMagneticHeading2)
// Original: NUMERIC.DLL 0x20a22e62 (ParseTrueCourse)
// Original: NUMERIC.DLL 0x20a22ef4 (ParseMagneticCourse)
// Original: NUMERIC.DLL 0x20a22f93 (ParseMagneticCourse2)
int ParseHeading(const char* text, Format format, void* value, const void* limits)
{
    UInt64 number;
    bool course = format == TrueCourse || format == MagneticCourse || format == MagneticCourse2;
    int status = ReadNumber(text, course ? UnsignedInteger : UnsignedDecimal, number);
    if (status && status != DigitsDropped)
        return status;
    if (number >> 32)
        return TooLarge;
    if (!number)
        return BelowMinimum;
    if (number > 360 * 65536)
        return AboveMaximum;
    UInt16 angle = (UInt16)(number / 360);
    if (format == MagneticHeading || format == MagneticHeading2 ||
        format == MagneticCourse || format == MagneticCourse2)
        angle += ImportTable.global.state->magvar;
    return Store(angle, value, limits, status);
}

// Original: NUMERIC.DLL 0x20a218a9 (ParseComFrequency)
// Original: NUMERIC.DLL 0x20a2295f (ParseNavFrequency)
int ParseFrequency(const char* text, Format format, void* value, const void* limits)
{
    UInt64 number;
    int status = ReadNumber(text, UnsignedDecimal, number);
    if (status && status != DigitsDropped)
        return status;
    bool com = format == ComFrequency;
    if (number > (com ? 0x88f999 : 0x75f333))
        return TooLarge;
    if (com) {
        if (number < 0x120000 || (number > 0x24f999 && number < 0x640000))
            return TooSmall;
    } else if (number < 0x6c0000) {
        return TooSmall;
    }

    unsigned mhz = (unsigned)(number >> 16) % 100;
    unsigned packed = ((mhz / 10) << 12) | ((mhz % 10) << 8);
    // The bias is ten units of the product. Only the high byte of the
    // residual word decides which channel digit to use.
    unsigned tenths = (UInt16)number * 10 + 10;
    unsigned channel = (tenths >> 8) & 255;
    packed |= (tenths >> 16) << 4;
    if (channel) {
        if (!com || channel == 0x80)
            packed += 5;
        else if (channel == 0x40)
            packed += 2;
        else
            packed += 7;
    }
    return Store((UInt16)packed, value, limits, status);
}

// Original: NUMERIC.DLL 0x20a219c3
int ParseZoom(const char* text, void* value, const void* limits)
{
    UInt64 number;
    int status = ReadNumber(text, UnsignedDecimal, number);
    if (status && status != DigitsDropped)
        return status;
    if (number >= 512 * 65536)
        return TooLarge;
    if (number < 0x4000)
        return TooSmall;
    return Store((UInt16)(number >> 10), value, limits, status);
}


// Original: NUMERIC.DLL 0x20a2221d (ParsePressureMillibars)
// Original: NUMERIC.DLL 0x20a22298 (ParsePressureInches)
int ParsePressure(const char* text, Format format, void* value, const void* limits)
{
    UInt64 number;
    int status = ReadNumber(text, UnsignedDecimal, number);
    if (status)
        return status;

    // Retail checks the high dword separately, then discards it.
    UInt32 pressure = (UInt32)number;
    if (format == PressureMillibars) {
        pressure >>= 12;
        if ((number >> 32) > 36 || pressure > 1185 * 16)
            return TooLarge;
        if (pressure < 847 * 16)
            return TooSmall;
    } else {
        if ((number >> 32) > 37 || pressure > 35 * 65536)
            return TooLarge;
        if (pressure < 25 * 65536)
            return TooSmall;
        pressure = (UInt32)(((UInt64)pressure * 2219287) >> 28);
    }
    return Store((UInt16)pressure, value, limits, Success);
}

// Original: NUMERIC.DLL 0x20a2231e (ParseTemperatureCelsius)
// Original: NUMERIC.DLL 0x20a2239d (ParseTemperatureFahrenheit)
int ParseTemperature(const char* text, Format format, void* value, const void* limits)
{
    UInt64 number;
    int status = ReadNumber(text, SignedDecimal, number);
    if (status)
        return status;
    long degrees = (long)number;
    if ((__int64)number != degrees)
        return TooLarge;

    bool fahrenheit = format == TemperatureFahrenheit;
    if (degrees < (fahrenheit ? -139 : -95) * 65536)
        return TooSmall;
    if (degrees > (fahrenheit ? 167 : 75) * 65536)
        return TooLarge;
    if (fahrenheit) {
        __int64 celsius = (__int64)(degrees - 32 * 65536) * 36409;
        return Store((short)(celsius >> 24), value, limits, Success);
    }
    return Store((short)(degrees >> 8), value, limits, Success);
}

// Original: NUMERIC.DLL 0x20a22428 (ParseFixed1x1)
// Original: NUMERIC.DLL 0x20a224ad (ParseFixed2x1)
// Original: NUMERIC.DLL 0x20a22533 (ParseFixed3x1)
// Original: NUMERIC.DLL 0x20a225b9 (ParseFixed4x1)
// Original: NUMERIC.DLL 0x20a2263e (ParseFixed1x2)
// Original: NUMERIC.DLL 0x20a226c4 (ParseFixed2x2)
// Original: NUMERIC.DLL 0x20a2274a (ParseFixed3x2)
// Original: NUMERIC.DLL 0x20a227cf (ParseFixed1x3)
// Original: NUMERIC.DLL 0x20a22855 (ParseFixed2x3)
// Original: NUMERIC.DLL 0x20a228da (ParseFixed1x4)
int ParseScaledDecimal(const char* text, Format format, void* value, const void* limits)
{
    struct Scale {
        unsigned multiplier;
        unsigned maximum;
    };
    static const Scale scales[] = {
        {10, 99}, {10, 999}, {10, 9999}, {10, 65535},
        {100, 999}, {100, 9999}, {100, 65535},
        {1000, 9999}, {1000, 65535}, {10000, 65535}
    };
    UInt64 number;
    int status = ReadNumber(text, UnsignedDecimal, number);
    if (status && status != DigitsDropped)
        return status;
    if (number >> 32)
        return TooLarge;

    const Scale& scale = scales[format - Fixed1x1];
    // Retail rounds in a word. Higher product bits are discarded before
    // the range check, but a carry out of the word during rounding fails.
    UInt32 product = (UInt32)number * scale.multiplier;
    unsigned rounded = (product >> 16) + ((product & 0x8000) != 0);
    if (rounded > scale.maximum)
        return TooLarge;
    return Store((UInt16)rounded, value, limits, status);
}

// Original: NUMERIC.DLL 0x20a23389
int ParseFixed3x2Word(const char* text, void* value)
{
    UInt64 number;
    int status = ReadNumber(text, UnsignedDecimal, number);
    if (status)
        return status;
    // The limit is a raw 16.16 count, and caller limits are ignored.
    if (number >= 1000000)
        return TooLarge;
    *(UInt16*)value = (UInt16)(number >> 8);
    return Success;
}

// Original: NUMERIC.DLL 0x20a23403
int ParsePercentFraction(const char* text, UInt32& fraction)
{
    UInt64 number;
    int status = ReadNumber(text, UnsignedDecimal, number);
    if (status)
        return status;
    if (number > 100 * 65536)
        return TooLarge;

    // Subtract one quotient unit to keep 100% in range. The signed
    // low-word comparison skips the subtraction for 0.5 to just under 1%.
    UInt64 numerator = number << 16;
    if ((numerator >> 32) || (long)numerator >= 100)
        numerator -= 100;
    fraction = (UInt32)(numerator / 100);
    return Success;
}

// Original: NUMERIC.DLL 0x20a23190 (ParsePercent7)
// Original: NUMERIC.DLL 0x20a231c2 (ParsePercent8)
// Original: NUMERIC.DLL 0x20a231f4 (ParsePercent14)
// Original: NUMERIC.DLL 0x20a23227 (ParsePercent15)
// Original: NUMERIC.DLL 0x20a2325a (ParsePercent16)
// Original: NUMERIC.DLL 0x20a2328d (ParsePercent23)
// Original: NUMERIC.DLL 0x20a232bf (ParsePercent24)
// Original: NUMERIC.DLL 0x20a232f1 (ParsePercent31)
// Original: NUMERIC.DLL 0x20a23322 (ParsePercent32)
// Original: NUMERIC.DLL 0x20a23351 (ParsePercentSigned14)
int ParseBinaryPercent(const char* text, Format format, void* value)
{
    static const unsigned bits[] = { 7, 8, 14, 15, 16, 23, 24, 31, 32, 15 };
    UInt32 fraction;
    int status = ParsePercentFraction(text, fraction);
    if (status)
        return status;
    unsigned width = bits[format - Percent7];
    UInt32 scaled = fraction >> (32 - width);
    if (format == PercentSigned14)
        *(short*)value = (short)(scaled - 0x4000);
    else if (width <= 8)
        *(UInt8*)value = (UInt8)scaled;
    else if (width <= 16)
        *(UInt16*)value = (UInt16)scaled;
    else
        *(UInt32*)value = scaled;
    return Success;
}

// Original: NUMERIC.DLL 0x20a22b41 (ParseHeight)
// Original: NUMERIC.DLL 0x20a22b7b (ParseAltitude)
// Original: NUMERIC.DLL 0x20a22bb5 (ParseLength)
// Original: NUMERIC.DLL 0x20a22bef (ParsePressure)
// Original: NUMERIC.DLL 0x20a22c29 (ParseTemperature)
// Original: NUMERIC.DLL 0x20a22c63 (ParsePosition)
// Original: NUMERIC.DLL 0x20a22d42 (ParseDistance)
// Original: NUMERIC.DLL 0x20a23156 (ParsePositionWhole)
Format SelectUnits(Format format)
{
    unsigned units = ImportTable.global.state->units_of_measure;
    switch (format) {
    case Height:
        return units == 2 ? Unsigned16 : HeightFeet;
    case Altitude:
        return units == 2 ? AltitudeMeters : AltitudeFeet;
    case Length:
        return units == 2 ? LengthMeters : LengthFeet;
    case Pressure:
        return units == 0 ? PressureInches : PressureMillibars;
    case Temperature:
        return units == 0 ? TemperatureFahrenheit : TemperatureCelsius;
    case Position:
        return units == 2 ? PositionMeters : PositionFeet;
    case Distance:
        return units == 2 ? DistanceMeters : DistanceFeet;
    default:
        return units == 2 ? PositionWholeMeters : PositionWholeFeet;
    }
}

// Original: NUMERIC.DLL 0x20a21276 (ParseUnsupported)
// Original: NUMERIC.DLL 0x20a22a4f (ParseNauticalMiles)
// Original: NUMERIC.DLL 0x20a22a64 (ParseKilometers)
// Original: NUMERIC.DLL 0x20a22d7c (ParseSignedFixed1x1)
// Original: NUMERIC.DLL 0x20a22d93 (ParseSignedFixed2x1)
// Original: NUMERIC.DLL 0x20a22daa (ParseSignedFixed3x1)
// Original: NUMERIC.DLL 0x20a22dc1 (ParseSignedFixed4x1)
// Original: NUMERIC.DLL 0x20a22dd8 (ParseSignedFixed1x2)
// Original: NUMERIC.DLL 0x20a22def (ParseSignedFixed2x2)
// Original: NUMERIC.DLL 0x20a22e06 (ParseSignedFixed3x2)
// Original: NUMERIC.DLL 0x20a22e1d (ParseSignedFixed1x3)
// Original: NUMERIC.DLL 0x20a22e34 (ParseSignedFixed2x3)
// Original: NUMERIC.DLL 0x20a22e4b (ParseSignedFixed1x4)
int ParseUnsupported()
{
    return Unsupported;
}

// The nine unused entries have no dispatch slots. Eight return Unsupported.
// The last returns the limits pointer in EAX.
// UnusedParser1 0x20a214ee
// UnusedParser2 0x20a215e7
// UnusedParser3 0x20a215fc
// UnusedParser4 0x20a2176c
// UnusedParser5 0x20a2187f
// UnusedParser6 0x20a21894
// UnusedParser7 0x20a21ce0
// UnusedParser8 0x20a22a79
// UnusedParser9 0x20a22b31

// Original: NUMERIC.DLL 0x20a21233
int DispatchParser(const char* text, int format, void* value, const void* limits)
{
    if (!value)
        return NoDestination;
    unsigned index = format & ~0x10000;
    if (index >= FormatCount)
        return Unsupported;

    Format kind = (Format)index;
    switch (kind) {
    case Height:
    case Altitude:
    case Length:
    case Pressure:
    case Temperature:
    case Position:
    case Distance:
    case PositionWhole:
        kind = SelectUnits(kind);
        break;
    }

    switch (kind) {
    case Unsigned16:
    case Byte:
    case Level:
    case Percent:
    case SixDigits:
    case SevenDigits:
    case OneDigit:
    case TwoDigits:
    case ThreeDigits:
    case FourDigits:
        return ParseInteger(text, kind, value, limits);
    case Signed16:
        return ParseSigned16(text, value, limits);
    case Transponder:
        return ParseTransponder(text, value, limits);
    case Fixed32:
    case BiasedFixed32:
    case SmallFixed32:
    case DistanceMeters:
        return ParseFixed32(text, kind, value, limits);
    case HeightFeet:
        return ParseHeightFeet(text, value, limits);
    case LengthFeet:
        return ParseLengthFeet(text, value, limits);
    case AltitudeFeet:
    case AltitudeMeters:
    case LengthMeters:
        return ParseLength(text, kind, value, limits);
    case DistanceFeet:
        return ParseDistanceFeet(text, value, limits);
    case MagneticHeading:
    case TrueHeading:
    case HeadingDegrees:
    case MagneticHeading2:
    case TrueCourse:
    case MagneticCourse:
    case MagneticCourse2:
        return ParseHeading(text, kind, value, limits);
    case ComFrequency:
    case NavFrequency:
        return ParseFrequency(text, kind, value, limits);
    case Zoom:
        return ParseZoom(text, value, limits);
    case Longitude:
    case Latitude:
    case LongitudeSeconds:
    case LatitudeSeconds:
    case PositionFeet:
    case PositionMeters:
    case PositionWholeFeet:
    case PositionWholeMeters:
        return ParseCoordinate(text, kind, value, limits);
    case PressureMillibars:
    case PressureInches:
        return ParsePressure(text, kind, value, limits);
    case TemperatureCelsius:
    case TemperatureFahrenheit:
        return ParseTemperature(text, kind, value, limits);
    case Fixed1x1:
    case Fixed2x1:
    case Fixed3x1:
    case Fixed4x1:
    case Fixed1x2:
    case Fixed2x2:
    case Fixed3x2:
    case Fixed1x3:
    case Fixed2x3:
    case Fixed1x4:
        return ParseScaledDecimal(text, kind, value, limits);
    case Fixed3x2Word:
        return ParseFixed3x2Word(text, value);
    case Percent7:
    case Percent8:
    case Percent14:
    case Percent15:
    case Percent16:
    case Percent23:
    case Percent24:
    case Percent31:
    case Percent32:
    case PercentSigned14:
        return ParseBinaryPercent(text, kind, value);
    default:
        return ParseUnsupported();
    }
}

} // namespace

// Original: NUMERIC.DLL 0x20a211f8
extern "C" int ParseValue(const char* text, int format, void* value)
{
    return DispatchParser(text, format, value, 0);
}

// Original: NUMERIC.DLL 0x20a21215
extern "C" int ParseValueInRange(const char* text, int format, void* value, const void* limits)
{
    return DispatchParser(text, format, value, limits);
}



