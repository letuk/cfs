#include "module/assembler.h"
#include "station_search.h"

#pragma pack(push, 1)
struct ComHeader {
    unsigned char type;
    unsigned short frequency;
    unsigned char latitude[3];
    unsigned char longitude[3];
    unsigned char range;
    unsigned short size;
};
#pragma pack(pop)

// GLOBAL: FE 0x20740a11
unsigned g_comSignal;

void ConsiderComStation();

// Reconstruction helper. The full station at 0x20740b46 shares the record
// buffer with the 12-byte headers. A miss still returns this address.
static inline void* ComResult()
{
    return &g_record.data[0x57];
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x207344c9
// FUNCTION: FE 0x207344c9
int FindComStation(unsigned short frequency, const LATLONALT* position, void** record)
{
    EnterCriticalSection(&g_databaseLock);
    g_stationFrequency = frequency;
    g_searchPosition = position;
    BeginSearch();
    SetSearchBounds(g_searchPosition, 0x4c830, &ImportTable.global.state->far_scan_bound);
    g_comSignal = 0;

    RecordStatus status;
    while ((status = ReadSectionHeader(&SceneryFile::comStationSection, sizeof(ComHeader))) == HaveRecord) {
        const ComHeader& station = (const ComHeader&)g_record;
        g_recordOffset = g_recordPosition;
        g_recordPosition += station.size;
        if (station.frequency == g_stationFrequency &&
            InLongitudeRange(station.longitude, ImportTable.global.state->far_scan_bound))
            ConsiderComStation();
    }
    int result = 0;
    if (status == EndOfSearch) {
        *record = ComResult();
        result = g_comSignal;
    }
    LeaveCriticalSection(&g_databaseLock);
    return result;
}

// Retail is hand-written assembly. The converter reads the range and the
// low size byte as altitude immediately following the two coordinates.
// Original: FE.DLL 0x2073468f
// FUNCTION: FE 0x2073468f
void ConsiderComStation()
{
    const ComHeader& station = (const ComHeader&)g_record;
    StationPosition* point = DecodeStationPosition(station.latitude, station.range);
    unsigned signal = GetStationSignal(point, 8, false);
    if (signal >= 0x11a && signal > g_comSignal) {
        g_comSignal = signal;
        ImportTable.api.link->file_position_set_abort(g_databaseFile, g_recordOffset, POSITION_BEGINNING);
        ImportTable.api.link->file_read_abort(g_databaseFile, ComResult(), station.size, &g_bytesRead);
    }
}
