#include "application_busy.h"
#include "events.h"

// GLOBAL: COMBATFS 0x0041c9dc
int g_applicationBusyDepth;

// Original: COMBATFS.EXE 0x00409b50
// FUNCTION: COMBATFS 0x00409b50
void SetApplicationBusy(BOOL busy)
{
    if (busy) ++g_applicationBusyDepth;
    else --g_applicationBusyDepth;
    HCURSOR cursor;
    if (g_applicationBusyDepth > 0) {
        g_applicationBusy = TRUE;
        g_cursorIdleDelay = -1;
        SuspendApplicationIdle();
        cursor = LoadCursorA(NULL, IDC_WAIT);
        ShowCursor(TRUE);
    } else {
        g_applicationBusy = FALSE;
        g_cursorIdleDelay = 100;
        ShowCursor(FALSE);
        cursor = LoadCursorA(NULL, IDC_ARROW);
        ResumeApplicationIdle();
    }
    if (!SelectHardwareCursor(NULL, 0, HTCLIENT)) SetCursor(cursor);
}
