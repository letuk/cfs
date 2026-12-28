#ifndef COMBATFS_APPLICATION_LOOP_H
#define COMBATFS_APPLICATION_LOOP_H
#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*ApplicationFrameHandler)();
extern ApplicationFrameHandler g_applicationFrameHandler;
extern ULONG g_applicationPreviousFrameTime;
extern BOOL g_applicationResetFrameTime;
extern BOOL g_cursorAutoHideEnabled;
BOOL TranslateApplicationAccelerator(HWND window, MSG* message);
int RunApplicationLoop();

#ifdef __cplusplus
}
#endif

#endif
