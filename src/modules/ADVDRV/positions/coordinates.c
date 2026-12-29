#include <math.h>
#include "positions/coordinates.h"
#include "adventure/program.h"

#define METERS_PER_DEGREE 111130.555 // Of latitude

// Original: ADVDRV.DLL 0x206158c0
// FUNCTION: ADVDRV 0x206158c0
void SetLatitude(double degrees, SIF48* latitude)
{
    if (degrees >= 180.0) {
        degrees = fmod(degrees, 360.0);
        if (degrees >= 180.0)
            degrees -= 360.0;
    } else if (degrees < -180.0) {
        degrees = fmod(degrees, 360.0);
        if (degrees < -180.0)
            degrees += 360.0;
    }
    if (degrees > 90.0)
        degrees = 90.0;
    else if (degrees < -90.0)
        degrees = -90.0;
    if (g_southLatitudes == TRUE)
        degrees = -degrees;
    SetFixed(degrees * METERS_PER_DEGREE, latitude);
}

// Original: ADVDRV.DLL 0x20615980
// FUNCTION: ADVDRV 0x20615980
double GetLatitude(SIF48 latitude)
{
    double degrees = FixedToDouble(latitude) / METERS_PER_DEGREE;

    if (g_southLatitudes == TRUE)
        degrees = -degrees;
    return degrees;
}

// Original: ADVDRV.DLL 0x206159b0
// FUNCTION: ADVDRV 0x206159b0
void SetLongitude(double degrees, ANGL48* longitude)
{
    if (!g_eastLongitudes)
        degrees = 360.0 - degrees;
    DegreesToLongitude(degrees, longitude);
}

// Original: ADVDRV.DLL 0x206159e0
// FUNCTION: ADVDRV 0x206159e0
double GetLongitude(ANGL48 longitude)
{
    double degrees = LongitudeToDegrees(longitude);

    if (!g_eastLongitudes)
        degrees = 360.0 - degrees;
    return degrees;
}

// Original: ADVDRV.DLL 0x20615a10
// FUNCTION: ADVDRV 0x20615a10
double LongitudeToDegrees(ANGL48 longitude)
{
    return longitude.hi * (360.0 / 4294967296.0);
}

// Original: ADVDRV.DLL 0x20615a30
// FUNCTION: ADVDRV 0x20615a30
void DegreesToLongitude(double degrees, ANGL48* longitude)
{
    if (degrees >= 360.0) {
        degrees = fmod(degrees, 360.0);
    } else if (degrees <= 0.0) {
        if (degrees <= -360.0)
            degrees = fmod(degrees, 360.0);
        degrees += 360.0;
    }
    SetFixed(degrees * (4294967296.0 / 360.0), (SIF48*)longitude);
}

// Original: ADVDRV.DLL 0x20615aa0
// FUNCTION: ADVDRV 0x20615aa0
void SetFixed(double value, SIF48* fixed)
{
    double fraction;

    if (value != 0.0)
        value += 0.5 / 65536.0;
    else
        value -= 0.5 / 65536.0;
    fraction = modf(value, &value);
    fixed->i = (int)value;
    fixed->f = (unsigned short)(int)fabs(fraction * 65536.0);
}

// Original: ADVDRV.DLL 0x20615b10
// FUNCTION: ADVDRV 0x20615b10
double FixedToDouble(SIF48 fixed)
{
    double fraction;

    if (fixed.i > 0) {
        fraction = fixed.f / 65536.0;
        return fraction + fixed.i;
    }
    fraction = fixed.f / 65536.0;
    return fixed.i - fraction;
}
