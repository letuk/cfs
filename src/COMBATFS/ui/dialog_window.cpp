#include "dialog_registry.h"
#include "dialog_window.h"
#include "app_window_services_internal.h"
#include "graphics/palette_state.h"
#include "memory/memory.h"
#include <imm.h>


// Window procedure of 3D dialog controls: an app window image embedded in a
// dialog whose mouse rectangles take keyboard focus.
// Original: COMBATFS.EXE 0x00406390
// FUNCTION: COMBATFS 0x00406390
LRESULT CALLBACK Dialog3DWindowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    AWIND* applicationWindow = (AWIND*)GetWindowLongA(window, GWL_USERDATA);
    // The control receives its AWIND in WM_USER + 103. Only messages for a
    // bound control may use data. With no binding VC5 reloads the unused
    // local from the lParam slot at 0x004063b2. The setup case reads the
    // AWIND from lParam separately and obtains its own api_data.
    AppWindowData* data;
    if (applicationWindow)
        data = (AppWindowData*)applicationWindow->api_data;
    POINT point;
    RECT rectangle;
    switch (message) {
    case WM_DESTROY:
        if (applicationWindow) {
            if (applicationWindow->offscreen.image) {
                DeleteObject(data->bitmap);
                DeleteDC(data->dc);
                applicationWindow->offscreen.image = NULL;
            }
            if (applicationWindow->offscreen.rowtbl)
                FreeMemory((void**)&applicationWindow->offscreen.rowtbl);
        }
        break;
    case WM_SETFOCUS:
        if (data->mouseRectangles.count)
            g_dialogWindowHasFocus = TRUE;
        ImmAssociateContext(window, NULL);
        break;
    case WM_KILLFOCUS:
        g_dialogWindowHasFocus = FALSE;
        break;
    case WM_GETDLGCODE:
        return DLGC_WANTARROWS | DLGC_WANTCHARS;
    case WM_KEYDOWN:
        point.x = wParam;
        point.y = 0x7ffe;
        RouteAppWindowInput(window, WM_USER + 104, 0, 0, &point, applicationWindow, data);
        return 0;
    case WM_CHAR:
        return 0;
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
    case WM_MBUTTONDOWN:
        if (!g_dialogWindowHasFocus && data->mouseRectangles.count) {
            SetFocus(window);
            break;
        }
        // Fall through: subsequent button presses use normal input routing.
    case WM_MOUSEMOVE:
    case WM_LBUTTONUP:
    case WM_LBUTTONDBLCLK:
    case WM_RBUTTONUP:
    case WM_RBUTTONDBLCLK:
    case WM_MBUTTONUP:
    case WM_MBUTTONDBLCLK:
        // Retail uses unsigned packed coordinates here, unlike screen hit tests.
        point.x = LOWORD(lParam);
        point.y = HIWORD(lParam);
        return RouteAppWindowInput(window, message, wParam, lParam, &point, applicationWindow, data);
    case WM_PAINT:
    case WM_USER + 102:
        {
            HGDIOBJ previousBitmap = SelectObject(data->dc, data->bitmap);
            if (g_dialogWindowHasFocus) {
                SetRect(&rectangle, 0, 0, applicationWindow->blit_size.x, applicationWindow->blit_size.y);
                FrameRect(data->dc, &rectangle, (HBRUSH)GetStockObject(BLACK_BRUSH));
                ++rectangle.top;
                --rectangle.bottom;
                ++rectangle.left;
                --rectangle.right;
                FrameRect(data->dc, &rectangle, (HBRUSH)GetStockObject(BLACK_BRUSH));
                ++rectangle.top;
                --rectangle.bottom;
                ++rectangle.left;
                --rectangle.right;
                FrameRect(data->dc, &rectangle, (HBRUSH)GetStockObject(BLACK_BRUSH));
            }
            data->windowDC = GetDC(window);
            HPALETTE previousPalette = SelectPalette(data->windowDC, g_systemPalette, TRUE);
            RealizePalette(data->windowDC);
            GetClientRect(data->child, &rectangle);
            if (GetDeviceCaps(data->windowDC, RASTERCAPS) & RC_PALETTE)
                DrawPaletteWindowBitmap(applicationWindow, data->windowDC, 0, 0,
                    rectangle.right, rectangle.bottom, data->dc, 0, 0, rectangle.right, rectangle.bottom);
            else
                BitBlt(data->windowDC, 0, 0, rectangle.right, rectangle.bottom, data->dc, 0, 0, SRCCOPY);
            SelectPalette(data->windowDC, previousPalette, TRUE);
            ReleaseDC(window, data->windowDC);
            SelectObject(data->dc, previousBitmap);
        }
        break;
    case WM_USER + 103:
        if (!applicationWindow) {
            AWIND* initialWindow = (AWIND*)lParam;
            AppWindowData* initialData = (AppWindowData*)initialWindow->api_data;
            SetWindowLongA(window, GWL_USERDATA, (LONG)initialWindow);
            initialWindow->window_flags |= 0x88020000;
            initialWindow->offscreen_num = 0;
            initialWindow->min.x = 0;
            initialWindow->max.x = 0;
            initialWindow->min.y = 0;
            initialWindow->max.y = 0;
            initialData->windowDC = GetDC(window);
            initialData->dc = CreateCompatibleDC(initialData->windowDC);
            ResizeAppWindowBacking(initialWindow, FALSE);
            ReleaseDC(window, initialData->windowDC);
            SetBkMode(initialData->dc, TRANSPARENT);
        }
        break;
    }
    return DefWindowProcA(window, message, wParam, lParam);
}
