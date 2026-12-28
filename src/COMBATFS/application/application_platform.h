#ifndef COMBATFS_APPLICATION_PLATFORM_H
#define COMBATFS_APPLICATION_PLATFORM_H

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

extern char g_applicationHelpPath[MAX_PATH];
BOOL InitializeApplicationPlatform(HINSTANCE instance);
void ApplicationNotification(DWORD value);

#ifdef __cplusplus
}

// Reconstruction-only typed wrapper for the error-code callers of 0x00408cd0.
inline void ReportApplicationError(UINT error)
{
    ApplicationNotification(error);
}
#endif

#endif
