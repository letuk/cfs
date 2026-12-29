#include "module/assembler.h"
#include "facilities/station_search.h"

#pragma pack(push, 1)
// Record of the communication section: an area and its data. Coordinates are the
// upper 16 bits of the position, latitudes in units of 512 meters.
struct ComArea {
    unsigned char type; // 4 or 5
    short north;
    short south;
    unsigned short east;
    unsigned short west;
    short size; // of the data behind this header
};
#pragma pack(pop)
typedef char CheckComArea[sizeof(ComArea) == 0x0b ? 1 : -1];

// Record type NextComArea searches for.
// GLOBAL: FE 0x20740a41
unsigned char g_comAreaType;

static void ReadComArea(void* buffer, int size);
static void SkipComArea();
static bool ComAreaInScanBounds();

// Reads size bytes behind the header in g_record, the file position is still there.
// ECX holds the size.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20735e09
// FUNCTION: FE 0x20735e09
static void ReadComArea(void* buffer, int size)
{
    g_recordOffset += sizeof(ComArea);
    ImportTable.api.link->file_read_abort(g_databaseFile, buffer, size, &g_bytesRead);
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x20735e4b
// FUNCTION: FE 0x20735e4b
static void SkipComArea()
{
    g_recordPosition += ((const ComArea&)g_record).size + (int)sizeof(ComArea);
}

// Retail returns the negated result in the carry flag.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20735e5c
// FUNCTION: FE 0x20735e5c
static bool ComAreaInScanBounds()
{
    const ComArea& area = (const ComArea&)g_record;
    const BOUNDBOX& bounds = ImportTable.global.state->far_scan_bound;

    return (area.south << 9) - bounds.N < 0 && (area.north << 9) - bounds.S >= 0 &&
        (int)((unsigned)area.west << 16) - (int)bounds.E < 0 &&
        (int)((unsigned)area.east << 16) - (int)bounds.W >= 0;
}

// Reads the data of the next communication area in the scan bounds. Mode 0 starts a
// search and mode 1 continues it, any other mode continues with the second record
// type. If the buffer is too small the result is -1 and required receives the size.
// In mode 1 of GLOBAL::fe_mode the same area is returned again then.
//
// Retail forgets to pass the buffer when it is too small: it reads the data to the
// address in the caller's EDI and returns with shifted registers. No caller is known.
//
// Retail is hand-written assembly.
// Original: FE.DLL 0x20735eac
// FUNCTION: FE 0x20735eac
int NextComArea(unsigned short mode, void* buffer, unsigned capacity, unsigned* required)
{
    const ComArea& area = (const ComArea&)g_record;
    int result = 0;

    EnterCriticalSection(&g_databaseLock);
    g_comAreaType = mode <= 1 ? 4 : 5;
    if (!mode)
        BeginSearch();
    for (;;) {
        if (ReadSectionHeader(&SceneryFile::comSection, sizeof(ComArea)) != HaveRecord) {
            g_searchState = 99;
            break;
        }
        g_recordOffset = g_recordPosition;
        if (area.type != g_comAreaType || !ComAreaInScanBounds()) {
            SkipComArea();
        } else if (capacity < (unsigned short)area.size) {
            ReadComArea(buffer, capacity);
            if (!(ImportTable.global.state->fe_mode & 1))
                SkipComArea();
            *required = (unsigned short)area.size;
            CloseDatabaseFile();
            result = -1;
            break;
        } else {
            SkipComArea();
            ReadComArea(buffer, area.size);
            CloseDatabaseFile();
            result = 1;
            break;
        }
    }
    LeaveCriticalSection(&g_databaseLock);
    return result;
}
