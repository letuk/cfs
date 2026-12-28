#include "application_state.h"
#include "events.h"
#include "ui/window_mode.h"

// Original: COMBATFS.EXE 0x00409950
// FUNCTION: COMBATFS 0x00409950
BOOL CloseApplication()
{
    g_shutdownRequested = TRUE;
    SetFullscreenMode(FALSE);
    SendMessageA(g_mainWindow, WM_CLOSE, 0, 0);
    return TRUE;
}

// Original: COMBATFS.EXE 0x00409a80
// FUNCTION: COMBATFS 0x00409a80
void SetFullscreenMode(BOOL fullscreen)
{
    if (fullscreen)
        EnterFullscreenMode();
    else
        RestoreWindowedMode();
}
