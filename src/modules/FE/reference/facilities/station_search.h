#ifndef FE_STATION_SEARCH_H
#define FE_STATION_SEARCH_H

#include "database/database.h"
#include <string.h>

extern unsigned short g_stationFrequency;
extern StationPosition g_stationPosition;
StationPosition* DecodeStationPosition(const void* source, unsigned char range);

// Reconstruction helper for the common NDB, COM and dynamic record iterator.
// Leave state 3 active on success so the caller can advance by the record size.
enum RecordStatus { InvalidSearch, EndOfSearch, HaveRecord };

static RecordStatus ReadSectionHeader(int SceneryFile::*section, int size)
{
    for (;;) {
        if (!g_searchState) {
            if (!NextSceneryFile())
                return EndOfSearch;
            if (!FileInScanBounds(g_currentFile))
                continue;
            g_sectionOffset = g_bandPosition = g_currentFile->*section;
            if (!g_sectionOffset)
                continue;
            OpenSceneryFile();
            g_searchState = 2;
        } else if ((unsigned char)g_searchState == 2) {
            if (!ReadLatitudeBand()) {
                CloseDatabaseFile();
                g_searchState = 0;
            } else if (!SkipLatitudeBand()) {
                g_recordPosition = g_record.latitudeBand.offset + g_sectionOffset;
                g_searchState = 3;
            }
        } else if ((unsigned char)g_searchState == 3) {
            if (ReadSceneryRecord(&g_recordPosition, size))
                return HaveRecord;
            g_bandPosition += 9;
            g_searchState = 2;
        } else {
            return InvalidSearch;
        }
    }
}

// Reconstruction helper. The west edge is open and longitude wraps at 32 bits.
static inline bool InLongitudeRange(const unsigned char* lon, const BOUNDBOX& bounds)
{
    unsigned longitude = (lon[0] << 8) | (lon[1] << 16) | ((unsigned)lon[2] << 24);
    return (int)(bounds.E - longitude) >= 0 && (int)(bounds.W - longitude) < 0;
}

#endif
