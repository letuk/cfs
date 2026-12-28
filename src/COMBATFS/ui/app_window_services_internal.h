#ifndef COMBATFS_APP_WINDOW_SERVICES_INTERNAL_H
#define COMBATFS_APP_WINDOW_SERVICES_INTERNAL_H

#include "app_window_internal.h"
#include "graphics/palette_conversion.h"
#include "app_window_backing.h"

#ifdef __cplusplus
extern "C" {
#endif

// App window input routing (app_window_input.cpp).
LRESULT RouteAppWindowInput(HWND window, UINT message, WPARAM wParam, LPARAM lParam,
    POINT* point, AWIND* applicationWindow, AppWindowData* data); // 0x00407670

// Help request position and context of the mouse rectangle under the pointer.
extern POINT g_mouseSenseHelpPoint;
extern DWORD g_mouseSenseHelpContext;

typedef struct MOUSERECT MOUSERECT;
extern MOUSERECT* g_capturedMouseRectangle;
void* DispatchMouseSenseInput(void* record, void* context);
int CountMouseRectangleGroup(MOUSERECT* rectangles);

// Context menus shown by TrackAppWindowContextMenu.
enum
{
    APP_WINDOW_MENU_WINDOW = 0,
    APP_WINDOW_MENU_MOUSE_SENSE = 1
};
void TrackAppWindowContextMenu(AWIND* window, POINT* point, int menu);

#ifdef __cplusplus
}
#endif

#endif
