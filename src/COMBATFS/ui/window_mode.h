#ifndef COMBATFS_WINDOW_MODE_H
#define COMBATFS_WINDOW_MODE_H

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

// Inferred state names; shared accesses and original addresses are verified.
extern HMENU g_mainMenu;
extern BOOL g_menuDisabled;
extern int g_applicationMode;
extern BOOL g_forceCompatibilityDisplay;
extern BOOL g_fullscreenMenuHidden;
extern LONG g_savedWindowStyle;
extern BOOL g_windowLayoutPending;
extern BOOL g_graphicsTransitionPending;
extern unsigned g_displayGeneration;
extern BOOL g_windowWasMaximized;
extern RECT g_savedWindowRect;

void EnterFullscreenMode();
void RestoreWindowedMode();
void SetFullscreenMode(BOOL fullscreen);
void SetHardwarePresentationActive(BOOL active);
ULONG SetDefaultApplicationSize();

#ifdef __cplusplus
}
#endif

#endif
