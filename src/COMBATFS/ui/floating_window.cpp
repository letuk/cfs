#include "floating_window.h"
#include "app_window_internal.h"
#include "application/events.h"
#include "graphics/graphics_initialization.h"
#include "graphics/palette_state.h"

// Menu resource 0x66 and its three popup submenus. Reconstructed names: the
// first popup is selected for WINDOW_TYPE_VIEW, the second for mouse sense
// rectangles.
// GLOBAL: COMBATFS 0x0041c9b4
HMENU g_contextMenus = NULL;
// GLOBAL: COMBATFS 0x0041c9b8
HMENU g_viewContextMenu = NULL;
// GLOBAL: COMBATFS 0x0041c9bc
HMENU g_mouseSenseContextMenu = NULL;
// GLOBAL: COMBATFS 0x0041c9c0
HMENU g_windowContextMenu = NULL;

// Original: COMBATFS.EXE 0x00405d60
// FUNCTION: COMBATFS 0x00405d60
LRESULT CALLBACK FloatingWindowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    AWIND* applicationWindow = (AWIND*)GetWindowLongA(window, GWL_USERDATA);
    AppWindowData* data = NULL;
    LONG style = GetWindowLongA(window, GWL_STYLE);
    LONG extendedStyle = GetWindowLongA(window, GWL_EXSTYLE);
    if (applicationWindow)
        data = (AppWindowData*)applicationWindow->api_data;

    RECT rectangle;
    switch (message) {
    case WM_CREATE:
        SetWindowLongA(window, GWL_USERDATA, (LONG)((CREATESTRUCTA*)lParam)->lpCreateParams);
        break;
    case WM_SIZE:
        if (GetParent(data->child) == window) {
            GetClientRect(window, &rectangle);
            MoveWindow(data->child, 0, 0, rectangle.right, rectangle.bottom, TRUE);
            GetWindowRect(window, &rectangle);
            applicationWindow->undoc_pix.size_x = rectangle.right - rectangle.left;
            applicationWindow->undoc_pix.size_y = rectangle.bottom - rectangle.top;
            SendMessageA(data->child, WM_SIZE, 0, 0);
        }
        break;
    case WM_MOVE:
        if (GetParent(data->child) == window) {
            GetWindowRect(window, &rectangle);
            applicationWindow->undoc_pix.x = rectangle.left;
            applicationWindow->undoc_pix.y = rectangle.top;
            SendMessageA(data->child, WM_MOVE, 0, 0);
        }
        break;
    case WM_ACTIVATE:
        PostMessageA(g_mainWindow, WM_USER + 110, LOWORD(wParam), (LPARAM)window);
        DispatchApplicationEvent(0x20007, (LPARAM)applicationWindow);
        return 0;
    case WM_CLOSE:
        DispatchApplicationEvent(0x20010, (LPARAM)applicationWindow);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_MOUSEACTIVATE:
        DefWindowProcA(window, WM_NCACTIVATE, TRUE, 0);
        return MA_NOACTIVATE;
    case WM_NCHITTEST:
        {
            LRESULT hit = DefWindowProcA(window, message, wParam, lParam);
            // The mask is verified; its original flag names are not recovered.
            switch (hit) {
            case HTTOPLEFT:
                if (!(applicationWindow->window_flags & 0x80400)) {
                    if (applicationWindow->min.x == applicationWindow->max.x &&
                        applicationWindow->min.y == applicationWindow->max.y &&
                        applicationWindow->min.x && applicationWindow->min.y)
                        return HTBORDER;
                    if (applicationWindow->min.x == applicationWindow->max.x && applicationWindow->min.x)
                        return HTTOP;
                    if (applicationWindow->min.y == applicationWindow->max.y && applicationWindow->min.y)
                        return HTLEFT;
                }
                break;
            case HTTOPRIGHT:
                if (!(applicationWindow->window_flags & 0x80400)) {
                    if (applicationWindow->min.x == applicationWindow->max.x &&
                        applicationWindow->min.y == applicationWindow->max.y &&
                        applicationWindow->min.x && applicationWindow->min.y)
                        return HTBORDER;
                    if (applicationWindow->min.x == applicationWindow->max.x && applicationWindow->min.x)
                        return HTTOP;
                    if (applicationWindow->min.y == applicationWindow->max.y && applicationWindow->min.y)
                        return HTRIGHT;
                }
                break;
            case HTBOTTOMLEFT:
                if (!(applicationWindow->window_flags & 0x80400)) {
                    if (applicationWindow->min.x == applicationWindow->max.x &&
                        applicationWindow->min.y == applicationWindow->max.y &&
                        applicationWindow->min.x && applicationWindow->min.y)
                        return HTBORDER;
                    if (applicationWindow->min.x == applicationWindow->max.x && applicationWindow->min.x)
                        return HTBOTTOM;
                    if (applicationWindow->min.y == applicationWindow->max.y && applicationWindow->min.y)
                        return HTLEFT;
                }
                break;
            case HTBOTTOMRIGHT:
                if (!(applicationWindow->window_flags & 0x80400)) {
                    if (applicationWindow->min.x == applicationWindow->max.x &&
                        applicationWindow->min.y == applicationWindow->max.y &&
                        applicationWindow->min.x && applicationWindow->min.y)
                        return HTBORDER;
                    if (applicationWindow->min.x == applicationWindow->max.x && applicationWindow->min.x)
                        return HTBOTTOM;
                    if (applicationWindow->min.y == applicationWindow->max.y && applicationWindow->min.y)
                        return HTRIGHT;
                }
                break;
            case HTTOP:
            case HTBOTTOM:
                if (!(applicationWindow->window_flags & 0x80400) &&
                    applicationWindow->min.y == applicationWindow->max.y && applicationWindow->min.y)
                    return HTBORDER;
                break;
            case HTLEFT:
            case HTRIGHT:
                if (!(applicationWindow->window_flags & 0x80400) &&
                    applicationWindow->min.x == applicationWindow->max.x && applicationWindow->min.x)
                    return HTBORDER;
                break;
            case HTCLIENT:
                return HTCAPTION;
            }
            return hit;
        }
    case WM_NCACTIVATE:
        DefWindowProcA(window, WM_NCACTIVATE, g_graphicsWindowState, 0);
        return 1;
    case WM_NCRBUTTONDOWN:
        if (wParam == HTCAPTION) {
            if (applicationWindow->window_type == WINDOW_TYPE_VIEW)
                TrackPopupMenu(g_viewContextMenu, 0, MAKEPOINTS(lParam).x, MAKEPOINTS(lParam).y,
                    0, data->child, NULL);
            else
                TrackPopupMenu(g_windowContextMenu, 0, MAKEPOINTS(lParam).x, MAKEPOINTS(lParam).y,
                    0, data->child, NULL);
        }
        // Fall through: a context-menu operation shares palette redraw handling.
    case WM_PALETTECHANGED:
        if (g_paletteMode.dimmed)
            RedrawWindow(window, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN);
        break;
    case WM_ENTERSIZEMOVE:
    case WM_EXITSIZEMOVE:
        SendMessageA(data->child, message, wParam, lParam);
        break;
    case WM_USER + 103:
        if (applicationWindow->min.x == applicationWindow->max.x &&
            applicationWindow->min.y == applicationWindow->max.y &&
            applicationWindow->min.x && applicationWindow->min.y) {
            if (!(applicationWindow->window_flags & 0x80400) && !(extendedStyle & WS_EX_CLIENTEDGE)) {
                SetWindowLongA(window, GWL_STYLE, style & ~WS_SIZEBOX);
                extendedStyle |= WS_EX_CLIENTEDGE;
                SetWindowLongA(window, GWL_EXSTYLE, extendedStyle);
            } else if ((applicationWindow->window_flags & 0x80400) && (extendedStyle & WS_EX_CLIENTEDGE)) {
                SetWindowLongA(window, GWL_STYLE, style | WS_SIZEBOX);
                extendedStyle &= ~WS_EX_CLIENTEDGE;
                SetWindowLongA(window, GWL_EXSTYLE, extendedStyle);
            }
        }
        if (applicationWindow->window_flags & 0x80000000)
            ShowWindow(window, SW_SHOW);
        else
            ShowWindow(window, SW_HIDE);
        UpdateWindow(window);
        break;
    case WM_USER + 108:
    case WM_USER + 109:
        SendMessageA(data->child, message, wParam, lParam);
        break;
    }
    return DefWindowProcA(window, message, wParam, lParam);
}
