// Readable version of formatting/value_formatter.asm. Every function writes at the
// cursor and advances it. Numbers have a fixed count of digits, a larger value
// produces a character above '9' in front.

#include <math.h>
#include <string.h>
extern "C" {
#include "module/linkage.h"
#include "coordinates/coordinate_text.h"
}
#include "reference/formats.h"

namespace {

const UInt32 feetPerMeter = 0x347e5; // 16.16
const UInt32 feetPerNauticalMile = 6080;
const UInt32 metersPerKilometer = 1000;
const int metricUnits = 2;
const int usUnits = 0;

char defaultText[256];

// Original: NUMERIC.DLL 0x20a2480c (WriteDigits9)
// Original: NUMERIC.DLL 0x20a24819 (WriteDigits8)
// Original: NUMERIC.DLL 0x20a24826 (WriteDigits7)
// Original: NUMERIC.DLL 0x20a24833 (WriteDigits6)
// Original: NUMERIC.DLL 0x20a24840 (WriteDigits5)
// Original: NUMERIC.DLL 0x20a2484d (WriteDigits4)
// Original: NUMERIC.DLL 0x20a2485a (WriteDigits3)
// Original: NUMERIC.DLL 0x20a24867 (WriteDigits2)
// Original: NUMERIC.DLL 0x20a24874 (WriteLastDigit)
// Original: NUMERIC.DLL 0x20a24876 (WriteDigit)
// Original: NUMERIC.DLL 0x20a2487e (WriteDigitOf9)
// Original: NUMERIC.DLL 0x20a2488c (WriteDigitOf8)
// Original: NUMERIC.DLL 0x20a2489a (WriteDigitOf7)
// Original: NUMERIC.DLL 0x20a248a8 (WriteDigitOf6)
// Original: NUMERIC.DLL 0x20a248b6 (WriteDigitOf5)
// Original: NUMERIC.DLL 0x20a248c4 (WriteDigitOf4)
// Original: NUMERIC.DLL 0x20a248d2 (WriteDigitOf3)
// Original: NUMERIC.DLL 0x20a248e0 (WriteDigitOf2)
void WriteDigits(char*& cursor, UInt32 number, int digits)
{
    UInt32 place = 1;
    while (--digits > 0)
        place *= 10;
    for (; place; place /= 10) {
        *cursor++ = (char)('0' + number / place);
        number %= place;
    }
}

// The fraction is truncated. Every four fraction bits give one decimal, except
// that 8 bits give two, 12 bits three and 16 bits four.
// Original: NUMERIC.DLL 0x20a246fa (WriteFixed4Digits4)
// Original: NUMERIC.DLL 0x20a24700 (WriteFixed4Digits3)
// Original: NUMERIC.DLL 0x20a24706 (WriteFixed4Digits2)
// Original: NUMERIC.DLL 0x20a2470c (WriteFixed4Digits1)
// Original: NUMERIC.DLL 0x20a2473d (WriteFixed8Digits6)
// Original: NUMERIC.DLL 0x20a24744 (WriteFixed8Digits3)
// Original: NUMERIC.DLL 0x20a2474a (WriteFixed8Digits2)
// Original: NUMERIC.DLL 0x20a24750 (WriteFixed8Digits1)
// Original: NUMERIC.DLL 0x20a2478d (WriteFixed12Digits2)
// Original: NUMERIC.DLL 0x20a24793 (WriteFixed12Digits1)
// Original: NUMERIC.DLL 0x20a247bc (WriteFixed16Digits5)
// Original: NUMERIC.DLL 0x20a247c2 (WriteFixed16Digits4)
// Original: NUMERIC.DLL 0x20a247c8 (WriteFixed16Digits3)
// Original: NUMERIC.DLL 0x20a247ce (WriteFixed16Digits2)
// Original: NUMERIC.DLL 0x20a247d4 (WriteFixed16Digits1)
void WriteFixed(char*& cursor, UInt64 number, int fractionBits, int wholeDigits)
{
    int decimals = fractionBits / 4;
    UInt32 scale = 1;
    for (int i = 0; i < decimals; ++i)
        scale *= 10;

    WriteDigits(cursor, (UInt32)(number >> fractionBits), wholeDigits);
    *cursor++ = '.';
    UInt32 fraction = (UInt32)number & ((1 << fractionBits) - 1);
    WriteDigits(cursor, fraction * scale >> fractionBits, decimals);
}

// Original: NUMERIC.DLL 0x20a24915
UInt32 WriteSign(char*& cursor, long number)
{
    *cursor++ = number < 0 ? '-' : '+';
    return number < 0 ? 0u - (UInt32)number : (UInt32)number;
}

// Original: NUMERIC.DLL 0x20a24923
UInt64 WriteSign64(char*& cursor, __int64 number)
{
    *cursor++ = number < 0 ? '-' : '+';
    return number < 0 ? (UInt64)-number : (UInt64)number;
}

// Original: NUMERIC.DLL 0x20a24906
UInt64 MetersToFeet(UInt32 meters)
{
    return (UInt64)meters * feetPerMeter >> 16;
}

// Reconstruction helper for FISTP, which rounds halves to even.
UInt64 RoundToInteger(double number)
{
    double whole = floor(number);
    double rest = number - whole;
    UInt64 result = (UInt64)(__int64)whole;
    if (rest > 0.5 || (rest == 0.5 && (result & 1)))
        ++result;
    return result;
}

// Original: NUMERIC.DLL 0x20a248ee
void WriteHeading(char*& cursor, UInt16 angle)
{
    // Degrees in 16.16
    UInt32 degrees = angle * 360u;
    if (degrees == 0)
        degrees = 360u << 16;
    WriteFixed(cursor, degrees >> 8, 8, 3);
}

// Original: NUMERIC.DLL 0x20a2444d (FormatTrueCourse)
// Original: NUMERIC.DLL 0x20a24475 (FormatMagneticCourse)
// Original: NUMERIC.DLL 0x20a244a4 (FormatMagneticCourse2)
void WriteCourse(char*& cursor, UInt16 angle)
{
    UInt32 degrees = (angle * 360u + 0x8000) >> 16;
    WriteDigits(cursor, degrees ? degrees : 360, 3);
}

// Original: NUMERIC.DLL 0x20a24222
void FormatNavFrequency(char*& cursor, UInt16 frequency)
{
    // Four packed decimal digits, the leading hundred MHz is implied.
    *cursor++ = '1';
    *cursor++ = (char)('0' + (frequency >> 12));
    *cursor++ = (char)('0' + (frequency >> 8 & 15));
    *cursor++ = '.';
    *cursor++ = (char)('0' + (frequency >> 4 & 15));
    *cursor++ = (char)('0' + (frequency & 15));
}

// Original: NUMERIC.DLL 0x20a23f33
void FormatComFrequency(char*& cursor, UInt16 frequency)
{
    // Channels are 25 kHz apart. The packed value drops the third decimal.
    FormatNavFrequency(cursor, frequency);
    int last = frequency & 15;
    *cursor++ = last == 0 || last == 5 ? '0' : '5';
}

// Original: NUMERIC.DLL 0x20a24088
void FormatTransponder(char*& cursor, UInt16 code)
{
    for (int shift = 12; shift >= 0; shift -= 4)
        *cursor++ = (char)('0' + (code >> shift & 15));
}

// Original: NUMERIC.DLL 0x20a2414d
void FormatPressureInches(char*& cursor, UInt16 pressure)
{
    // 1/16 millibar to 24.8 inches
    UInt32 inches = (((UInt32)(pressure >> 1) << 16) + 0x15ac3) / 0x43ba;
    WriteFixed(cursor, inches >> 2, 8, 2);
}

// Original: NUMERIC.DLL 0x20a24183
void FormatTemperatureFahrenheit(char*& cursor, short celsius)
{
    // 8.8 degrees times 18 / 2560. The rounding also adds the factor 18,
    // probably a leftover of a register reused in retail.
    long scaled = celsius * 18 + 1280;
    if (scaled < 0)
        scaled -= 2560;
    WriteDigits(cursor, WriteSign(cursor, (scaled + 18) / 2560 + 32), 3);
}

// Original: NUMERIC.DLL 0x20a2425b (FormatNauticalMiles)
// Original: NUMERIC.DLL 0x20a2427b (FormatKilometers)
void WriteRoundedQuotient(char*& cursor, UInt64 number, UInt32 divisor)
{
    UInt32 quotient = (UInt32)(number / divisor);
    if (number % divisor >= divisor / 2)
        ++quotient;
    WriteDigits(cursor, quotient, 5);
}

// Original: NUMERIC.DLL 0x20a246e2
void WriteFractionAsPercent(char*& cursor, UInt32 fraction)
{
    // 0.32 fraction to 24.8 percent
    WriteFixed(cursor, ((UInt64)fraction * 100 + 100) >> 24, 8, 3);
}

// Original: NUMERIC.DLL 0x20a24556 (FormatPercent7)
// Original: NUMERIC.DLL 0x20a24576 (FormatPercent8)
// Original: NUMERIC.DLL 0x20a24596 (FormatPercent14)
// Original: NUMERIC.DLL 0x20a245b6 (FormatPercent15)
// Original: NUMERIC.DLL 0x20a245d6 (FormatPercent16)
// Original: NUMERIC.DLL 0x20a245f6 (FormatPercent23)
// Original: NUMERIC.DLL 0x20a24615 (FormatPercent24)
// Original: NUMERIC.DLL 0x20a24634 (FormatPercent31)
void FormatBinaryPercent(char*& cursor, long number, int bits)
{
    // The comparison is signed. No number is below the limit for 31 bits, so
    // that format always prints 100 percent.
    long limit = 1 << bits;
    if (number >= limit)
        number = limit - 1;
    int missing = 32 - bits;
    WriteFractionAsPercent(cursor, ((UInt32)number << missing) | ((1u << missing) - 1));
}

// Original: NUMERIC.DLL 0x20a2465d
void FormatPercentSigned14(char*& cursor, short number)
{
    // -1 to 1 is shown as 0 to 100 percent.
    long biased = number + 0x4000;
    if (biased > 0x7fff)
        biased = 0x7fff;
    WriteFractionAsPercent(cursor, ((UInt32)biased << 17) | 0x1ffff);
}

// Units of the last place are 1/2^63 of the shifted angle. Each part has its own
// scale, so that the remainder can be doubled instead of multiplied by 60.
struct AngleScales {
    UInt64 degree;
    UInt64 minute;
    UInt64 second;
    UInt64 tenThousandth;
};

const AngleScales longitudeScales = {
    0x5b05b05b05b05b05ui64, 0x611722833944a55bui64,
    0x679024d03d1605b6ui64, 0x54d6bf8a3b0d88fbui64
};
const AngleScales latitudeScales = {
    0x0d90d471c71c71cui64, 0x0e785a12f684bdaui64,
    0x0f6f4f0329161f9ui64, 0x0ca4e97b6bcbac1ui64
};

// Original: NUMERIC.DLL 0x20a249e2 (ExtractDegrees)
// Original: NUMERIC.DLL 0x20a24a0f (ExtractMinutes)
// Original: NUMERIC.DLL 0x20a24a3c (ExtractSeconds)
// Original: NUMERIC.DLL 0x20a24a53 (ExtractSecondFraction)
UInt32 ExtractPart(UInt64& angle, UInt64 scale, int bits)
{
    // Restoring division. The remainder replaces the angle.
    UInt32 quotient = 0;
    for (;;) {
        quotient <<= 1;
        if ((__int64)(angle - scale) >= 0) {
            angle -= scale;
            quotient |= 1;
        }
        if (--bits == 0)
            return quotient;
        angle <<= 1;
    }
}

// Original: NUMERIC.DLL 0x20a24977 (BeginLongitude)
// Original: NUMERIC.DLL 0x20a249a9 (BeginLatitude)
// Original: NUMERIC.DLL 0x20a249d6 (StoreAngle)
void WriteDegreesMinutesSeconds(char*& cursor, __int64 number, bool latitude)
{
    char letter = latitude ? g_northLetter : g_eastLetter;
    if (number < 0) {
        letter = latitude ? g_southLetter : g_westLetter;
        number = -number;
    }
    *cursor++ = letter;

    // Half of 1/10000 second
    UInt64 angle = (UInt64)(number + (latitude ? 0x65 : 0x2a6b)) << 16;
    const AngleScales& scales = latitude ? latitudeScales : longitudeScales;

    angle >>= 1;
    WriteDigits(cursor, ExtractPart(angle, scales.degree, 9), 3);
    *cursor++ = '*';
    *cursor++ = ' ';
    angle <<= 1;
    WriteDigits(cursor, ExtractPart(angle, scales.minute, 6), 2);
    *cursor++ = '\'';
    *cursor++ = ' ';
    angle <<= 1;
    WriteDigits(cursor, ExtractPart(angle, scales.second, 6), 2);
    *cursor++ = '.';
    WriteDigits(cursor, ExtractPart(angle, scales.tenThousandth, 14), 4);
    *cursor++ = '"';
}

// Original: NUMERIC.DLL 0x20a23f5f (FormatLongitude)
// Original: NUMERIC.DLL 0x20a23fc2 (FormatLatitude)
// Original: NUMERIC.DLL 0x20a2468c (FormatLongitudeSeconds)
// Original: NUMERIC.DLL 0x20a246b7 (FormatLatitudeSeconds)
// Original: NUMERIC.DLL 0x20a24025 (FormatPositionFeet)
// Original: NUMERIC.DLL 0x20a24066 (FormatPositionMeters)
// Original: NUMERIC.DLL 0x20a244d3 (FormatPositionWholeFeet)
// Original: NUMERIC.DLL 0x20a24516 (FormatPositionWholeMeters)
void FormatCoordinate(char*& cursor, const void* value, Format format)
{
    // SIF48 and ANGL48 have the same layout.
    const SIF48* coordinate = (const SIF48*)value;
    __int64 number = ((__int64)coordinate->i << 16) | (UInt16)coordinate->f;

    // Retail clears g_fractionalMinutes during the formats with seconds.
    bool seconds = format == LongitudeSeconds || format == LatitudeSeconds || !g_fractionalMinutes;
    UInt64 magnitude;

    switch (format) {
    case Longitude:
    case LongitudeSeconds:
        if (seconds) {
            WriteDegreesMinutesSeconds(cursor, number, false);
        } else {
            FormatLongitudeMinutes(cursor, (const ANGL48*)value);
            cursor += strlen(cursor);
        }
        break;
    case Latitude:
    case LatitudeSeconds:
        if (seconds) {
            WriteDegreesMinutesSeconds(cursor, number, true);
        } else {
            FormatLatitudeMinutes(cursor, coordinate);
            cursor += strlen(cursor);
        }
        break;
    case PositionFeet:
        magnitude = WriteSign64(cursor, number);
        WriteFixed(cursor, RoundToInteger((double)(__int64)magnitude * feetPerMeter / 16777216.0), 8, 6);
        break;
    case PositionMeters:
        magnitude = WriteSign64(cursor, number);
        WriteFixed(cursor, magnitude >> 8, 8, 6);
        break;
    case PositionWholeFeet:
        magnitude = WriteSign64(cursor, number);
        WriteDigits(cursor, (UInt32)RoundToInteger((double)(__int64)magnitude * feetPerMeter / 4294967296.0), 6);
        break;
    case PositionWholeMeters:
        magnitude = WriteSign64(cursor, number);
        WriteDigits(cursor, (UInt32)(magnitude >> 16), 6);
        break;
    }
}

// Original: NUMERIC.DLL 0x20a242c5 (FormatHeight)
// Original: NUMERIC.DLL 0x20a242e3 (FormatAltitude)
// Original: NUMERIC.DLL 0x20a24301 (FormatLength)
// Original: NUMERIC.DLL 0x20a2431f (FormatPressure)
// Original: NUMERIC.DLL 0x20a2433d (FormatTemperature)
// Original: NUMERIC.DLL 0x20a2435b (FormatPosition)
// Original: NUMERIC.DLL 0x20a2438c (FormatDistance)
// Original: NUMERIC.DLL 0x20a24538 (FormatPositionWhole)
Format SelectUnits(Format format)
{
    int units = ImportTable.global.state->units_of_measure;
    switch (format) {
    case Height:
        return units == metricUnits ? Unsigned16 : HeightFeet;
    case Altitude:
        return units == metricUnits ? AltitudeMeters : AltitudeFeet;
    case Length:
        return units == metricUnits ? LengthMeters : LengthFeet;
    case Pressure:
        return units == usUnits ? PressureInches : PressureMillibars;
    case Temperature:
        return units == usUnits ? TemperatureFahrenheit : TemperatureCelsius;
    case Position:
        return units == metricUnits ? PositionMeters : PositionFeet;
    case Distance:
        return units == metricUnits ? DistanceMeters : DistanceFeet;
    case PositionWhole:
        return units == metricUnits ? PositionWholeMeters : PositionWholeFeet;
    default:
        return format;
    }
}

// Original: NUMERIC.DLL 0x20a24aa8
void TrimLeadingZeros(char* text)
{
    if (*text == '-' || *text == '+')
        ++text;
    // One digit always remains.
    while (text[0] == '0' && text[1] >= '0' && text[1] <= '9')
        memmove(text, text + 1, strlen(text));
}

// Every case is a procedure of its own in retail.
void WriteValue(char*& cursor, const void* value, Format format)
{
    const GLOBAL* state = ImportTable.global.state;
    UInt8 byte = *(const UInt8*)value;
    UInt16 word = *(const UInt16*)value;
    UInt32 dword = *(const UInt32*)value;
    long number = (long)dword;
    UInt32 magnitude;

    switch (format) {
    // Whole numbers
    case Unsigned16: // Original: NUMERIC.DLL 0x20a23e6f
        WriteDigits(cursor, word, 5);
        break;
    case Signed16: // Original: NUMERIC.DLL 0x20a23f24
        WriteDigits(cursor, WriteSign(cursor, (short)word), 5);
        break;
    case Byte: // Original: NUMERIC.DLL 0x20a23ecf
    case Percent: // Original: NUMERIC.DLL 0x20a23f0e
        WriteDigits(cursor, byte, 3);
        break;
    case Level: // Original: NUMERIC.DLL 0x20a23f03
        WriteDigits(cursor, byte, 2);
        break;
    case OneDigit: // Original: NUMERIC.DLL 0x20a240f9
        WriteDigits(cursor, word, 1);
        break;
    case TwoDigits: // Original: NUMERIC.DLL 0x20a24104
        WriteDigits(cursor, word, 2);
        break;
    case ThreeDigits: // Original: NUMERIC.DLL 0x20a2410f
        WriteDigits(cursor, word, 3);
        break;
    case FourDigits: // Original: NUMERIC.DLL 0x20a2411a
        WriteDigits(cursor, word, 4);
        break;
    case SixDigits: // Original: NUMERIC.DLL 0x20a240b5
        WriteDigits(cursor, dword, 6);
        break;
    case SevenDigits: // Original: NUMERIC.DLL 0x20a240bf
        WriteDigits(cursor, dword, 7);
        break;
    case Scaled128: // Original: NUMERIC.DLL 0x20a242a7
        // Values from 1 to 127 print as one.
        WriteDigits(cursor, dword && dword < 128 ? 1 : dword >> 7, 6);
        break;

    // Fixed-point numbers
    case Fixed32: // Original: NUMERIC.DLL 0x20a23e7a
        WriteFixed(cursor, dword, 16, 5);
        break;
    case BiasedFixed32: // Original: NUMERIC.DLL 0x20a23e84
        WriteFixed(cursor, dword + 0x40000000, 16, 5);
        break;
    case SmallFixed32: // Original: NUMERIC.DLL 0x20a240c9
        WriteFixed(cursor, dword, 16, 2);
        break;
    case Zoom: // Original: NUMERIC.DLL 0x20a23f4b
        WriteFixed(cursor, word * 1024 >> 8, 8, 3);
        break;
    case Fixed1x1: // Original: NUMERIC.DLL 0x20a241b4
        WriteFixed(cursor, word, 4, 1);
        break;
    case Fixed2x1: // Original: NUMERIC.DLL 0x20a241bf
        WriteFixed(cursor, word, 4, 2);
        break;
    case Fixed3x1: // Original: NUMERIC.DLL 0x20a241ca
        WriteFixed(cursor, word, 4, 3);
        break;
    case Fixed4x1: // Original: NUMERIC.DLL 0x20a241d5
        WriteFixed(cursor, word, 4, 4);
        break;
    case Fixed1x2: // Original: NUMERIC.DLL 0x20a241e0
        WriteFixed(cursor, word, 8, 1);
        break;
    case Fixed2x2: // Original: NUMERIC.DLL 0x20a241eb
        WriteFixed(cursor, word, 8, 2);
        break;
    case Fixed3x2: // Original: NUMERIC.DLL 0x20a241f6
    case Fixed3x2Word: // Original: NUMERIC.DLL 0x20a24681
        WriteFixed(cursor, word, 8, 3);
        break;
    case Fixed1x3: // Original: NUMERIC.DLL 0x20a24201
        WriteFixed(cursor, word, 12, 1);
        break;
    case Fixed2x3: // Original: NUMERIC.DLL 0x20a2420c
        WriteFixed(cursor, word, 12, 2);
        break;
    case Fixed1x4: // Original: NUMERIC.DLL 0x20a24217
        WriteFixed(cursor, word, 16, 1);
        break;
    case SignedFixed1x1: // Original: NUMERIC.DLL 0x20a243b7
        WriteFixed(cursor, WriteSign(cursor, (short)word), 4, 1);
        break;
    case SignedFixed2x1: // Original: NUMERIC.DLL 0x20a243c6
        WriteFixed(cursor, WriteSign(cursor, (short)word), 4, 2);
        break;
    case SignedFixed3x1: // Original: NUMERIC.DLL 0x20a243d5
        WriteFixed(cursor, WriteSign(cursor, (short)word), 4, 3);
        break;
    case SignedFixed4x1: // Original: NUMERIC.DLL 0x20a243e4
        WriteFixed(cursor, WriteSign(cursor, (short)word), 4, 4);
        break;
    case SignedFixed1x2: // Original: NUMERIC.DLL 0x20a243f3
        WriteFixed(cursor, WriteSign(cursor, (short)word), 8, 1);
        break;
    case SignedFixed2x2: // Original: NUMERIC.DLL 0x20a24402
        WriteFixed(cursor, WriteSign(cursor, (short)word), 8, 2);
        break;
    case SignedFixed3x2: // Original: NUMERIC.DLL 0x20a24411
        WriteFixed(cursor, WriteSign(cursor, (short)word), 8, 3);
        break;
    case SignedFixed1x3: // Original: NUMERIC.DLL 0x20a24420
        WriteFixed(cursor, WriteSign(cursor, (short)word), 12, 1);
        break;
    case SignedFixed2x3: // Original: NUMERIC.DLL 0x20a2442f
        WriteFixed(cursor, WriteSign(cursor, (short)word), 12, 2);
        break;
    case SignedFixed1x4: // Original: NUMERIC.DLL 0x20a2443e
        WriteFixed(cursor, WriteSign(cursor, (short)word), 16, 1);
        break;

    // Lengths in 24.8 meters, distances in 16.16 meters
    case HeightFeet: // Original: NUMERIC.DLL 0x20a23ebf
        WriteDigits(cursor, (UInt32)MetersToFeet(word), 6);
        break;
    case AltitudeFeet: // Original: NUMERIC.DLL 0x20a23e93
        magnitude = WriteSign(cursor, number + state->ground_alt);
        WriteDigits(cursor, (UInt32)(MetersToFeet(magnitude) >> 8), 6);
        break;
    case AltitudeMeters: // Original: NUMERIC.DLL 0x20a240e4
        magnitude = WriteSign(cursor, number + state->ground_alt) >> 8;
        // The sign of the value without the ground altitude is shifted in.
        if (number < 0)
            magnitude |= 0xff000000;
        WriteDigits(cursor, magnitude, 6);
        break;
    case LengthFeet: // Original: NUMERIC.DLL 0x20a23eda
        // Round to half a foot.
        magnitude = WriteSign(cursor, (long)(dword + (number < 0 ? -39 : 39)));
        WriteDigits(cursor, (UInt32)(MetersToFeet(magnitude) >> 8), 6);
        break;
    case LengthMeters: // Original: NUMERIC.DLL 0x20a240d3
        WriteDigits(cursor, WriteSign(cursor, number) >> 8, 6);
        break;
    case DistanceFeet: // Original: NUMERIC.DLL 0x20a24379
        WriteDigits(cursor, (UInt32)(MetersToFeet(dword) >> 16), 5);
        break;
    case DistanceMeters: // Original: NUMERIC.DLL 0x20a243aa
        WriteDigits(cursor, dword >> 16, 5);
        break;
    case NauticalMiles:
        WriteRoundedQuotient(cursor, MetersToFeet(dword), feetPerNauticalMile);
        break;
    case Kilometers:
        WriteRoundedQuotient(cursor, dword, metersPerKilometer);
        break;

    // Headings and courses as 16-bit binary angles
    case TrueHeading: // Original: NUMERIC.DLL 0x20a23f19
        WriteHeading(cursor, word);
        break;
    case MagneticHeading: // Original: NUMERIC.DLL 0x20a23ead
    case MagneticHeading2: // Original: NUMERIC.DLL 0x20a24295
        WriteHeading(cursor, (UInt16)(word - state->magvar));
        break;
    case HeadingDegrees: // Original: NUMERIC.DLL 0x20a24125
        // Half a degree is 91 units. North prints as 000 or 360.
        WriteDigits(cursor, (word + 91) * 360u >> 16, 3);
        break;
    case TrueCourse:
        WriteCourse(cursor, word);
        break;
    case MagneticCourse:
    case MagneticCourse2:
        WriteCourse(cursor, (UInt16)(word - state->magvar));
        break;

    // Radio settings
    case ComFrequency:
        FormatComFrequency(cursor, word);
        break;
    case NavFrequency:
        FormatNavFrequency(cursor, word);
        break;
    case Transponder:
        FormatTransponder(cursor, word);
        break;

    // Weather
    case PressureMillibars: // Original: NUMERIC.DLL 0x20a2413c
        WriteDigits(cursor, (word + 8) >> 4, 4);
        break;
    case PressureInches:
        FormatPressureInches(cursor, word);
        break;
    case TemperatureCelsius: // Original: NUMERIC.DLL 0x20a2416c
        WriteDigits(cursor, WriteSign(cursor, ((short)word + 0x80) >> 8), 3);
        break;
    case TemperatureFahrenheit:
        FormatTemperatureFahrenheit(cursor, (short)word);
        break;

    // Binary fractions as percentages
    case Percent7:
        FormatBinaryPercent(cursor, byte, 7);
        break;
    case Percent8:
        FormatBinaryPercent(cursor, byte, 8);
        break;
    case Percent14:
        FormatBinaryPercent(cursor, word, 14);
        break;
    case Percent15:
        FormatBinaryPercent(cursor, word, 15);
        break;
    case Percent16:
        FormatBinaryPercent(cursor, word, 16);
        break;
    case Percent23:
        FormatBinaryPercent(cursor, number, 23);
        break;
    case Percent24:
        FormatBinaryPercent(cursor, number, 24);
        break;
    case Percent31:
        FormatBinaryPercent(cursor, number, 31);
        break;
    case Percent32: // Original: NUMERIC.DLL 0x20a24653
        WriteFractionAsPercent(cursor, dword);
        break;
    case PercentSigned14:
        FormatPercentSigned14(cursor, (short)word);
        break;

    case Longitude:
    case Latitude:
    case LongitudeSeconds:
    case LatitudeSeconds:
    case PositionFeet:
    case PositionMeters:
    case PositionWholeFeet:
    case PositionWholeMeters:
        FormatCoordinate(cursor, value, format);
        break;

    default: // Original: NUMERIC.DLL 0x20a23e6e
        break;
    }
}

} // namespace

// Original: NUMERIC.DLL 0x20a23e00
extern "C" char* FormatValue(const void* value, int format, char* text)
{
    if (!text)
        text = defaultText;
    UInt32 index = format & ~TrimZeros;
    if (index >= FormatCount)
        return 0;

    char* cursor = text;
    WriteValue(cursor, value, SelectUnits((Format)index));
    *cursor = 0;

    // Retail wants to exclude longitudes, latitudes and headings from trimming, but
    // compares their numbers with the format that still contains the flag.
    if (format & TrimZeros)
        TrimLeadingZeros(text);
    return text;
}
