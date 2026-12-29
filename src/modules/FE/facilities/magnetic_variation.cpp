#include "module/assembler.h"
#include "database/database.h"

struct VariationHeader {
    unsigned short columns;
    unsigned short rows;
    int priority;
};

// GLOBAL: FE 0x20740137
unsigned short g_latitudeDivisor = 0x989d;

// GLOBAL: FE 0x20740a15
int g_variationPriority;

// GLOBAL: FE 0x20740a19
short g_variation;

static unsigned ReadVariationSample();

// Retail is hand-written assembly.
// Original: FE.DLL 0x20735269
// FUNCTION: FE 0x20735269
int GetMagneticVariation(const LATLONALT* position)
{
    EnterCriticalSection(&g_databaseLock);
    g_searchPosition = position;
    g_variationPriority = 0;
    g_variation = 0;
    BeginSearch();
    while (NextSceneryFile()) {
        g_recordOffset = g_currentFile->variationSection;
        if (!g_recordOffset)
            continue;
        OpenSceneryFile();
        FS6API* api = ImportTable.api.link;
        api->file_position_set_abort(g_databaseFile, g_recordOffset, POSITION_BEGINNING);
        VariationHeader* header = (VariationHeader*)&g_record;
        api->file_read_abort(g_databaseFile, header, sizeof(*header), &g_bytesRead);
        if (header->priority >= g_variationPriority) {
            g_variationPriority = header->priority;
            g_variation = (short)ReadVariationSample();
        }
        CloseDatabaseFile();
    }
    int result = g_variation;
    LeaveCriticalSection(&g_databaseLock);
    return result;
}

// DX:AX arithmetic wraps at 32 bits. Retail's DIV faults if the quotient
// exceeds 16 bits, which happens within 200 m of the north pole. The exception
// filter of COMBATFS.EXE then continues with the largest quotient. The sample replaces the column count in the record buffer.
// Retail is hand-written assembly.
// Original: FE.DLL 0x2073538b
// FUNCTION: FE 0x2073538b
static unsigned ReadVariationSample()
{
    VariationHeader* header = (VariationHeader*)&g_record;
    unsigned latitude = (g_searchPosition->lat.i + 0x989d56u) << 7;
    unsigned fraction = latitude / g_latitudeDivisor;
    if (fraction > 0xffff)
        fraction = 0xffff;
    unsigned row = (fraction * (unsigned short)(header->rows - 1) + 0x8000) >> 16;
    unsigned column = ((g_searchPosition->lon.hi >> 16) * header->columns + 0x8000) >> 16;
    if ((short)column >= (short)header->columns)
        column = 0;
    g_recordOffset += sizeof(*header) + 2 * (column * header->rows + row);
    ImportTable.api.link->file_position_set_abort(g_databaseFile, g_recordOffset, POSITION_BEGINNING);
    ImportTable.api.link->file_read_abort(g_databaseFile, header, 2, &g_bytesRead);
    return header->columns;
}
