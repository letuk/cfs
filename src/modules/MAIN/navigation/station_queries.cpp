#include "navigation.h"

// Unpacked results of the station queries. They keep the live receivers unchanged.
// GLOBAL: MAIN 0x20950ea8
VOR_INFO_STRUCTURE g_foundVor;
// GLOBAL: MAIN 0x20950f00
ADF_INFO_STRUCTURE g_foundNdb;
// GLOBAL: MAIN 0x20950f76
LATLONALT g_dmePosition;

// GLOBAL: MAIN 0x20943c5e
FieldTransfer g_foundNdbFields[4] = {
    { 3, FIELD_FIXED48, FIELD_FIXED48_TARGET, &g_foundNdb.lla },
    { 1, FIELD_WORD, FIELD_WORD_TARGET, &g_foundNdb.signal_strength },
    { 5, FIELD_BYTE, FIELD_BYTE, g_foundNdb.ident },
    { 24, FIELD_BYTE, FIELD_BYTE, g_foundNdb.name }
};

// The DME fields are not transferred and stay zero in the result.
// GLOBAL: MAIN 0x20943e1e
FieldTransfer g_foundVorFields[10] = {
    { 3, FIELD_FIXED48, FIELD_FIXED48_TARGET, &g_foundVor.lla },
    { 1, FIELD_WORD, FIELD_WORD_TARGET, &g_foundVor.signal_strength },
    { 1, FIELD_WORD, FIELD_WORD_TARGET, &g_foundVor.magvar },
    { 1, FIELD_BYTE, FIELD_BYTE, &g_foundVor.code },
    { 1, FIELD_WORD, FIELD_WORD_TARGET, &g_foundVor.range },
    { 1, FIELD_WORD, FIELD_WORD_TARGET, &g_foundVor.localizer_direction },
    { 5, FIELD_BYTE, FIELD_BYTE, g_foundVor.ident },
    { 24, FIELD_BYTE, FIELD_BYTE, g_foundVor.vor_name },
    { 8, FIELD_BYTE, FIELD_BYTE, &g_foundVor.ils_gs_lla },
    { 1, FIELD_WORD, FIELD_WORD_TARGET, &g_foundVor.ils_gs_slope }
};

// Returns the course deviation of NAV1 or NAV2 in BAM16.
//
// Original: MAIN.DLL 0x209459da
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x209459da
int GetNavDeviation(int receiver, short* deviation)
{
    if (receiver == 1)
        *deviation = g_nav1Deviation;
    else if (receiver == 2)
        *deviation = g_nav2Deviation;
    else
        return -1;
    return 0;
}

// Original: MAIN.DLL 0x20945a1b
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20945a1b
int FindVorStation(unsigned short frequency, const LATLONALT* position, VOR_INFO_STRUCTURE* info)
{
    unsigned char record[400];

    if (ImportTable.facilities.link->findVorStation(frequency, position, record)) {
        ImportTable.utilities.link->transferFields(record, g_foundVorFields, 10);
        ImportTable.api.link->memory_copy(info, &g_foundVor, sizeof(g_foundVor));
        return 0;
    }
    ImportTable.api.link->memory_set(info, 0, sizeof(g_foundVor));
    return -1;
}

// Original: MAIN.DLL 0x20945aff
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20945aff
int FindNdbStation(unsigned short frequency, unsigned short extension, const LATLONALT* position, ADF_INFO_STRUCTURE* info)
{
    unsigned char record[400];

    if (ImportTable.facilities.link->findNdbStation(frequency, PackAdfExtension(extension), position, record)) {
        ImportTable.utilities.link->transferFields(record, g_foundNdbFields, 4);
        ImportTable.api.link->memory_copy(info, &g_foundNdb, sizeof(g_foundNdb));
        return 0;
    }
    ImportTable.api.link->memory_set(info, 0, sizeof(g_foundNdb));
    return -1;
}

// Measures the distance to a DME transmitter that stands apart from the station.
// Retail takes the flags in AX, the position in ECX and GLOBAL in EDI.
//
// Original: MAIN.DLL 0x20945bf2
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20945bf2
void UpdateDmeDistance(unsigned short flags, const LLA2416* transmitter)
{
    if (flags & 1) {
        StationOffset offset;
        ImportTable.utilities.link->convertPosition24(transmitter, &g_dmePosition);
        g_stationDistance = MeasureStationOffset(&g_dmePosition, &ImportTable.global.state->plane0time.lla, &offset);
    }
}
