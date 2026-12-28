#ifndef COMBATFS_MAIN_WINDOW_H
#define COMBATFS_MAIN_WINDOW_H

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

// Number of system color elements replaced in full screen mode (COLOR_SCROLLBAR
// through COLOR_INFOBK).
#define SYSTEM_COLOR_COUNT 25

// System colors replaced while the application runs full screen.
extern BOOL g_systemColorsReplaced;
extern COLORREF g_savedSystemColors[SYSTEM_COLOR_COUNT];
extern COLORREF g_fullscreenSystemColors[SYSTEM_COLOR_COUNT];

extern char g_maximizedKey[];
void SaveMainWindowPlacement(HWND window);
void UpdateApplicationVisibility();
void SetFullscreenSystemColors(BOOL enable);

#ifdef __cplusplus
}
#endif

#endif
