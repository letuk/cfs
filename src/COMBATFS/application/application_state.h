#ifndef COMBATFS_APPLICATION_STATE_H
#define COMBATFS_APPLICATION_STATE_H

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

extern HINSTANCE g_instance;
extern HMODULE g_languageModule;
extern char g_sharedText[MAX_PATH];
extern char g_profilePath[MAX_PATH];
extern char g_executableDirectory[MAX_PATH];
extern char g_applicationTitle[256];

BOOL CloseApplication();

#ifdef __cplusplus
}
#endif

#endif
