#ifndef COMBATFS_APPLICATION_STARTUP_H
#define COMBATFS_APPLICATION_STARTUP_H

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*ApplicationStartupHandler)();
typedef void (*ApplicationDetailHandler)(int level);
extern ApplicationStartupHandler g_applicationStartupHandler;
extern ApplicationDetailHandler g_applicationDetailHandler;
extern BOOL g_configurationLanguageInitialized;
extern UINT g_applicationTimerPeriod;
extern UINT g_applicationTimerId;

BOOL InitializeApplicationRuntime();

#ifdef __cplusplus
}
#endif

#endif
