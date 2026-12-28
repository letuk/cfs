#include "display.h"
#include "application/application_state.h"
#include "ui/main_window.h"
#include "ui/window_mode.h"

// Reconstructed names for state shared by the display and window subsystems.
// GLOBAL: COMBATFS 0x0041c618
int g_displayWidth = 640;

// GLOBAL: COMBATFS 0x0041c61c
int g_displayHeight = 480;

// GLOBAL: COMBATFS 0x0041c620
int g_displayBits = 16;

// Original: COMBATFS.EXE 0x00403d80
// FUNCTION: COMBATFS 0x00403d80
DWORD DisplaySettingsThread(void* parameter)
{
    DEVMODEA* mode = (DEVMODEA*)parameter;
    LONG status = ChangeDisplaySettingsA(mode, CDS_FULLSCREEN);
    if (status == DISP_CHANGE_RESTART && mode) {
        mode->dmFields = DM_PELSWIDTH | DM_PELSHEIGHT;
        ChangeDisplaySettingsA(mode, CDS_FULLSCREEN);
    }
    // The fallback result does not replace the first result in the original.
    return status;
}

// Original: COMBATFS.EXE 0x00403dc0
// FUNCTION: COMBATFS 0x00403dc0
DWORD ChangeApplicationDisplaySettings(DEVMODEA* mode, DWORD flags)
{
    DWORD status = (DWORD)-1;
    // The second stack argument is present in the retail ABI but unused.
    if (!g_directDraw || (g_displayCapabilities & 4)) {
        if (g_directDraw && (g_displayCapabilities & 4) && mode)
            mode->dmFields &= ~DM_BITSPERPEL;
        DWORD threadId;
        HANDLE thread = CreateThread(NULL, 0, DisplaySettingsThread, mode, 0, &threadId);
        if (thread) {
            WaitForSingleObject(thread, INFINITE);
            GetExitCodeThread(thread, &status);
            CloseHandle(thread);
        }
    }
    return status;
}

// Reapplies full screen mode after a dialog or display change and refreshes
// the visibility state.
// Original: COMBATFS.EXE 0x00403e40
// FUNCTION: COMBATFS 0x00403e40
void RefreshApplicationDisplay()
{
    if (g_fullscreenMode == 1)
        EnterFullscreenMode();
    UpdateApplicationVisibility();
}

// Original: COMBATFS.EXE 0x00403e60
// FUNCTION: COMBATFS 0x00403e60
void RestoreApplicationDisplay()
{
    UpdateApplicationVisibility();
}

// Original: COMBATFS.EXE 0x00403e70
// FUNCTION: COMBATFS 0x00403e70
void ApplyFullscreenDisplaySettings()
{
    if (!g_directDraw || (g_displayCapabilities & 4)) {
        DEVMODEA mode;
        mode.dmSize = sizeof(mode);
        mode.dmFields = DM_BITSPERPEL | DM_PELSWIDTH | DM_PELSHEIGHT;
        if (g_fullscreenMode == 2) {
            mode.dmPelsWidth = 640;
            mode.dmPelsHeight = 480;
            mode.dmBitsPerPel = 16;
        }
        else {
            mode.dmPelsWidth = g_displayWidth;
            mode.dmPelsHeight = g_displayHeight;
            mode.dmBitsPerPel = g_displayBits;
        }
        ++g_displayChangeDepth;
        ChangeApplicationDisplaySettings(&mode, CDS_FULLSCREEN);
        --g_displayChangeDepth;
    }
}

// Original: COMBATFS.EXE 0x00403f00
// FUNCTION: COMBATFS 0x00403f00
void RestoreDesktopDisplaySettings()
{
    if (!g_directDraw || (g_displayCapabilities & 4)) {
        ++g_displayChangeDepth;
        ChangeApplicationDisplaySettings(NULL, CDS_FULLSCREEN);
        --g_displayChangeDepth;
    }
}

// Original: COMBATFS.EXE 0x00404540
// FUNCTION: COMBATFS 0x00404540
void ComputeDefaultWindowRect()
{
    HDC screen = GetDC(NULL);
    int width = 640;
    int height = 480;
    int screenWidth = GetDeviceCaps(screen, HORZRES);
    int screenHeight = GetDeviceCaps(screen, VERTRES);
    if (screenWidth <= 640) {
        WritePrivateProfileStringA("MAIN", g_maximizedKey, "1", g_profilePath);
        width = screenWidth * 3 / 4;
        height = screenHeight * 3 / 4;
    }
    g_defaultWindowRect.left = (screenWidth - width) / 2;
    g_defaultWindowRect.top = (screenHeight - height) / 2;
    g_defaultWindowRect.right = width + g_defaultWindowRect.left;
    g_defaultWindowRect.bottom = height + g_defaultWindowRect.top;
    AdjustWindowRect(&g_defaultWindowRect, WS_OVERLAPPEDWINDOW, TRUE);
    ReleaseDC(NULL, screen);
}
