#include "combat/aircraft_operators.h"
#include "interpreter/interpreter.h"
#include "module/imports.h"
#include "positions/coordinates.h"

#define DEGREES_PER_UNIT (360.0 / 4294967296.0) // Angles of PBH32
#define NAUTICAL_MILES_PER_METER (0.001 / 1.852)

// Zero stands for an aircraft that does not exist.
// Original: ADVDRV.DLL 0x206187f0
// FUNCTION: ADVDRV 0x206187f0
void AircraftLatitude(void)
{
    const LATLONALT* position;
    double value;

    position = ImportTable.missions.link->getPosition((int)Pop());
    if (position)
        value = GetLatitude(position->lat);
    else
        value = 0.0;
    Push(value);
}

// Original: ADVDRV.DLL 0x20618850
// FUNCTION: ADVDRV 0x20618850
void AircraftLongitude(void)
{
    const LATLONALT* position;
    double value;

    position = ImportTable.missions.link->getPosition((int)Pop());
    if (position)
        value = GetLongitude(position->lon);
    else
        value = 0.0;
    Push(value);
}

// Feet
// Original: ADVDRV.DLL 0x206188c0
// FUNCTION: ADVDRV 0x206188c0
void AircraftAltitude(void)
{
    const LATLONALT* position;
    double fraction;
    double value;

    position = ImportTable.missions.link->getPosition((int)Pop());
    if (position) {
        value = ((fraction = position->alt.f / 65536.0) + position->alt.i) * 3.28084;
    } else {
        value = 0.0;
    }
    Push(value);
}

// Original: ADVDRV.DLL 0x20618940
// FUNCTION: ADVDRV 0x20618940
void AircraftPitch(void)
{
    const PBH32* attitude;
    double value;

    attitude = ImportTable.missions.link->getAttitude((int)Pop());
    if (attitude)
        value = -(attitude->pitch * DEGREES_PER_UNIT);
    else
        value = 0.0;
    Push(value);
}

// Original: ADVDRV.DLL 0x206189b0
// FUNCTION: ADVDRV 0x206189b0
void AircraftBank(void)
{
    const PBH32* attitude;
    double value;

    attitude = ImportTable.missions.link->getAttitude((int)Pop());
    if (attitude)
        value = attitude->bank * DEGREES_PER_UNIT;
    else
        value = 0.0;
    Push(value);
}

// Magnetic heading
// Original: ADVDRV.DLL 0x20618a20
// FUNCTION: ADVDRV 0x20618a20
void AircraftHeading(void)
{
    const PBH32* attitude;
    unsigned heading;

    attitude = ImportTable.missions.link->getAttitude((int)Pop());
    if (attitude)
        heading = attitude->heading - (ImportTable.global.state->magvar << 16);
    else
        heading = 0;
    Push(heading * DEGREES_PER_UNIT);
}

// Nautical miles to the aircraft of the user. The scale of the result is ignored.
// Original: ADVDRV.DLL 0x20618a80
// FUNCTION: ADVDRV 0x20618a80
void AircraftGroundDistance(void)
{
    const LATLONALT* position;
    unsigned distance;
    unsigned short bearing;
    unsigned char scale;

    position = ImportTable.missions.link->getPosition((int)Pop());
    if (position)
        ImportTable.utility.link->comparePositions(&ImportTable.global.state->plane0time.lla, position,
            COMPARE_DISTANCE | COMPARE_LEVEL, &distance, &bearing, &scale);
    else
        distance = 0;
    Push(distance * NAUTICAL_MILES_PER_METER);
}

// Original: ADVDRV.DLL 0x20618b00
// FUNCTION: ADVDRV 0x20618b00
void AircraftDistance(void)
{
    const LATLONALT* position;
    unsigned distance;
    unsigned short bearing;
    unsigned char scale;

    position = ImportTable.missions.link->getPosition((int)Pop());
    if (position)
        ImportTable.utility.link->comparePositions(&ImportTable.global.state->plane0time.lla, position,
            COMPARE_DISTANCE, &distance, &bearing, &scale);
    else
        distance = 0;
    Push(distance * NAUTICAL_MILES_PER_METER);
}

// Original: ADVDRV.DLL 0x20618b80
// FUNCTION: ADVDRV 0x20618b80
void AircraftClosingSpeed(void)
{
    double value;
    double result;
    int aircraft = (int)Pop();

    if (ImportTable.missions.link->getClosingSpeed(aircraft, &value))
        result = value;
    else
        result = 0.0;
    Push(result);
}

// Original: ADVDRV.DLL 0x20618be0
// FUNCTION: ADVDRV 0x20618be0
void AircraftRelativeBearing(void)
{
    double value;
    double result;
    int aircraft = (int)Pop();

    if (ImportTable.missions.link->getRelativeBearing(aircraft, &value))
        result = value;
    else
        result = 0.0;
    Push(result);
}

// Original: ADVDRV.DLL 0x20618c40
// FUNCTION: ADVDRV 0x20618c40
void AircraftValue(void)
{
    double value;
    double result;
    int aircraft = (int)Pop();

    if (ImportTable.missions.link->getValue70(aircraft, &value))
        result = value;
    else
        result = -1.0;
    Push(result);
}

// Does not check whether the aircraft exists.
// Original: ADVDRV.DLL 0x20618ca0
// FUNCTION: ADVDRV 0x20618ca0
void AircraftFirstCount(void)
{
    unsigned first;
    unsigned second;
    int aircraft = (int)Pop();

    ImportTable.missions.link->getCounts(aircraft, &first, &second);
    Push(first);
}

// Original: ADVDRV.DLL 0x20618cf0
// FUNCTION: ADVDRV 0x20618cf0
void AircraftSecondCount(void)
{
    unsigned first;
    unsigned second;
    int aircraft = (int)Pop();

    ImportTable.missions.link->getCounts(aircraft, &first, &second);
    Push(second);
}
