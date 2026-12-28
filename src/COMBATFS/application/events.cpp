#include "events.h"

// Original: COMBATFS.EXE 0x00401ab0
// FUNCTION: COMBATFS 0x00401ab0
void SuspendApplicationIdle()
{
    g_idleSuspended = TRUE;
}

// Original: COMBATFS.EXE 0x00401ac0
// FUNCTION: COMBATFS 0x00401ac0
void ResumeApplicationIdle()
{
    DispatchApplicationEvent(0x20013, 0);
    g_idleSuspended = FALSE;
}

// Original: COMBATFS.EXE 0x00401ae0
// FUNCTION: COMBATFS 0x00401ae0
DWORD DispatchApplicationEvent(DWORD event, LPARAM parameter)
{
    DWORD result = 0;
    if (g_applicationEventHandler)
        result = g_applicationEventHandler(event, parameter);
    return result;
}

// Original: COMBATFS.EXE 0x00409980
// FUNCTION: COMBATFS 0x00409980
BOOL PostExitCommand()
{
    g_shutdownRequested = TRUE;
    PostMessage(g_mainWindow, WM_COMMAND, 0x110a, 0);
    return TRUE;
}

// Original: COMBATFS.EXE 0x00409a20
// FUNCTION: COMBATFS 0x00409a20
int PostApplicationCommand(WPARAM command, LPARAM parameter)
{
    PostMessage(g_mainWindow, WM_COMMAND, command, parameter);
    return 0;
}

// Original: COMBATFS.EXE 0x00409a50
// FUNCTION: COMBATFS 0x00409a50
int SendApplicationCommand(WPARAM command, LPARAM parameter)
{
    SendMessage(g_mainWindow, WM_COMMAND, command, parameter);
    return 0;
}
