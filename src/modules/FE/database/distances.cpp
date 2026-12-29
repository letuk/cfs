#include "database/database.h"

// Meters per unit of a station range.
// GLOBAL: FE 0x20740135
unsigned short g_rangeUnit = 0x800;

// ESI holds the station.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20732fa1
// FUNCTION: FE 0x20732fa1
int GetStationSignal(const StationPosition* station, unsigned short exclusionFlag, bool vor)
{
    const LATLONALT* position = g_searchPosition;

    if (IsStationExcluded(exclusionFlag, station))
        return 0;

    unsigned __int64 difference = ((unsigned __int64)position->lon.hi << 16 | position->lon.lo) -
        ((unsigned __int64)station->longitude << 16 | station->longitudeFraction);
    ANGL48 longitude;
    longitude.lo = (unsigned short)difference;
    longitude.hi = (unsigned long)(difference >> 16);
    SIF48 east;
    ImportTable.utilities.link->longitudeToMeters(&longitude, &position->lat, &east);

    const unsigned long limit = (unsigned long)(unsigned short)(vor ? station->range << 1 : station->range) * g_rangeUnit;
    if ((unsigned long)(east.i < 0 ? -east.i : east.i) >= limit)
        return 0;

    // The distance is computed with 16 bits in units of 256 meters.
    const int distance = (unsigned short)ImportTable.utilities.link->vectorLength(
        (short)((position->lat.i >> 8) - (station->latitude >> 8)), (short)(east.i >> 8));
    StationOffset* offset = vor ? &g_vorOffset : &g_stationOffset;
    offset->distance = distance << 8;
    offset->height = position->alt.i - station->altitude;

    // Retail divides by zero as well if the station is closer than 256 meters.
    unsigned signal = (int)((unsigned long)station->range * g_rangeUnit) / distance;
    if (signal > 0x7fff)
        signal = 0x7fff;
    return signal;
}

// Distance of the object in g_record from the center of the far scan bounds:
// kilometers up to 100, then steps of 10 kilometers, at most 255. The result is
// returned in AL.
// Retail is hand-written assembly.
// Original: FE.DLL 0x207330f3
// FUNCTION: FE 0x207330f3
unsigned char GetObjectDistance()
{
    const BOUNDBOX& bounds = ImportTable.global.state->far_scan_bound;
    const MapPoint& object = *(const MapPoint*)g_record.data;
    struct {
        SIF48 latitude;
        ANGL48 longitude;
    } center;

    center.latitude.f = 0;
    center.latitude.i = (bounds.N + bounds.S) >> 1;
    unsigned __int64 east = bounds.E;
    if (bounds.E < bounds.W)
        east += (unsigned __int64)1 << 32;
    center.longitude.lo = 0;
    center.longitude.hi = (unsigned long)((east + bounds.W) >> 1);

    const long north = object.latitude - center.latitude.i;
    ANGL48 longitude;
    longitude.lo = 0;
    longitude.hi = object.longitude - center.longitude.hi;
    SIF48 width;
    ImportTable.utilities.link->longitudeToMeters(&longitude, &center.latitude, &width);

    const __int64 square = (__int64)north * north + (__int64)width.i * width.i;
    unsigned distance = ImportTable.utilities.link->squareRoot64(&square) / 1000;
    if (distance > 100) {
        distance = (distance - 100) / 10;
        if (distance > 155)
            distance = 155;
        distance += 100;
    }
    return (unsigned char)distance;
}
