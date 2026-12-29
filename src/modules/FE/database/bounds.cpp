#include "database/database.h"

#pragma pack(push, 1)
// Coordinates of station and dynamic records. Latitudes count 2 meters.
struct Coordinate24 {
    unsigned short low;
    signed char high;
};
struct MapPoint24 {
    Coordinate24 latitude;
    Coordinate24 longitude;
};
struct MapBounds24 {
    Coordinate24 north;
    Coordinate24 south;
    Coordinate24 east;
    Coordinate24 west;
};
#pragma pack(pop)

// Reconstruction helpers.
static inline long GetLatitude24(const Coordinate24& value)
{
    return (long)value.high << 16 | value.low;
}

static inline unsigned long GetLongitude24(const Coordinate24& value)
{
    return (unsigned long)(unsigned char)value.high << 24 | (unsigned long)value.low << 8;
}

// The longitudes wrap at the date line: a value is inside if it is no farther east
// of the west edge than the east edge.
static inline bool RangesMeet(unsigned long east, unsigned long west, unsigned long otherEast, unsigned long otherWest)
{
    const unsigned long offset = west - otherWest;
    return east - otherWest < offset || otherEast - otherWest >= offset;
}

// The result is in the carry flag, so that only assembler code can use it. C code
// gets a leftover difference. No caller is known.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20732e2a
// FUNCTION: FE 0x20732e2a
int BoundsOverlap(const BOUNDBOX* a, const BOUNDBOX* b)
{
    return BoundsIntersect(a, b);
}

// EBX: a, EDI: b, the carry flag is set if they do not meet.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20732e42
// FUNCTION: FE 0x20732e42
bool BoundsIntersect(const BOUNDBOX* a, const BOUNDBOX* b)
{
    if (a->N - b->S < 0 || a->S - b->N >= 0)
        return false;
    return RangesMeet(a->E, a->W, b->E, b->W);
}

// EBX: bounds, the carry flag is set if they do not meet.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20732e6d
// FUNCTION: FE 0x20732e6d
bool Bounds24InScanBounds(const void* bounds)
{
    const MapBounds24& area = *(const MapBounds24*)bounds;
    const BOUNDBOX& scan = ImportTable.global.state->far_scan_bound;

    if ((scan.N >> 1) - GetLatitude24(area.south) < 0 || (scan.S >> 1) - GetLatitude24(area.north) >= 0)
        return false;
    return RangesMeet(scan.E, scan.W, GetLongitude24(area.east), GetLongitude24(area.west));
}

// ESI: file, the carry flag is set if it is outside.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20732ed0
// FUNCTION: FE 0x20732ed0
bool FileInScanBounds(const SceneryFile* file)
{
    return BoundsIntersect(&ImportTable.global.state->far_scan_bound, &file->bounds);
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x20732eea
// FUNCTION: FE 0x20732eea
int BoundsContain(const BOUNDBOX* bounds, const MapPoint* point)
{
    return PointInBounds(bounds, point) ? 1 : 0;
}

// ESI: bounds, EDI: point, the carry flag is set if it is outside.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20732f10
// FUNCTION: FE 0x20732f10
bool PointInBounds(const BOUNDBOX* bounds, const MapPoint* point)
{
    if (bounds->N - point->latitude < 0 || point->latitude - bounds->S < 0)
        return false;
    return bounds->E - bounds->W >= point->longitude - bounds->W;
}

// ESI: bounds, EDI: point, the carry flag is set if it is outside.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20732f2e
// FUNCTION: FE 0x20732f2e
bool Point24InBounds(const BOUNDBOX* bounds, const void* point)
{
    const MapPoint24& position = *(const MapPoint24*)point;
    const long latitude = GetLatitude24(position.latitude);

    // The northern comparison wraps at 24 bits.
    if (((bounds->N >> 1) - latitude) & 0x800000 || latitude * 2 - bounds->S < 0)
        return false;
    return bounds->E - bounds->W >= GetLongitude24(position.longitude) - bounds->W;
}
