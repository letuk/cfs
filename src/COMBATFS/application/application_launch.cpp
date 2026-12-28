#include "application_launch.h"
#include "command_line.h"
#include "events.h"
#include "memory/memory.h"

// Original: COMBATFS.EXE 0x00402750
// FUNCTION: COMBATFS 0x00402750
void SendApplicationLaunchRequest(HWND window)
{
    ApplicationLaunchRequest* request;
    COPYDATASTRUCT data = {0x10000000, 0, NULL};
    AllocateMemory(1, sizeof(ApplicationLaunchRequest), (void**)&request, TRUE);
    request->operation = 1;
    // Retail sets this flag when parsing STN fails, including a missing option.
    if (ReadCommandLineString("STN", request->situation, MAX_PATH) != 0)
        request->situationMissing = TRUE;
    data.cbData = sizeof(ApplicationLaunchRequest);
    data.lpData = request;
    SendMessageA(window, WM_COPYDATA, 0, (LPARAM)&data);
    FreeMemory((void**)&request);
}

// Original: COMBATFS.EXE 0x004044d0
// FUNCTION: COMBATFS 0x004044d0
void ReceiveApplicationLaunchRequest(HWND, const COPYDATASTRUCT* data)
{
    // The main window procedure routes dwData=0x10000000 here. This helper
    // checks only the operation; it borrows the synchronous COPYDATA storage.
    const ApplicationLaunchRequest* request = (const ApplicationLaunchRequest*)data->lpData;
    if (request->operation == 1) {
        SetForegroundWindow(g_mainWindow);
        DispatchApplicationEvent(0x20014, (LPARAM)data);
    }
}
