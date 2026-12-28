#ifndef COMBATFS_EVENTS_H
#define COMBATFS_EVENTS_H

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

// Reconstructed names for the C callback interface stored at 0x0041c8f4.
// Dispatch pushes two 32-bit arguments; the callback cleans both from the stack.
typedef DWORD (*ApplicationEventHandler)(DWORD event, LPARAM parameter);

extern ApplicationEventHandler g_applicationEventHandler;
extern HWND g_mainWindow;
extern BOOL g_shutdownRequested;
extern BOOL g_idleSuspended;

DWORD DispatchApplicationEvent(DWORD event, LPARAM parameter);
void SuspendApplicationIdle();
void ResumeApplicationIdle();
int PostApplicationCommand(WPARAM command, LPARAM parameter);
int SendApplicationCommand(WPARAM command, LPARAM parameter);
BOOL PostExitCommand();

#ifdef __cplusplus
}
#endif

#endif
