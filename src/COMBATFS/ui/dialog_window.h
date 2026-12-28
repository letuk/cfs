#ifndef COMBATFS_DIALOG_WINDOW_H
#define COMBATFS_DIALOG_WINDOW_H

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

extern BOOL g_dialogWindowHasFocus;
LRESULT CALLBACK Dialog3DWindowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

#ifdef __cplusplus
}
#endif

#endif
