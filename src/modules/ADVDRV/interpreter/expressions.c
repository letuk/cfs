#include "interpreter/interpreter.h"
#include "adventure/adventure.h"
#include "module/imports.h"
#include "positions/coordinates.h"
#include "variables/variables.h"
#include "combat/aircraft_operators.h"

#define OPERATOR_LIST 1 // Begins an expression in postfix notation, which ends with zero

#define DEGREES_PER_RADIAN 57.295779513
#define NAUTICAL_MILES_PER_METER (0.53995680345572354 / 1000.0)

typedef struct OperatorEntry {
    int id;
    OperatorFunction execute;
} OperatorEntry;

int IsStackEmpty(void);
void InvalidOperator(void);

extern OperatorEntry g_operatorTable[61];

// Original: ADVDRV.DLL 0x20612f60
// FUNCTION: ADVDRV 0x20612f60
void InitializeOperators(void)
{
    unsigned i;

    for (i = 0; i < OPERATOR_COUNT; ++i)
        g_operators[i] = InvalidOperator;
    for (i = 0; i < sizeof(g_operatorTable) / sizeof(g_operatorTable[0]); ++i)
        g_operators[g_operatorTable[i].id] = g_operatorTable[i].execute;
}

// Original: ADVDRV.DLL 0x20612f90
// FUNCTION: ADVDRV 0x20612f90
void ReadTarget(AssignmentTarget* target)
{
    switch (ReadByte()) {
    case OPERATOR_NUMBER:
        target->isVariable = FALSE;
        target->number = (double*)(g_program + *(int*)g_next);
        g_next += sizeof(int);
        break;
    case OPERATOR_VARIABLE:
        target->isVariable = TRUE;
        target->variable = *(unsigned short*)g_next;
        g_next += sizeof(short);
        target->readOnly = IsReadOnly(target->variable);
        break;
    default:
        InvalidProgram();
        break;
    }
}

// Original: ADVDRV.DLL 0x20613020
// FUNCTION: ADVDRV 0x20613020
void Assign(AssignmentTarget* target, double value)
{
    if (!target->isVariable)
        *target->number = value;
    else
        SetVariable(target->variable, value);
}

// Original: ADVDRV.DLL 0x20613060
// FUNCTION: ADVDRV 0x20613060
double EvaluateNumber(void)
{
    double result;
    unsigned operation = ReadByte();

    if (operation == OPERATOR_LIST) {
        while ((operation = ReadByte()) != 0)
            g_operators[operation]();
    } else {
        g_operators[operation]();
    }
    result = Pop();
    if (!IsStackEmpty())
        InvalidProgram();
    return result;
}

// Original: ADVDRV.DLL 0x206130d0
// FUNCTION: ADVDRV 0x206130d0
int EvaluateInteger(void)
{
    return (int)EvaluateNumber();
}

// Does not stop the program at once, but at the next frame.
// Original: ADVDRV.DLL 0x206130e0
// FUNCTION: ADVDRV 0x206130e0
void Push(double value)
{
    if (g_stackSize + 1 == STACK_SIZE)
        InvalidProgram();
    g_stack[g_stackSize++] = value;
}

// Original: ADVDRV.DLL 0x20613110
// FUNCTION: ADVDRV 0x20613110
double Pop(void)
{
    if (!g_stackSize)
        InvalidProgram();
    return g_stack[--g_stackSize];
}

// Original: ADVDRV.DLL 0x20613140
// FUNCTION: ADVDRV 0x20613140
int IsStackEmpty(void)
{
    return g_stackSize == 0;
}

// Original: ADVDRV.DLL 0x20613150
// FUNCTION: ADVDRV 0x20613150
void InvalidOperator(void)
{
    InvalidProgram();
}

// Original: ADVDRV.DLL 0x20613160
// FUNCTION: ADVDRV 0x20613160
void PushByte(void)
{
    double value = *(signed char*)g_next;

    g_next += sizeof(char);
    Push(value);
}

