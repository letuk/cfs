#include "logbook/logbook.h"
#include <fs6/app_window.h>
#include <fs6/view_block.h>

// GLOBAL: MAIN 0x2094eea0
unsigned char g_dayTicks = 0x40;
// GLOBAL: MAIN 0x2094eea1
unsigned char g_instrumentTicks = 0x40;
// GLOBAL: MAIN 0x2094eea2
unsigned char g_nightTicks = 0x40;
// GLOBAL: MAIN 0x2094eea3
AWIND** g_logbookWindows;
// GLOBAL: MAIN 0x2094eea7
int g_logbookWindowCount;

// GLOBAL: MAIN 0x2094eeb6
unsigned char g_logbookLoaded;
// GLOBAL: MAIN 0x2094eeb7
unsigned g_logbookEntryOffset;
// GLOBAL: MAIN 0x2094eebb
unsigned long g_logbookSize;
// GLOBAL: MAIN 0x2094eebf
AFILE* g_logbookHandle;
// GLOBAL: MAIN 0x2094eec3
void* g_logbookBuffer;
// GLOBAL: MAIN 0x2094eec7
char g_logbookDirectory[260];
// GLOBAL: MAIN 0x2094efcb
char g_logbookFilename[260];
// GLOBAL: MAIN 0x2094f0cf
char g_logbookPath[260];
// GLOBAL: MAIN 0x2094f1d3
unsigned long g_logbookBytes;
// GLOBAL: MAIN 0x2094f1d7
unsigned g_logbookModule;

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x2093fa40
// FUNCTION: MAIN 0x2093fa40
void UpdateFlightTime(void)
{
    GLOBAL* state = ImportTable.global.state;
    ImportTable.windows.link->listWindows(&g_logbookWindows, &g_logbookWindowCount, WINDOW_TYPE_VIEW);
    if (state->logflag) {
        unsigned long flags;
        int i;
        int instrument;

        if (state->time_of_day_master & 4) {
            g_nightTicks += 0x20;
            if (!g_nightTicks) {
                ++state->logbook_time_night;
                g_nightTicks = 0x40;
            }
        } else {
            g_dayTicks += 0x20;
            if (!g_dayTicks) {
                g_dayTicks = 0x40;
                ++state->logbook_time_day;
            }
        }

        flags = 0;
        for (i = 0; i != g_logbookWindowCount; ++i) {
            AWIND* window = g_logbookWindows[i];
            if (window->viewblock->view_type == VIEW_TYPE_NORMAL)
                flags |= window->window_flags;
        }

        instrument = !(flags & 0x80000000);
        if (!instrument) {
            short altitude;

            CLOUDS_DEF* clouds = &state->average_clouds;
            altitude = (short)state->plane0time.alt.i;
            if ((clouds->low_cloud_top || clouds->low_cloud_bot) &&
                altitude <= clouds->low_cloud_top && altitude > clouds->low_cloud_bot)
                instrument = 1;
            else if ((clouds->up_cloud_top || clouds->up_cloud_bot) &&
                     altitude <= clouds->up_cloud_top && altitude > clouds->up_cloud_bot)
                instrument = 1;
        }
        if (instrument) {
            g_instrumentTicks += 0x20;
            if (!g_instrumentTicks) {
                g_instrumentTicks = 0x40;
                ++state->logbook_time_instrument;
            }
        }
    }
    ImportTable.api.link->memory_free((void**)&g_logbookWindows);
}

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x2093fb90
// FUNCTION: MAIN 0x2093fb90
void ReadLogbookFile(char* filename, LogbookLine** lines, unsigned* count)
{
    char* text;
    unsigned offset;
    unsigned remaining;
    char current;
    int lineBytes;

    if (g_logbookLoaded)
        return;

    g_logbookModule = 3;
    g_logbookEntryOffset = (unsigned)-1;
    ImportTable.api.link->resource_string_get(0x9002, g_logbookDirectory, 259);
    ImportTable.api.link->file_path_make(g_logbookPath, NULL, g_logbookDirectory, filename);
    if (ImportTable.api.link->file_open(&g_logbookHandle, g_logbookPath, TYPE_LOG, OPEN_READ))
        return;
    ImportTable.api.link->file_size_get(g_logbookHandle, &g_logbookSize);
    if (ImportTable.api.link->memory_alloc(1, g_logbookSize, &g_logbookBuffer, 0))
        return;
    g_logbookLoaded = 1;
    if (ImportTable.api.link->file_read(g_logbookHandle, g_logbookBuffer, g_logbookSize, &g_logbookBytes))
        return;
    ImportTable.api.link->file_close(g_logbookHandle);

    text = (char*)g_logbookBuffer;
    offset = 0;
    do {
        ++offset;
    } while (text[offset - 1] != '\r' && offset < 30);
    offset += 3;

    remaining = g_logbookSize - offset;
    do {
        current = text[offset++];
        --remaining;
    } while (remaining && current != '\r');
    // The second scan tests CX after LOOPNE.
    if (!(unsigned short)remaining)
        return;
    offset += 3;
    g_logbookEntryOffset = offset;
    *lines = (LogbookLine*)(text + offset);
    lineBytes = g_logbookSize - offset - sizeof(LogbookLine);
    *count = lineBytes < 0 ? 0 : lineBytes / sizeof(LogbookLine);
}
