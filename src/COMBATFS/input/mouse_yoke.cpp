#include "mouse_yoke.h"
#include "application/events.h"
#include "graphics/display.h"

// Original: COMBATFS.EXE 0x0040f4f0
// FUNCTION: COMBATFS 0x0040f4f0
ULONG StartMouseYoke(MouseYokeHandler handler)
{
    if (g_mouseYokeActive) return (ULONG)-1;
    GetCursorPos(&g_mouseYokeSavedPosition);
    ShowCursor(FALSE);
    SetCursorPos(g_mouseYokeCenter.x, g_mouseYokeCenter.y);
    SetCapture(g_mainWindow);
    GetCapture();
    ClipCursor(&g_defaultWindowRect);
    g_mouseYokeActive = TRUE;
    g_mouseYokeHandler = handler;
    return 0;
}

// Original: COMBATFS.EXE 0x0040f560
// FUNCTION: COMBATFS 0x0040f560
ULONG StopMouseYoke()
{
    if (!g_mouseYokeActive) return (ULONG)-1;
    g_mouseYokeActive = FALSE;
    g_mouseYokeHandler = NULL;
    ClipCursor(NULL);
    SetCursorPos(g_mouseYokeSavedPosition.x, g_mouseYokeSavedPosition.y);
    ReleaseCapture();
    ShowCursor(TRUE);
    return 0;
}