// Original: ADVDRV.DLL 0x20613190
// FUNCTION: ADVDRV 0x20613190
void PushShort(void)
{
    double value = *(short*)g_next;

    g_next += sizeof(short);
    Push(value);
}

// Original: ADVDRV.DLL 0x206131d0
// FUNCTION: ADVDRV 0x206131d0
void PushInteger(void)
{
    double value = *(int*)g_next;

    g_next += sizeof(int);
    Push(value);
}

// Original: ADVDRV.DLL 0x20613200
// FUNCTION: ADVDRV 0x20613200
void StopOperator(void)
{
    StopAdventure();
}

// Original: ADVDRV.DLL 0x20613210
// FUNCTION: ADVDRV 0x20613210
void PushDouble(void)
{
    double value = *(double*)g_next;

    g_next += sizeof(double);
    Push(value);
}

// Original: ADVDRV.DLL 0x20613240
// FUNCTION: ADVDRV 0x20613240
void PushNumber(void)
{
    double value = *(double*)(g_program + *(int*)g_next);

    g_next += sizeof(int);
    Push(value);
}

// Original: ADVDRV.DLL 0x20613280
// FUNCTION: ADVDRV 0x20613280
void PushVariable(void)
{
    int variable = *(unsigned short*)g_next;

    g_next += sizeof(short);
    Push(GetVariable(variable));
}

// Original: ADVDRV.DLL 0x206132b0
// FUNCTION: ADVDRV 0x206132b0
void Add(void)
{
    double right = Pop();
    double left = Pop();

    Push(left + right);
}

// Original: ADVDRV.DLL 0x206132e0
// FUNCTION: ADVDRV 0x206132e0
void Subtract(void)
{
    double right = Pop();
    double left = Pop();

    Push(left - right);
}

// Original: ADVDRV.DLL 0x20613310
// FUNCTION: ADVDRV 0x20613310
void Multiply(void)
{
    double right = Pop();
    double left = Pop();

    Push(left * right);
}

// Original: ADVDRV.DLL 0x20613340
// FUNCTION: ADVDRV 0x20613340
void Divide(void)
{
    double right = Pop();
    double left = Pop();

    Push(left / right);
}

// Original: ADVDRV.DLL 0x20613370
// FUNCTION: ADVDRV 0x20613370
void DivideIntegers(void)
{
    int right = (int)Pop();
    int left = (int)Pop();

    Push(left / right);
}

// Original: ADVDRV.DLL 0x206133b0
// FUNCTION: ADVDRV 0x206133b0
void Remainder(void)
{
    int right = (int)Pop();
    int left = (int)Pop();

    Push(left % right);
}

// Original: ADVDRV.DLL 0x206133f0
// FUNCTION: ADVDRV 0x206133f0
void BitAnd(void)
{
    int value = (int)Pop();

    value &= (int)Pop();
    Push(value);
}

// Original: ADVDRV.DLL 0x20613420
// FUNCTION: ADVDRV 0x20613420
void BitOr(void)
{
    int value = (int)Pop();

    value |= (int)Pop();
    Push(value);
}

// Original: ADVDRV.DLL 0x20613450
// FUNCTION: ADVDRV 0x20613450
void BitExclusiveOr(void)
{
    int value = (int)Pop();

    value ^= (int)Pop();
    Push(value);
}

// Original: ADVDRV.DLL 0x20613480
// FUNCTION: ADVDRV 0x20613480
void IsEqual(void)
{
    double right = Pop();
    double left = Pop();

    Push(left == right);
}

// Original: ADVDRV.DLL 0x206134c0
// FUNCTION: ADVDRV 0x206134c0
void IsNotEqual(void)
{
    double right = Pop();
    double left = Pop();

    Push(left != right);
}

// Original: ADVDRV.DLL 0x20613500
// FUNCTION: ADVDRV 0x20613500
void IsLess(void)
{
    double right = Pop();
    double left = Pop();

    Push(left < right);
}

// Original: ADVDRV.DLL 0x20613540
// FUNCTION: ADVDRV 0x20613540
void IsLessOrEqual(void)
{
    double right = Pop();
    double left = Pop();

    Push(left <= right);
}

