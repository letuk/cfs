#include "module/assembler.h"
#include "station_search.h"

#pragma pack(push, 1)
struct DynamicHeader {
    unsigned char type;
    unsigned char size;
    union {
        struct {
            unsigned short low;
            signed char high;
            unsigned char longitude[3];
        } point;
        unsigned char bounds[12];
    };
};
#pragma pack(pop)

// Retail is hand-written assembly. EAX is left over from CloseDatabaseFile.
// Original: FE.DLL 0x2073474d
// FUNCTION: FE 0x2073474d
void ResetSearches(unsigned short recordsOnly)
{
    EnterCriticalSection(&g_databaseLock);
    if (!recordsOnly) {
        g_scanState = 99;
        ReleaseGrid();
    } else {
        g_searchState = 99;
    }
    CloseDatabaseFile();
    LeaveCriticalSection(&g_databaseLock);
}

// Reconstruction helper. The point test excludes the west and south edges.
static bool DynamicRecordInBounds(const DynamicHeader& header)
{
    if (header.type >= 100)
        return Bounds24InScanBounds(header.bounds);

    const BOUNDBOX& bounds = ImportTable.global.state->far_scan_bound;
    if (!InLongitudeRange(header.point.longitude, bounds))
        return false;
    int latitude = (header.point.high * 65536 + header.point.low) * 2;
    return (int)((unsigned)bounds.N - latitude) >= 0 && (int)((unsigned)bounds.S - latitude) < 0;
}

// Retail is hand-written assembly. Modes 2 and 3 change the world set
// filter without disturbing the current iterator or either output.
// Original: FE.DLL 0x207347c9
// FUNCTION: FE 0x207347c9
int NextSceneryRecord(unsigned short next, void** record, int* size)
{
    EnterCriticalSection(&g_databaseLock);
    int result = 0;
    if (next <= 1) {
        if (!next)
            BeginSearch();
        while (ReadSectionHeader(&SceneryFile::recordSection, sizeof(DynamicHeader)) == HaveRecord) {
            const DynamicHeader& header = (const DynamicHeader&)g_record;
            g_recordOffset = g_recordPosition;
            g_recordPosition += header.size;
            if (!DynamicRecordInBounds(header))
                continue;
            ImportTable.api.link->file_position_set_abort(g_databaseFile, g_recordOffset, POSITION_BEGINNING);
            ImportTable.api.link->file_read_abort(g_databaseFile, &g_record, header.size, &g_bytesRead);
            *record = &g_record;
            *size = g_bytesRead;
            result = 1;
            break;
        }
        if (!result)
            g_searchState = 99;
    } else if (next == 2 || next == 3) {
        g_loadAllWorldSets = next == 2;
        result = 1;
    }
    LeaveCriticalSection(&g_databaseLock);
    return result;
}
