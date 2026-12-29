#include "reference/module/import_thunks.h"
#include "reference/facilities/station_search.h"

#pragma pack(push, 1)
struct NdbRecord {
    unsigned char type;
    unsigned short frequency;
    unsigned char extension;
    unsigned char position[8];
    unsigned char range;
    char identification[29];
};

struct NdbResult {
    unsigned char position[18];
    short signal;
    char identification[29];
};
#pragma pack(pop)

// Retail: 0x2074096e
unsigned short g_stationFrequency;
// Retail: 0x20740970
unsigned char g_ndbExtension;
// Retail: 0x207409c8
StationPosition g_stationPosition;
// Retail: 0x207409e0
NdbResult g_ndbResult;

void ConsiderNdbStation();

// Retail is hand-written assembly. Only the signal is cleared on a miss.
// Original: FE.DLL 0x20734250
int FindNdbStation(unsigned short frequency, unsigned char extension, const LATLONALT* position, void* record)
{
    EnterCriticalSection(&g_databaseLock);
    g_stationFrequency = frequency;
    g_ndbExtension = extension;
    g_searchPosition = position;
    BeginSearch();
    SetSearchBounds(g_searchPosition, 0x4c830, &ImportTable.global.state->far_scan_bound);
    g_ndbResult.signal = 0;

    RecordStatus status;
    while ((status = ReadSectionHeader(&SceneryFile::ndbSection, sizeof(NdbRecord))) == HaveRecord) {
        const NdbRecord& station = (const NdbRecord&)g_record;
        g_recordPosition += sizeof(station);
        if (g_stationFrequency == station.frequency && g_ndbExtension == station.extension &&
            Point24InBounds(&ImportTable.global.state->far_scan_bound, station.position))
            ConsiderNdbStation();
    }
    int result = 0;
    if (status == EndOfSearch) {
        // The last two characters of the name do not reach the caller.
        memcpy(record, &g_ndbResult, sizeof(g_ndbResult) - 2);
        result = g_ndbResult.signal;
    }
    LeaveCriticalSection(&g_databaseLock);
    return result;
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x20734401
void ConsiderNdbStation()
{
    const NdbRecord& station = (const NdbRecord&)g_record;
    StationPosition* point = DecodeStationPosition(station.position, station.range);
    unsigned signal = GetStationSignal(point, 4, false);
    if (signal >= 0x11a && (short)signal > g_ndbResult.signal) {
        g_ndbResult.signal = (short)signal;
        memcpy(g_ndbResult.position, &g_stationPosition, sizeof(g_ndbResult.position));
        memcpy(g_ndbResult.identification, station.identification, sizeof(station.identification));
    }
}

// Retail is hand-written assembly. ESI points at the source, BL holds the
// range and ESI returns the packed position without LATLONALT padding.
// Original: FE.DLL 0x20734456
StationPosition* DecodeStationPosition(const void* source, unsigned char range)
{
    LATLONALT position;
    g_stationPosition.range = range;
    ImportTable.utilities.link->convertPosition24(source, &position);
    g_stationPosition.latitudeFraction = position.lat.f;
    g_stationPosition.latitude = position.lat.i;
    g_stationPosition.longitudeFraction = position.lon.lo;
    g_stationPosition.longitude = position.lon.hi;
    g_stationPosition.altitudeFraction = position.alt.f;
    g_stationPosition.altitude = position.alt.i;
    return &g_stationPosition;
}