// Original: ADVDRV.DLL 0x20613580
// FUNCTION: ADVDRV 0x20613580
void IsGreater(void)
{
    double right = Pop();
    double left = Pop();

    Push(left > right);
}

// Original: ADVDRV.DLL 0x206135c0
// FUNCTION: ADVDRV 0x206135c0
void IsGreaterOrEqual(void)
{
    double right = Pop();
    double left = Pop();

    Push(left >= right);
}

// Original: ADVDRV.DLL 0x20613600
// FUNCTION: ADVDRV 0x20613600
void And(void)
{
    int right = (int)Pop();
    int left = (int)Pop();

    Push(left && right);
}

// Original: ADVDRV.DLL 0x20613650
// FUNCTION: ADVDRV 0x20613650
void Or(void)
{
    int right = (int)Pop();
    int left = (int)Pop();

    Push(left || right);
}

// Original: ADVDRV.DLL 0x20613690
// FUNCTION: ADVDRV 0x20613690
void Not(void)
{
    Push(!(int)Pop());
}

// Original: ADVDRV.DLL 0x206136c0
// FUNCTION: ADVDRV 0x206136c0
void Negate(void)
{
    Push(-Pop());
}

// Also converts a decimal time to its hours.
// Original: ADVDRV.DLL 0x206136e0
// FUNCTION: ADVDRV 0x206136e0
void Truncate(void)
{
    Push((int)Pop());
}

// Original: ADVDRV.DLL 0x20613700
// FUNCTION: ADVDRV 0x20613700
void Fraction(void)
{
    double value = Pop();

    Push(value - (int)value);
}

// Original: ADVDRV.DLL 0x20613730
// FUNCTION: ADVDRV 0x20613730
void IsBetween(void)
{
    double high = Pop();
    double low = Pop();
    double value = Pop();

    Push(value >= low && value <= high);
}

// Original: ADVDRV.DLL 0x206137a0
// FUNCTION: ADVDRV 0x206137a0
void FeetToMeters(void)
{
    Push(Pop() / 3.28084);
}

// Original: ADVDRV.DLL 0x206137c0
// FUNCTION: ADVDRV 0x206137c0
void MetersToFeet(void)
{
    Push(Pop() * 3.28084);
}

// Original: ADVDRV.DLL 0x206137e0
// FUNCTION: ADVDRV 0x206137e0
void FahrenheitToCelsius(void)
{
    Push((Pop() - 32.0) * (5.0 / 9.0));
}

// Original: ADVDRV.DLL 0x20613800
// FUNCTION: ADVDRV 0x20613800
void CelsiusToFahrenheit(void)
{
    double value = Pop() * 1.8;

    Push(value + 32.0);
}

// Original: ADVDRV.DLL 0x20613820
// FUNCTION: ADVDRV 0x20613820
void MillibarsToInches(void)
{
    Push(Pop() / 33.86363636);
}

// Original: ADVDRV.DLL 0x20613840
// FUNCTION: ADVDRV 0x20613840
void InchesToMillibars(void)
{
    Push(Pop() * 33.86363636);
}

// Original: ADVDRV.DLL 0x20613860
// FUNCTION: ADVDRV 0x20613860
void KilometersToNauticalMiles(void)
{
    Push(Pop() / 1.852);
}

// Original: ADVDRV.DLL 0x20613880
// FUNCTION: ADVDRV 0x20613880
void NauticalMilesToKilometers(void)
{
    Push(Pop() * 1.852);
}

// Original: ADVDRV.DLL 0x206138a0
// FUNCTION: ADVDRV 0x206138a0
void NauticalMilesToMiles(void)
{
    Push(Pop() * (6076.115 / 5280.0));
}

// Original: ADVDRV.DLL 0x206138c0
// FUNCTION: ADVDRV 0x206138c0
void MilesToNauticalMiles(void)
{
    Push(Pop() / (6076.115 / 5280.0));
}

