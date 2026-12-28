#include <math.h>
#include "module/state.h"
#include "motion.h"

extern double g_inverse65535, g_scale65535, g_angleUnitsPerRadian;
// GLOBAL: SIM1 0x220227a0
double g_heightAboveGround;
// GLOBAL: SIM1 0x2201d8c8
double g_positionToFeet = 3.28083;
// GLOBAL: SIM1 0x2201d8d0
double g_feetToPosition = 0.3048;
// GLOBAL: SIM1 0x2201d8d8
double g_speedToFeet = 3.28083;
// GLOBAL: SIM1 0x220218d8
unsigned g_loadedContacts;
// GLOBAL: SIM1 0x220218e4
unsigned g_groundContacts;
// GLOBAL: SIM1 0x220216f0
double g_previousWorldPitchRate;
// GLOBAL: SIM1 0x220216f8
double g_previousWorldBankRate;
// GLOBAL: SIM1 0x22021700
double g_previousWorldHeadingRate;

// Original: SIM1.sim 0x22003b30
// FUNCTION: SIM1 0x22003b30
void IntegratePosition()
{
    if (ImportTable.state->positionMode && !ImportTable.state->overrideHold &&
        ImportTable.state->holdPosition)
        return;

    unsigned rate = 1;
    if (g_heightAboveGround >= 50.0 && ImportTable.state->simulationRate > 1024)
        rate = ImportTable.state->simulationRate >> 10;

    // The accumulator uses 16 fractional bits. The low word of each
    // eight-byte coordinate is outside the part updated by SIM1.
    const double inverseRadius = 4.786900188092866e-08;
    double north = (g_previousWorldZ + g_worldZ) * g_stepSeconds * g_half
                 * rate * g_feetToPosition * g_scale65535;
    __int64 latitude = (__int64)north + (__int64)(long)ImportTable.state->position[0].whole * 65536
                     + ImportTable.state->position[0].fraction;
    ImportTable.state->position[0].fraction = (unsigned short)latitude;
    ImportTable.state->position[0].whole = (long)(latitude >> 16);

    double radians = latitude * g_positionToFeet * g_inverse65535 * inverseRadius;
    double longitudeScale = fabs(radians) < g_half * 3.14159265359 - 1.0e-7
                          ? 1.0 / cos(radians) : 9999.0;
    double east = (g_previousWorldX + g_worldX) * g_stepSeconds * g_half * rate
                * longitudeScale * g_scale65535 * g_scale65535 * g_angleUnitsPerRadian * inverseRadius;
    __int64 longitude = (__int64)ImportTable.state->position[1].whole * 65536 + (__int64)east
                      + ImportTable.state->position[1].fraction;
    ImportTable.state->position[1].fraction = (unsigned short)longitude;
    ImportTable.state->position[1].whole = (long)(longitude >> 16);

    double vertical = (g_previousWorldY + g_worldY) * g_stepSeconds * g_half
                    * g_feetToPosition * g_scale65535 * rate;
    __int64 altitude = (__int64)vertical + (__int64)(long)ImportTable.state->position[2].whole * 65536
                     + ImportTable.state->position[2].fraction;
    ImportTable.state->position[2].fraction = (unsigned short)altitude;
    ImportTable.state->position[2].whole = (long)(altitude >> 16);
}

// Original: SIM1.sim 0x22003e20
// FUNCTION: SIM1 0x22003e20
void StopGroundDrift()
{
    double maxSpeed, maxAngularAccel2, maxRate2, maxAccel2;
    if (g_loadedContacts >= 2) {
        maxSpeed = 0.5;
        maxAngularAccel2 = 40.0;
        maxRate2 = 0.01;
        maxAccel2 = 10.0;
    } else {
        maxSpeed = 0.083;
        maxAngularAccel2 = 0.8;
        maxRate2 = 5.0e-7;
        maxAccel2 = 0.6;
    }

    if (g_groundContacts >= 3 &&
        ImportTable.state->groundSpeed * g_speedToFeet * g_inverse65535 < maxSpeed &&
        g_headingAccel*g_headingAccel + g_bankAccel*g_bankAccel + g_pitchAccel*g_pitchAccel < maxAngularAccel2 &&
        g_worldHeadingRate*g_worldHeadingRate + g_worldBankRate*g_worldBankRate +
            g_worldPitchRate*g_worldPitchRate < maxRate2 &&
        g_accelZ*g_accelZ + g_accelY*g_accelY + g_accelX*g_accelX < maxAccel2) {
        g_worldX = g_worldY = g_worldZ = 0.0;
        g_previousWorldX = g_previousWorldY = g_previousWorldZ = 0.0;
        g_bodyX = g_bodyY = g_bodyZ = 0.0;
        g_worldPitchRate = g_worldBankRate = g_worldHeadingRate = 0.0;
        g_previousWorldPitchRate = g_previousWorldBankRate = g_previousWorldHeadingRate = 0.0;
        g_bodyPitchRate = g_bodyBankRate = g_bodyHeadingRate = 0.0;
        g_previousDw = g_previousDx = g_previousDy = g_previousDz = 0.0;
    }
}
