#include "navigation.h"

// Altitude of stations that stand on the ground at an unknown elevation.
const long GROUND_ALTITUDE = -9999;

// Slant distance in meters of the last measured station. The DME readouts use it.
// GLOBAL: MAIN 0x20950f40
int g_stationDistance;

BAM16 DirectionAngle(int east, int north);

// Returns the bearing from the origin to the target and the slant distance.
//
// Original: MAIN.DLL 0x2094524d
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x2094524d
void ComputeBearing(const LATLONALT* origin, const LATLONALT* target, unsigned short* bearing, int* distance)
{
    StationOffset offset;

    *distance = MeasureStationOffset(origin, target, &offset);
    g_stationDistance = *distance;
    *bearing = DirectionAngle(offset.east, offset.north);
}

// Returns the Q17 slope from the station up to the aircraft. Slopes from 1/4 on
// are limited to 0x7fff. Only the low words of both lengths take part.
//
// Original: MAIN.DLL 0x2094528f
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x2094528f
unsigned short GetStationSlope(const LATLONALT* station, const LATLONALT* aircraft)
{
    StationOffset offset;
    unsigned distance = MeasureStationOffset(station, aircraft, &offset);

    if (g_nav1.code & VOR_GLIDE_SLOPE_DME)
        g_stationDistance = distance;

    unsigned short halfDistance = (unsigned short)(distance >> 1);
    unsigned short height = (unsigned short)(offset.up > 0 ? offset.up : 0);
    if ((height & 0x8000) || height * 2 >= halfDistance)
        return 0x7fff;
    return (unsigned short)(((unsigned)height << 16) / halfDistance);
}

// Reconstruction helper. Tests whether doubling keeps the sign of the value.
static inline int CanDouble(int value)
{
    short high = (short)(value >> 16);
    return high > -0x4000 && high < 0x4000;
}

// Scales the vector up for precision before it is converted to an angle.
//
// Original: MAIN.DLL 0x209452f1
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x209452f1
BAM16 DirectionAngle(int east, int north)
{
    if (east | north) {
        while (CanDouble(north) && CanDouble(east)) {
            north <<= 1;
            east <<= 1;
        }
    }
    return ImportTable.utilities.link->angle(east, north);
}

// Original: MAIN.DLL 0x20945372
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20945372
unsigned MeasureStationOffset(const LATLONALT* station, const LATLONALT* aircraft, StationOffset* offset)
{
    // The fractions only contribute their borrow.
    offset->north = aircraft->lat.i - station->lat.i - (aircraft->lat.f < station->lat.f);

    long altitude = station->alt.i;
    if (altitude == GROUND_ALTITUDE)
        altitude = ImportTable.global.state->ground_alt >> 8;
    offset->up = aircraft->alt.i - altitude;

    ANGL48 longitude;
    longitude.lo = (unsigned short)(aircraft->lon.lo - station->lon.lo);
    longitude.hi = aircraft->lon.hi - station->lon.hi - (aircraft->lon.lo < station->lon.lo);
    offset->east = LongitudeToMeters(&longitude, &aircraft->lat);

    __int64 square = (__int64)offset->east * offset->east + (__int64)offset->up * offset->up +
        (__int64)offset->north * offset->north;
    return ImportTable.utilities.link->squareRoot64(&square);
}
