#ifndef COMBATFS_INSTALLATION_MEDIA_H
#define COMBATFS_INSTALLATION_MEDIA_H

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

extern char g_installedToDirectory[256];
extern char g_installedFromDirectory[256];
BOOL IsInstallationMedia(char driveLetter);
char* GetInstalledToDirectory();
char* GetInstalledFromDirectory();

#ifdef __cplusplus
}
#endif

#endif
