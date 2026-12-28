#ifndef COMBATFS_APPLICATION_SERVICES_H
#define COMBATFS_APPLICATION_SERVICES_H

#include <windows.h>
#include <stddef.h>

#include <fs6/types.h>

#ifdef __cplusplus
extern "C" {
#endif

// Inferred names. The message loop stores the last idle-callback interval here.
extern ULONG g_applicationElapsedTime;
extern BOOL g_applicationVisible;
extern GUID g_applicationGuid;

BOOL IsApplicationVisible();
ULONG GetApplicationTimer();
ULONG GetApplicationTime();
ULONG GetApplicationDateTime(DATETIME* dateTime);
void GetApplicationWindowData(void** window, void** instance);
void* GetApplicationGuid();

#ifdef __cplusplus
}
#endif

#endif
