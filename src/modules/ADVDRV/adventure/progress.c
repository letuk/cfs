#include "adventure/progress.h"
#include "adventure/program.h"
#include "module/imports.h"

#define IDS_LOADING 0xf436
#define IDS_STOPPING 0xf437

int UpdateProgress(unsigned value, unsigned data);

// GLOBAL: ADVDRV 0x2061ba70
ProgressMessage* g_progress = NULL;

// The simulator shuts down or the flight ends.
// GLOBAL: ADVDRV 0x2061ba74
int g_progressDisabled = FALSE;

// Shows for some seconds that an adventure begins or ends.
// Original: ADVDRV.DLL 0x20617dd0
// FUNCTION: ADVDRV 0x20617dd0
void ShowProgress(int loading)
{
    if (g_type != TYPE_CHALLENGE && !g_progressDisabled) {
        HideProgress();
        g_progressSeconds = loading ? 4 : 2;
        ImportTable.utility.link->showProgress(&g_progress, 2, (char*)(loading ? IDS_LOADING : IDS_STOPPING),
            g_header.title, 0, 0, 0, 0);
        ImportTable.events.link->add(CHAIN_1_HZ, UpdateProgress);
    }
}

// Original: ADVDRV.DLL 0x20617e40
// FUNCTION: ADVDRV 0x20617e40
void HideProgress(void)
{
    if (g_progress) {
        ImportTable.utility.link->closeProgress(&g_progress);
        ImportTable.events.link->remove(CHAIN_1_HZ, UpdateProgress);
        g_progress = NULL;
        g_progressSeconds = 0;
    }
}

// Original: ADVDRV.DLL 0x20617e80
// FUNCTION: ADVDRV 0x20617e80
int UpdateProgress(unsigned value, unsigned data)
{
    if (!g_progressSeconds) {
        ImportTable.utility.link->closeProgress(&g_progress);
        ImportTable.events.link->remove(CHAIN_1_HZ, UpdateProgress);
        return 0;
    }
    --g_progressSeconds;
    return 0;
}
