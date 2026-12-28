#include "application_language.h"
#include "application_state.h"
#include "resources/resources.h"
#include <stdio.h>
#include <string.h>

// Original: COMBATFS.EXE 0x004027f0
// FUNCTION: COMBATFS 0x004027f0
BOOL LoadApplicationLanguage()
{
    if (g_languageModule)
        FreeLibrary(g_languageModule);
    strcpy(g_sharedText, g_executableDirectory);
    GetPrivateProfileStringA("LANGUAGE", "DLL", g_defaultLanguageFile,
        g_sharedText + strlen(g_sharedText), MAX_PATH - strlen(g_sharedText),
        g_profilePath);
    g_languageModule = LoadLibraryA(g_sharedText);
    if (!g_languageModule) {
        DWORD error = GetLastError();
        sprintf(g_languageErrorText,
            "Couldn't Load Language Resource DLL\nError%s\nError Code: 0x%X (%d)\nProgram is aborting!",
            g_sharedText, error, error);
        MessageBoxA(NULL, g_languageErrorText, "ERROR - FS5WTEST.EXE", MB_ICONHAND);
        return FALSE;
    }
    LoadResourceString(3, g_applicationTitle, sizeof(g_applicationTitle));
    return TRUE;
}
