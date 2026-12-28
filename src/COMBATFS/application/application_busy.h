#ifndef COMBATFS_APPLICATION_BUSY_H
#define COMBATFS_APPLICATION_BUSY_H
#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

// Inferred names from nesting, idle suppression, and cursor selection.
extern int g_applicationBusyDepth;
extern BOOL g_applicationBusy;
extern int g_cursorIdleDelay;
void SetApplicationBusy(BOOL busy);
BOOL SelectHardwareCursor(HWND window, WPARAM source, LPARAM hitTest);

#ifdef __cplusplus
}
#endif

#endif
