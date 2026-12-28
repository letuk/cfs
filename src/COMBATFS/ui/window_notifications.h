#ifndef COMBATFS_WINDOW_NOTIFICATIONS_H
#define COMBATFS_WINDOW_NOTIFICATIONS_H

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

// The VC5 SDK's non-STRICT WNDENUMPROC has an unspecified argument list.
// Retain the verified two-argument callback type at the subsystem boundary.
typedef BOOL (CALLBACK *ApplicationWindowVisitor)(HWND, LPARAM);

void VisitApplicationWindows(HWND parent, ApplicationWindowVisitor callback, LPARAM parameter);
BOOL CALLBACK VisitFloatingThreadWindow(HWND window, LPARAM parameter);
BOOL CALLBACK NotifyGraphicsWindow(HWND window, LPARAM message);

#ifdef __cplusplus
}
#endif

#endif
