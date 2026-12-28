#ifndef COMBATFS_APPLICATION_LANGUAGE_H
#define COMBATFS_APPLICATION_LANGUAGE_H

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

extern char g_defaultLanguageFile[MAX_PATH];
extern char g_languageErrorText[256];
BOOL LoadApplicationLanguage();
void InitializeConfigurationLanguage();

#ifdef __cplusplus
}
#endif

#endif
