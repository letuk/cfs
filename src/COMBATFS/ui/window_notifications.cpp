#include "ui/window_classes.h"
#include "window_notifications.h"
#include "graphics/display.h"
#include <string.h>

// Reconstructed stack context. Both fields and offsets are verified at the
// enumerator's call site and in its callback; this is a Win32 callback ABI.
struct WindowVisitContext
{
    ApplicationWindowVisitor callback;
    LPARAM parameter;
};

// Original: COMBATFS.EXE 0x00408550
// FUNCTION: COMBATFS 0x00408550
void VisitApplicationWindows(HWND parent, ApplicationWindowVisitor callback, LPARAM parameter)
{
    if (parent && IsWindow(parent)) {
        EnumChildWindows(parent, (WNDENUMPROC)callback, parameter);
        WindowVisitContext context = {callback, parameter};
        EnumThreadWindows(GetCurrentThreadId(), (WNDENUMPROC)VisitFloatingThreadWindow, (LPARAM)&context);
    }
}

// Original: COMBATFS.EXE 0x004085b0
// FUNCTION: COMBATFS 0x004085b0
BOOL CALLBACK VisitFloatingThreadWindow(HWND window, LPARAM parameter)
{
    char className[256];
    GetClassNameA(window, className, 255);
    if (strcmpi(className, g_floatingWindowClass) == 0) {
        WindowVisitContext* context = (WindowVisitContext*)parameter;
        context->callback(window, context->parameter);
    }
    return TRUE;
}

// Original: COMBATFS.EXE 0x00415600
// FUNCTION: COMBATFS 0x00415600
BOOL CALLBACK NotifyGraphicsWindow(HWND window, LPARAM message)
{
    if (message == 0x46c)
        PostMessageA(window, message, 0, (LPARAM)g_directDraw);
    else
        SendMessageA(window, message, 0, (LPARAM)g_directDraw);
    return TRUE;
}