// Nautical miles from the aircraft to a point at its altitude.
// Original: ADVDRV.DLL 0x206138e0
// FUNCTION: ADVDRV 0x206138e0
void Distance(void)
{
    double longitude = Pop();
    double latitude = Pop();
    LATLONALT target;
    unsigned short bearing;
    int distance;

    SetLatitude(latitude, &target.lat);
    SetLongitude(longitude, &target.lon);
    target.alt = ImportTable.global.state->plane0time.alt;
    ImportTable.main.link->computeBearing(&target, &ImportTable.global.state->plane0time.lla, &bearing, &distance);
    Push(distance * NAUTICAL_MILES_PER_METER);
}

// Nautical miles from the aircraft to a point on the ground. GLOBAL::ground_alt has
// 8 fractional bits (see BearingAngle), but the shift removes 24.
// Original: ADVDRV.DLL 0x20613970
// FUNCTION: ADVDRV 0x20613970
void GroundDistance(void)
{
    double longitude = Pop();
    double latitude = Pop();
    LATLONALT target;
    unsigned short bearing;
    int distance;

    SetLatitude(latitude, &target.lat);
    SetLongitude(longitude, &target.lon);
    target.alt.f = 0;
    target.alt.i = ImportTable.global.state->ground_alt >> 24;
    ImportTable.main.link->computeBearing(&target, &ImportTable.global.state->plane0time.lla, &bearing, &distance);
    Push(distance * NAUTICAL_MILES_PER_METER);
}

// Nautical miles between two points at the altitude of the aircraft.
// Original: ADVDRV.DLL 0x20613a00
// FUNCTION: ADVDRV 0x20613a00
void DistanceBetween(void)
{
    double toLongitude = Pop();
    double toLatitude = Pop();
    double fromLongitude = Pop();
    double fromLatitude = Pop();
    LATLONALT to;
    LATLONALT from;
    unsigned short bearing;
    int distance;

    SetLatitude(toLatitude, &to.lat);
    SetLongitude(toLongitude, &to.lon);
    to.alt = ImportTable.global.state->plane0time.alt;
    SetLatitude(fromLatitude, &from.lat);
    SetLongitude(fromLongitude, &from.lon);
    from.alt = ImportTable.global.state->plane0time.alt;
    ImportTable.main.link->computeBearing(&to, &from, &bearing, &distance);
    Push(distance * NAUTICAL_MILES_PER_METER);
}

// Magnetic bearing between the aircraft and a point in degrees.
// Original: ADVDRV.DLL 0x20613ae0
// FUNCTION: ADVDRV 0x20613ae0
void Bearing(void)
{
    double longitude = Pop();
    double latitude = Pop();
    LATLONALT target;
    unsigned short bearing;
    int distance;

    SetLatitude(latitude, &target.lat);
    SetLongitude(longitude, &target.lon);
    target.alt.f = 0;
    target.alt.i = 0;
    ImportTable.main.link->computeBearing(&target, &ImportTable.global.state->plane0time.lla, &bearing, &distance);
    bearing -= ImportTable.global.state->magvar;
    Push(bearing * (360.0 / 65536.0));
}

// Angle in degrees under which the aircraft appears from a point on the ground.
// The two variables are the coordinates of the point first, then the legs of the
// triangle: retail keeps both pairs in the same places.
// Original: ADVDRV.DLL 0x20613b90
// FUNCTION: ADVDRV 0x20613b90
void ElevationAngle(void)
{
    double y = Pop();
    double x = Pop();
    LATLONALT target;
    unsigned short bearing;
    int distance;

    SetLatitude(x, &target.lat);
    SetLongitude(y, &target.lon);
    target.alt = ImportTable.global.state->plane0time.alt;
    ImportTable.main.link->computeBearing(&target, &ImportTable.global.state->plane0time.lla, &bearing, &distance);
    x = distance;
    y = FixedToDouble(ImportTable.global.state->plane0time.alt) - ImportTable.global.state->ground_alt / 256.0;
    // Retail keeps a frame pointer only in this function and passes all three values
    // through memory, which shows an __asm block. The intrinsic atan2 does neither.
    __asm {
        fld y
        fld x
        fpatan
        fstp x
    }
    Push(x * DEGREES_PER_RADIAN);
}

