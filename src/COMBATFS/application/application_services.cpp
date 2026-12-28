#include "application_services.h"
#include "application_state.h"
#include "ui/window_mode.h"
#include "events.h"
#include <mmsystem.h>

// GLOBAL: COMBATFS 0x0041bfe0
GUID g_applicationGuid = {0xbb74c3c1, 0x8792, 0x11d1,
    {0xa8, 0xf9, 0x00, 0xa0, 0xc9, 0x1b, 0xbf, 0x71}};

// Original: COMBATFS.EXE 0x00409930
// FUNCTION: COMBATFS 0x00409930
BOOL IsApplicationVisible()
{
    return g_applicationVisible || g_forceCompatibilityDisplay;
}

// Original: COMBATFS.EXE 0x004099b0
// FUNCTION: COMBATFS 0x004099b0
ULONG GetApplicationTimer()
{
    return g_applicationElapsedTime;
}

// Original: COMBATFS.EXE 0x004099c0
// FUNCTION: COMBATFS 0x004099c0
ULONG GetApplicationTime()
{
    return timeGetTime();
}

// Original: COMBATFS.EXE 0x004099d0
// FUNCTION: COMBATFS 0x004099d0
ULONG GetApplicationDateTime(DATETIME* dateTime)
{
    SYSTEMTIME localTime;
    GetLocalTime(&localTime);
    dateTime->year = localTime.wYear;
    dateTime->month = localTime.wMonth;
    dateTime->day = localTime.wDay;
    dateTime->hour = localTime.wHour;
    dateTime->minute = localTime.wMinute;
    dateTime->second = localTime.wSecond;
    return 0;
}

// Original: COMBATFS.EXE 0x00409bf0
// FUNCTION: COMBATFS 0x00409bf0
void GetApplicationWindowData(void** window, void** instance)
{
    *window = g_mainWindow;
    *instance = g_instance;
}

// Original: COMBATFS.EXE 0x00409c10
// FUNCTION: COMBATFS 0x00409c10
void* GetApplicationGuid()
{
    return &g_applicationGuid;
}
