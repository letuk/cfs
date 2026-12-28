#ifndef COMBATFS_APPLICATION_TIMER_H
#define COMBATFS_APPLICATION_TIMER_H
#include <windows.h>
#include <mmsystem.h>

#ifdef __cplusplus
extern "C" {
#endif

// Inferred private callback and record names. App window input routing
// passes a window message together with its window and image position to the
// mouse rectangle handlers, and copies it here for auto-repeated presses. The
// timer only reposts the message fields.
typedef void (*ApplicationTimerHandler)();
typedef struct AWIND AWIND;
typedef struct AppWindowData AppWindowData;
typedef struct AppWindowInput AppWindowInput;
struct AppWindowInput
{
    HWND window;
    UINT message;
    WPARAM wParam;
    LPARAM lParam;
    AWIND* applicationWindow;
    AppWindowData* data;
    POINT point;
};
typedef char VerifyAppWindowInput[sizeof(AppWindowInput) == 32 ? 1 : -1];
extern LONG g_applicationTimerTicks;
extern ApplicationTimerHandler g_applicationTimerHandler;
extern AppWindowInput g_repeatedInputMessage;
extern ULONG g_inputRepeatDelay;
extern ULONG g_inputRepeatInterval;
extern ULONG g_inputRepeatCountdown;

void CALLBACK ApplicationTimerCallback(UINT timer, UINT message, DWORD user, DWORD first, DWORD second);
void RegisterTimer(void* timer, ULONG interval);

#ifdef __cplusplus
}
#endif

#endif
