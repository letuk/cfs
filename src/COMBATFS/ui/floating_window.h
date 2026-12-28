#ifndef COMBATFS_FLOATING_WINDOW_H
#define COMBATFS_FLOATING_WINDOW_H

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

extern HMENU g_contextMenus;
extern HMENU g_viewContextMenu;
extern HMENU g_mouseSenseContextMenu;
extern HMENU g_windowContextMenu;
LRESULT CALLBACK FloatingWindowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

#ifdef __cplusplus
}
#endif

#endif
