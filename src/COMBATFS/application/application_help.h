#ifndef COMBATFS_APPLICATION_HELP_H
#define COMBATFS_APPLICATION_HELP_H

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

extern const char* g_applicationHelpFile;
BOOL ShowApplicationHelp(HWND window, const char* file, UINT command, DWORD data);
void CALLBACK ApplicationStartupHelp(LPHELPINFO info);

#ifdef __cplusplus
}
#endif

#endif
