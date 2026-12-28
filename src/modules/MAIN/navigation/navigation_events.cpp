#include "navigation.h"

// GLOBAL: MAIN 0x20950fa1
VOR_INFO_STRUCTURE g_nav1;
// GLOBAL: MAIN 0x20950ff9
VOR_INFO_STRUCTURE g_nav2;
// GLOBAL: MAIN 0x20951051
ADF_INFO_STRUCTURE g_adf;
// Published through GLOBAL::vor_info_ptr.
// GLOBAL: MAIN 0x20950f95
VOR_ADF_INFO g_receivers = { &g_nav1, &g_nav2, &g_adf };

// GLOBAL: MAIN 0x20950cb0
int g_searchTick;
// GLOBAL: MAIN 0x20950f8e
unsigned long g_adfFrame;
// GLOBAL: MAIN 0x20950f94
signed char g_markerTick;

void SearchStations(unsigned, unsigned);
void UpdateNavigationInstruments(unsigned, unsigned);

// Original: MAIN.DLL 0x20943ebe
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20943ebe
void InitializeNavigation()
{
    GLOBAL* state = ImportTable.global.state;

    // The scenery transfers fill the names without a terminator.
    g_nav1.ident[5] = 0;
    g_nav1.vor_name[24] = 0;
    g_nav2.ident[5] = 0;
    g_nav2.vor_name[24] = 0;
    g_adf.ident[5] = 0;
    g_adf.name[24] = 0;
    ImportTable.events.link->add(CHAIN_1_HZ, SearchStations);
    ImportTable.events.link->add(CHAIN_6_HZ, UpdateNavigationInstruments);
    state->vor_info_ptr = &g_receivers;
    state->dme1_update = 1;
}

// Original: MAIN.DLL 0x20943f58
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20943f58
void ShutdownNavigation()
{
    ImportTable.events.link->remove(CHAIN_1_HZ, SearchStations);
    ImportTable.events.link->remove(CHAIN_6_HZ, UpdateNavigationInstruments);
}

// Repeats the station searches every other second when they were requested or
// when the aircraft has left the searched area.
//
// Original: MAIN.DLL 0x20943fb1
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20943fb1
void SearchStations(unsigned, unsigned)
{
    GLOBAL* state = ImportTable.global.state;

    ++g_searchTick;
    if (g_searchTick & 1)
        return;
    if (state->database_reinterrogate & 2) {
        state->database_reinterrogate &= ~2;
        SearchCommunicationStation();
        SearchAdfStation();
        SearchVorStations();
        UpdateMagneticVariation();
        SearchMarkerBeacons();
        UpdateTimeZone(0, state->zulu_day);
    }
    if (state->get_vor & 2)
        SearchVorStations();
    if (state->get_adf & 2)
        SearchAdfStation();
    if (state->get_magvar)
        UpdateMagneticVariation();
    if (state->get_com)
        SearchCommunicationStation();
    CheckSearchArea(&g_comArea);
    CheckSearchArea(&g_adfArea);
    CheckSearchArea(&g_vorArea);
    CheckSearchArea(&g_markerArea);
    CheckSearchArea(&g_magvarArea);
    CheckSearchArea(&g_timeZoneArea);
}

// Original: MAIN.DLL 0x20944094
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20944094
void UpdateNavigationInstruments(unsigned, unsigned)
{
    GLOBAL* state = ImportTable.global.state;

    UpdateNav1();
    UpdateNav2();
    if (state->frame_count != g_adfFrame) {
        g_adfFrame = state->frame_count;
        UpdateAdfNeedle();
    }
    // The marker beacons run once a second.
    if (--g_markerTick < 0) {
        g_markerTick = 5;
        UpdateMarkerBeacons();
    }
}
