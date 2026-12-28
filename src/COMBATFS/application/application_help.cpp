#include "application_help.h"
#include "graphics/display.h"
#include "events.h"

// GLOBAL: COMBATFS 0x0041b024
const char* g_applicationHelpFile = "help\\cfs.hlp";

// Original: COMBATFS.EXE 0x00401b00
// FUNCTION: COMBATFS 0x00401b00
void CALLBACK ApplicationStartupHelp(LPHELPINFO info)
{
    ShowApplicationHelp((HWND)info->hItemHandle, g_applicationHelpFile,
                        HELP_CONTEXTPOPUP, info->dwContextId);
}

// Original: COMBATFS.EXE 0x00404500
// FUNCTION: COMBATFS 0x00404500
BOOL ShowApplicationHelp(HWND window, const char* file, UINT command, DWORD data)
{
    if (g_fullscreenMode)
        SendMessageA(g_mainWindow, WM_COMMAND, 0x1501, 0);
    return WinHelpA(window, file, command, data);
}
