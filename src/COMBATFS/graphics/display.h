#ifndef COMBATFS_DISPLAY_H
#define COMBATFS_DISPLAY_H

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct IDirectDraw IDirectDraw;
extern IDirectDraw* g_directDraw;
extern DWORD g_displayCapabilities;
extern int g_displayWidth;
extern int g_displayHeight;
extern int g_displayBits;
extern int g_fullscreenMode;
extern int g_displayChangeDepth;
extern RECT g_defaultWindowRect;

DWORD DisplaySettingsThread(void* parameter);
DWORD ChangeApplicationDisplaySettings(DEVMODEA* mode, DWORD flags);
void ApplyFullscreenDisplaySettings();
void RestoreDesktopDisplaySettings();
void ComputeDefaultWindowRect();
void RefreshApplicationDisplay();
void RestoreApplicationDisplay();

#ifdef __cplusplus
}
#endif

#endif
