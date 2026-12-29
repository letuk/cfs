#include "database/database.h"

// GLOBAL: FE 0x20740a25
unsigned short g_exclusionFlag;

// GLOBAL: FE 0x20740a27
MapPoint g_exclusionPoint;

// GLOBAL: FE 0x20740a2f
BOUNDBOX g_exclusionBounds;

// Reconstruction helper for the common tail at 0x207354b6. Retail starts
// at the base of the current file array, skipping the whole current area.
static bool ExcludedByEarlierArea(unsigned short flag, long latitude, unsigned long longitude)
{
    g_exclusionPoint.latitude = latitude;
    g_exclusionPoint.longitude = longitude;
    g_exclusionFlag = flag;
    for (SceneryArea* area = g_currentArea; area > g_areas; ) {
        --area;
        for (unsigned i = area->fileCount; i; --i) {
            SceneryFile* file = &area->files[i - 1];
            if (file->exclusionFlags & g_exclusionFlag) {
                g_exclusionBounds = file->exclusionBounds;
                if (PointInBounds(&g_exclusionBounds, &g_exclusionPoint))
                    return true;
            }
        }
    }
    return false;
}

// AX flag, EDI point, carry set on exclusion.
// Retail is hand-written assembly.
// Original: FE.DLL 0x207354a7
// FUNCTION: FE 0x207354a7
bool IsPointExcluded(unsigned short flag, const MapPoint* point)
{
    return ExcludedByEarlierArea(flag, point->latitude, point->longitude);
}

// AX flag, EDI packed station, carry set on exclusion.
// Retail is hand-written assembly.
// Original: FE.DLL 0x207354af
// FUNCTION: FE 0x207354af
bool IsStationExcluded(unsigned short flag, const StationPosition* station)
{
    return ExcludedByEarlierArea(flag, station->latitude, station->longitude);
}

// BL type, carry set on exclusion.
// Retail is hand-written assembly.
// Original: FE.DLL 0x2073555b
// FUNCTION: FE 0x2073555b
bool IsObjectExcluded(unsigned char type)
{
    const MapPoint* point = (const MapPoint*)g_record.data;
    for (unsigned i = 0; i < g_exclusionCount; ++i) {
        const ObjectExclusion* entry = &g_exclusions[i];
        if (point->latitude != entry->position.latitude ||
            point->longitude != entry->position.longitude || type < 4 || type > 12)
            continue;
        int group = (type - 4) / 3;
        if (entry->flags & (1 << group)) {
            int header;
            if ((unsigned char)GetObjectSize(&header) == entry->ids[group])
                return true;
            // GetObjectSize leaves BL normalized even after a failed comparison.
            type = 4 + (g_record.type - 4) % 3;
        }
    }
    return false;
}
