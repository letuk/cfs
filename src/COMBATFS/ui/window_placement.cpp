#include "main_window.h"
#include "window_mode.h"
#include "graphics/display.h"
#include "application/application_state.h"

// Stores the restored window rectangle and maximized state of a visible
// desktop window in the [MAIN] profile section.
// Original: COMBATFS.EXE 0x004028e0
// FUNCTION: COMBATFS 0x004028e0
void SaveMainWindowPlacement(HWND window)
{
    if (!g_fullscreenMode && !g_forceCompatibilityDisplay && IsWindowVisible(window)) {
        WINDOWPLACEMENT placement;
        placement.length = sizeof(placement);
        GetWindowPlacement(window, &placement);
        wsprintfA(g_sharedText, "%d,%d,%d,%d", placement.rcNormalPosition.left,
            placement.rcNormalPosition.top, placement.rcNormalPosition.right,
            placement.rcNormalPosition.bottom);
        WritePrivateProfileStringA("MAIN", "Location", g_sharedText, g_profilePath);
        if (placement.flags & WPF_RESTORETOMAXIMIZED)
            WritePrivateProfileStringA("MAIN", g_maximizedKey, "1", g_profilePath);
        else
            WritePrivateProfileStringA("MAIN", g_maximizedKey, "0", g_profilePath);
    }
}