// Minutes of an angle or a time.
// Original: ADVDRV.DLL 0x20613c50
// FUNCTION: ADVDRV 0x20613c50
void Minutes(void)
{
    double value = Pop();

    Push((int)((value - (int)value) * 60.0));
}

// Seconds of an angle or a time.
// Original: ADVDRV.DLL 0x20613c90
// FUNCTION: ADVDRV 0x20613c90
void Seconds(void)
{
    double minutes = Pop() * 60.0;

    Push((minutes - (int)minutes) * 60.0);
}

// Like IsBetween for headings, where the range may contain north. The value itself is
// not reduced.
// Original: ADVDRV.DLL 0x20613cd0
// FUNCTION: ADVDRV 0x20613cd0
void IsAngleBetween(void)
{
    double high = Pop();
    double low = Pop();
    double value = Pop();
    int isBetween;

    if (low >= 360.0)
        low -= 360.0;
    else if (low < 0.0)
        low += 360.0;
    if (high >= 360.0)
        high -= 360.0;
    else if (high < 0.0)
        high += 360.0;
    if (high > low)
        isBetween = value >= low && value <= high;
    else
        isBetween = (value >= low && value <= 360.0) || value <= high;
    Push(isBetween);
}

// GLOBAL: ADVDRV 0x2061a1c0
OperatorEntry g_operatorTable[61] = {
    { 0x02, PushByte },
    { 0x03, PushShort },
    { 0x04, PushInteger },
    { 0x05, PushDouble },
    { 0x06, StopOperator },
    { 0x07, PushNumber },
    { 0x08, PushVariable },
    { 0x09, Add },
    { 0x0a, Subtract },
    { 0x0b, Multiply },
    { 0x0c, Divide },
    { 0x0d, DivideIntegers },
    { 0x0e, Remainder },
    { 0x0f, BitAnd },
    { 0x10, BitOr },
    { 0x11, BitExclusiveOr },
    { 0x12, IsEqual },
    { 0x13, IsNotEqual },
    { 0x14, IsLess },
    { 0x15, IsLessOrEqual },
    { 0x16, IsGreater },
    { 0x17, IsGreaterOrEqual },
    { 0x18, And },
    { 0x19, Or },
    { 0x1a, Not },
    { 0x1b, Negate },
    { 0x1c, Truncate },
    { 0x1d, Fraction },
    { 0x1e, IsBetween },
    { 0x1f, FeetToMeters },
    { 0x20, MetersToFeet },
    { 0x21, FahrenheitToCelsius },
    { 0x22, CelsiusToFahrenheit },
    { 0x23, MillibarsToInches },
    { 0x24, InchesToMillibars },
    { 0x25, KilometersToNauticalMiles },
    { 0x26, NauticalMilesToKilometers },
    { 0x27, NauticalMilesToMiles },
    { 0x28, MilesToNauticalMiles },
    { 0x29, Distance },
    { 0x2a, GroundDistance },
    { 0x2b, Bearing },
    { 0x2c, ElevationAngle },
    { 0x2d, Truncate },
    { 0x2e, Minutes },
    { 0x2f, Seconds },
    { 0x30, DistanceBetween },
    { 0x31, IsAngleBetween },
    { 0x33, AircraftLatitude },
    { 0x34, AircraftLongitude },
    { 0x35, AircraftAltitude },
    { 0x36, AircraftPitch },
    { 0x37, AircraftBank },
    { 0x38, AircraftHeading },
    { 0x39, AircraftGroundDistance },
    { 0x3a, AircraftDistance },
    { 0x3b, AircraftClosingSpeed },
    { 0x3c, AircraftRelativeBearing },
    { 0x3d, AircraftValue },
    { 0x3e, AircraftFirstCount },
    { 0x3f, AircraftSecondCount }
};
