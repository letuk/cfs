#ifndef COMBATFS_APPLICATION_PLATFORM_INTERNAL_H
#define COMBATFS_APPLICATION_PLATFORM_INTERNAL_H

#include <windows.h>
#include "ui/floating_window.h"
#include "ui/dialog_window.h"

#ifdef __cplusplus
extern "C" {
#endif

// Window procedures registered by InitializeApplicationPlatform.
LRESULT CALLBACK ApplicationWindowProcedure(HWND, UINT, WPARAM, LPARAM); // 0x00402ab0
LRESULT CALLBACK ChildWindowProcedure(HWND, UINT, WPARAM, LPARAM);       // 0x00404770

#ifdef __cplusplus
}
#endif

#endif
