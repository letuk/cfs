#include "app_window_internal.h"
#include "application/application_platform_internal.h"
#include "graphics/display.h"
#include "application/events.h"
#include "graphics/graphics_overlay.h"
#include "graphics/graphics_release.h"
#include "window_mode.h"
#include "app_window_backing.h"
#include "app_window_services_internal.h"
#include "application/application_busy.h"
#include "application/application_help.h"
#include "application/application_state.h"
#include "floating_window.h"
#include "graphics/graphics_adapters.h"
#include "graphics/graphics_clipping.h"
#include "graphics/graphics_initialization.h"
#include "graphics/graphics_surfaces.h"
#include "dialog_window.h"
#include "main_window.h"
#include "memory/memory.h"
#include "modules/modules.h"
#include "graphics/palette_conversion.h"
#include "graphics/palette_state.h"
#include "memory/record_array.h"
#include <commctrl.h>
#include <string.h>

// Stores the client area of an app window in screen coordinates, relative to
// the main window in full screen mode, and creates its presentation clipper.
// Original: COMBATFS.EXE 0x00404610
// FUNCTION: COMBATFS 0x00404610
void UpdateAppWindowScreenRect(AWIND* window)
{
    AppWindowData* data = (AppWindowData*)window->api_data;
    RECT client;
    GetClientRect(data->child, &client);
    data->overlayGeneration = g_windowOverlayGeneration;
    if (g_directDraw && !data->clipper) {
        g_directDraw->CreateClipper(0, &data->clipper, NULL);
        data->clipper->SetHWnd(0, data->child);
    }
    if (g_fullscreenMode) {
        RECT mainWindow;
        GetWindowRect(g_mainWindow, &mainWindow);
        data->screenRect = client;
        ClientToScreen(data->child, (POINT*)&data->screenRect.left);
        ClientToScreen(data->child, (POINT*)&data->screenRect.right);
        OffsetRect(&data->screenRect, -mainWindow.left, -mainWindow.top);
    } else {
        data->screenRect = client;
        ClientToScreen(data->child, (POINT*)&data->screenRect.left);
        ClientToScreen(data->child, (POINT*)&data->screenRect.right);
    }
}

// Releases the presentation clipper of an app window, detaching it from the
// primary surface first.
// Original: COMBATFS.EXE 0x00404720
// FUNCTION: COMBATFS 0x00404720
void ReleaseAppWindowClipper(AWIND* window)
{
    AppWindowData* data = (AppWindowData*)window->api_data;
    if (data->clipper) {
        if (g_attachedClipper == data->clipper) {
            g_primarySurface->SetClipper(NULL);
            g_attachedClipper = NULL;
        }
        data->clipper->Release();
        data->clipper = NULL;
    }
}

// Set while an app window is moved or sized interactively.
// GLOBAL: COMBATFS 0x0041c9c4
BOOL g_appWindowSizeMoveActive = FALSE;
// Rectangle that keeps receiving input while a button drag or auto-repeat
// is in progress.
// GLOBAL: COMBATFS 0x0041c9c8
MOUSERECT* g_capturedMouseRectangle = NULL;
// Nesting depth of WM_USER+103 docking updates; suppresses unit box updates
// and size-move tracking from the moves they cause.
// GLOBAL: COMBATFS 0x0041c9cc
int g_appWindowDockingDepth = 0;

// GLOBAL: COMBATFS 0x0041c9d0
BOOL g_dialogWindowHasFocus = FALSE;
// Guards FitFixedWindowToView against the size messages it causes.
// GLOBAL: COMBATFS 0x0041c9d4
BOOL g_fittingFixedWindow = FALSE;

// Private messages of app windows.
enum
{
    WM_APP_WINDOW_UPDATE = WM_USER + 102,
    WM_APP_WINDOW_DOCK = WM_USER + 103,
    WM_APP_WINDOW_HELP = WM_USER + 106,
    WM_APP_WINDOW_RESIZE = WM_USER + 108,
    WM_APP_WINDOW_IMAGE_CHANGED = WM_USER + 109
};

// Window context menu commands (menu resource 0x66).
enum
{
    ID_WINDOW_VIEW_MODE_0 = 0x100,
    ID_WINDOW_VIEW_MODE_1 = 0x101,
    ID_WINDOW_VIEW_MODE_2 = 0x102,
    ID_WINDOW_VIEW_MODE_4 = 0x103,
    ID_WINDOW_VIEW_OPTION_0 = 0x105,
    ID_WINDOW_VIEW_OPTION_1 = 0x106,
    ID_WINDOW_MAXIMIZE = 0x200,
    ID_WINDOW_UNDOCK = 0x201,
    ID_WINDOW_CLOSE = 0x202,
    ID_WINDOW_MENU_BAR = 0x300,
    ID_WINDOW_OPTIONS = 0x400,
    ID_WINDOW_HELP = 0x500
};

// Application events raised by app windows; names are inferred.
enum
{
    EVENT_WINDOW_VIEW_MODE_0 = 0x20008,
    EVENT_WINDOW_VIEW_MODE_1 = 0x20009,
    EVENT_WINDOW_VIEW_MODE_2 = 0x2000a,
    EVENT_WINDOW_VIEW_MODE_4 = 0x2000b,
    EVENT_WINDOW_VIEW_OPTION_0 = 0x2000d,
    EVENT_WINDOW_MAXIMIZE = 0x2000e,
    EVENT_WINDOW_UNDOCK = 0x2000f,
    EVENT_WINDOW_CLOSE = 0x20010,
    EVENT_WINDOW_VIEW_OPTION_1 = 0x20015,
    EVENT_SIZE_MOVE_BEGIN = 0x2001d,
    EVENT_SIZE_MOVE_END = 0x2001e,
    EVENT_OPTIONS = 0x10053
};

// Interface of builtin import module 4; only the window notification entry
// is used here.
struct WindowNotificationModule
{
    FS6LINK link;
    void* reserved18[2];
    void (*NotifyWindow)(ULONG code, ULONG value, AWIND* window);
};

// Reconstruction-only helper for SERVICE_SIZE and SERVICE_MOVE. Retail
// masks both words before combining the main and child window idle flags.
static inline DWORD PackWindowIdleFlags(DWORD mainIdle, DWORD childIdle)
{
    return (mainIdle & 0xffff) | ((childIdle & 0xffff) << 16);
}

// Window procedure of app window children: creation and destruction of their
// DCs and shared images, presentation of the window image, docking, input
// routing and the window context menu.
// Original: COMBATFS.EXE 0x00404770
// FUNCTION: COMBATFS 0x00404770
LRESULT CALLBACK ChildWindowProcedure(HWND child, UINT message, WPARAM wParam, LPARAM lParam)
{
    AWIND* window = (AWIND*)GetWindowLongA(child, GWL_USERDATA);
    AppWindowData* data = NULL;
    if (window)
        data = (AppWindowData*)window->api_data;
    if (data && !data->child)
        data->child = child;
    RECT rectangle;
    POINT point;
    HGDIOBJ previousBitmap;
    switch (message) {
    case WM_SIZE:
        ++g_windowOverlayGeneration;
        GetWindowRect(child, &rectangle);
        if (!(window->window_flags & 0x60000000)) {
            window->screen_pix.size_x = rectangle.right - rectangle.left;
            window->screen_pix.size_y = rectangle.bottom - rectangle.top;
            window->doc_pix.size_x = window->screen_pix.size_x;
            window->doc_pix.size_y = window->screen_pix.size_y;
        }
        if (!(window->window_flags & 0x8000000) && !g_appWindowDockingDepth)
            UpdateAppWindowUnitBox(window);
        if ((window->screen_pix.size_x && window->screen_pix.size_y) ||
            (window->window_flags & 0x60000000))
            ResizeAppWindowBacking(window, FALSE);
        UpdateAppWindowStacking();
        if (window->service_function) {
            GetClientRect(child, &rectangle);
            window->service_function(SERVICE_SIZE, window,
                PackWindowIdleFlags(!g_mainWindowSizeMoveActive, !g_appWindowSizeMoveActive), &rectangle);
        }
        break;
    case WM_MOVE:
        ++g_windowOverlayGeneration;
        GetWindowRect(child, &rectangle);
        point.x = rectangle.left;
        point.y = rectangle.top;
        ScreenToClient(g_mainWindow, &point);
        if (!(window->window_flags & 0x60000000)) {
            window->screen_pix.x = point.x;
            window->doc_pix.x = point.x;
            window->screen_pix.y = point.y;
            window->doc_pix.y = point.y;
        }
        if (!(window->window_flags & 0x8000000) && !g_appWindowDockingDepth)
            UpdateAppWindowUnitBox(window);
        UpdateAppWindowStacking();
        if (window->service_function) {
            GetClientRect(child, &rectangle);
            window->service_function(SERVICE_MOVE, window,
                PackWindowIdleFlags(!g_mainWindowSizeMoveActive, !g_appWindowSizeMoveActive), &rectangle);
        }
        break;
    case WM_CREATE:
        {
            window = (AWIND*)((CREATESTRUCTA*)lParam)->lpCreateParams;
            AppWindowData* created = (AppWindowData*)window->api_data;
            created->windowDC = GetDC(child);
            SetBkMode(created->windowDC, TRANSPARENT);
            SelectPalette(created->windowDC, g_systemPalette, FALSE);
            SetStretchBltMode(created->windowDC, COLORONCOLOR);
            created->dc = CreateCompatibleDC(created->windowDC);
            SetBkMode(created->dc, TRANSPARENT);
            SelectPalette(created->dc, g_systemPalette, FALSE);
            SetWindowLongA(child, GWL_USERDATA, (LONG)window);
            if (window->offscreen_num) {
                WindowLayoutRecord* layout = (WindowLayoutRecord*)FindRecord(
                    &g_windowLayoutRecords, 0, &window->offscreen_num, 4, FALSE);
                if (!layout) {
                    layout = (WindowLayoutRecord*)AppendRecord(&g_windowLayoutRecords);
                    layout->id = window->offscreen_num;
                    layout->image = window->offscreen;
                    layout->bitmap = NULL;
                    layout->members.count = 0;
                    layout->members.capacity = 0;
                    layout->members.growth = 32;
                    layout->members.recordSize = sizeof(AWIND*);
                    layout->members.iterationDepth = 0;
                    layout->members.hasPendingRemovals = FALSE;
                    layout->members.records = NULL;
                }
                void* member = FindRecord(&layout->members, 0, &window, 4, FALSE);
                if (!member)
                    *(AWIND**)AppendRecord(&layout->members) = window;
            }
            if (g_contextMenus)
                DestroyMenu(g_contextMenus);
            g_contextMenus = LoadMenuA(g_languageModule, MAKEINTRESOURCEA(0x66));
            g_viewContextMenu = GetSubMenu(g_contextMenus, 0);
            g_mouseSenseContextMenu = GetSubMenu(g_contextMenus, 1);
            g_windowContextMenu = GetSubMenu(g_contextMenus, 2);
        }
        break;
    case WM_DESTROY:
        ReleaseAppWindowClipper(window);
        if (!window->offscreen_num) {
            if (window->offscreen.image) {
                DeleteObject(data->bitmap);
                window->offscreen.image = NULL;
            }
            if (window->offscreen.rowtbl)
                FreeMemory((void**)&window->offscreen.rowtbl);
        } else {
            WindowLayoutRecord* layout = (WindowLayoutRecord*)FindRecord(
                &g_windowLayoutRecords, 0, &window->offscreen_num, 4, FALSE);
            if (layout) {
                void* member = FindRecord(&layout->members, 0, &window, 4, FALSE);
                if (member)
                    RemoveRecord(&layout->members, member);
                if (!layout->members.count) {
                    if (layout->image.image)
                        DeleteObject(data->bitmap);
                    if (layout->image.rowtbl)
                        FreeMemory((void**)&layout->image.rowtbl);
                    ReleaseRecordArray(&layout->members);
                    RemoveRecord(&g_windowLayoutRecords, layout);
                    SendMessageA(child, WM_APP_WINDOW_IMAGE_CHANGED, 0, 0);
                }
            }
        }
        DeleteDC(data->dc);
        ReleaseDC(data->child, data->windowDC);
        break;
    case WM_PAINT:
        UpdateApplicationVisibility();
        RealizePalette(data->windowDC);
        if (window->offscreen_num && window->service_function) {
            LockAppWindowImage(window);
            window->service_function(SERVICE_UPDATE, window, 0, NULL);
            UnlockAppWindowImage(window);
        }
        // Fall through: present the updated image like WM_USER+102.
    case WM_APP_WINDOW_UPDATE:
        {
            // WM_USER+102 presents only the pending dirty rectangles unless
            // the display changed since the window last selected its colors.
            BOOL partial = data->generation == g_displayGeneration ?
                message == WM_APP_WINDOW_UPDATE : FALSE;
            if (data->overlayGeneration != g_windowOverlayGeneration)
                UpdateAppWindowScreenRect(window);
            if (data->generation != g_displayGeneration) {
                previousBitmap = SelectObject(data->dc, data->bitmap);
                SelectAppWindowColorTable(window);
                SelectObject(data->dc, previousBitmap);
            }
            if (window->window_flags & 0x1000) {
                ViewBlockPrefix* view = (ViewBlockPrefix*)window->viewblock;
                if (!view->reserved10 && (view->viewMode == 0 || view->viewMode == 1) &&
                    g_fixedWindowCount > 0)
                    CompositeFixedWindows(window);
                if ((window->window_flags & 0x1000) && g_fixedWindowAtOriginCount)
                    ((WindowNotificationModule*)g_builtinImports[1].linkage)->NotifyWindow(0x1f, 1, window);
            }
            if (!g_flipChainActive || g_graphicsWindowState != 1 ||
                (g_displayMonitorCount > 1 && (window->window_flags & 0x40000000))) {
                if (!(window->window_flags & 0x10000000) || !partial) {
                    GetClientRect(data->child, &rectangle);
                    if (!(window->window_flags & 0x90000)) {
                        rectangle.right = window->blit_size.x;
                        rectangle.bottom = window->blit_size.y;
                    }
                    if (!window->offscreen_num || !g_backSurface || g_graphicsWindowState != 1 ||
                        g_paletteMode.dimmed || (window->window_flags & 0x10000)) {
                        previousBitmap = SelectObject(data->dc, data->bitmap);
                        if (data->paletteFlags & 4)
                            DrawPaletteWindowBitmap(window, data->windowDC, 0, 0,
                                rectangle.right, rectangle.bottom, data->dc, 0, 0,
                                window->blit_size.x, window->blit_size.y);
                        else
                            StretchBlt(data->windowDC, 0, 0, rectangle.right, rectangle.bottom,
                                data->dc, 0, 0, window->blit_size.x, window->blit_size.y, SRCCOPY);
                        SelectObject(data->dc, previousBitmap);
                    } else {
                        if (g_attachedClipper != data->clipper) {
                            g_primarySurface->SetClipper(data->clipper);
                            g_attachedClipper = data->clipper;
                        }
                        BlitGraphicsSurface(g_primarySurface, data->screenRect.left,
                            data->screenRect.top, rectangle.right, rectangle.bottom, g_backSurface,
                            0, 0, window->blit_size.x, window->blit_size.y, FALSE);
                    }
                } else {
                    previousBitmap = SelectObject(data->dc, data->bitmap);
                    VisitRecords(&data->dirtyRectangles, window, BlitAppWindowDirtyRectangle);
                    SelectObject(data->dc, previousBitmap);
                }
                if (window->window_flags & 0x10000000)
                    ResetRecordCount(&data->dirtyRectangles);
            } else {
                InvalidateAppWindowOverlay(child, partial);
            }
        }
        break;
    case WM_ERASEBKGND:
        return TRUE;
    case WM_SETCURSOR:
        g_cursorIdleDelay = 100;
        if (SelectHardwareCursor(child, wParam, lParam))
            return TRUE;
        // At 0x004054ca retail compares wParam itself with the literal 2.
        if (!g_applicationBusy && wParam == 2 && data && data->cursor) {
            SetCursor(data->cursor);
            return TRUE;
        }
        break;
    case WM_CHILDACTIVATE:
        UpdateAppWindowStacking();
        break;
    case WM_GETMINMAXINFO:
        {
            MINMAXINFO* limits = (MINMAXINFO*)lParam;
            if (window->window_flags & 0x80400) {
                limits->ptMinTrackSize.x = 40;
                limits->ptMinTrackSize.y = 40;
            } else {
                if (window->min.x)
                    limits->ptMinTrackSize.x = window->min.x;
                if (window->min.y)
                    limits->ptMinTrackSize.y = window->min.y;
                if (window->max.x)
                    limits->ptMaxTrackSize.x = window->max.x;
                if (window->max.y)
                    limits->ptMaxTrackSize.y = window->max.y;
            }
        }
        break;
    case WM_NOTIFY:
        {
            NMHDR* header = (NMHDR*)lParam;
            switch (header->code) {
            case TTN_SHOW:
                SetWindowPos(header->hwndFrom, HWND_TOPMOST, 0, 0, 0, 0,
                    SWP_NOSIZE | SWP_NOMOVE | SWP_NOACTIVATE);
                SetRequestedGraphicsWindow(header->hwndFrom);
                break;
            case TTN_POP:
                SetRequestedGraphicsWindow(NULL);
                break;
            }
        }
        break;
    case WM_NCHITTEST:
    case WM_NCMOUSEMOVE:
    case WM_NCLBUTTONDOWN:
    case WM_NCLBUTTONUP:
    case WM_NCLBUTTONDBLCLK:
    case WM_NCRBUTTONDOWN:
    case WM_NCRBUTTONUP:
    case WM_NCRBUTTONDBLCLK:
    case WM_NCMBUTTONDOWN:
    case WM_NCMBUTTONUP:
    case WM_NCMBUTTONDBLCLK:
        point.x = (short)LOWORD(lParam);
        point.y = (short)HIWORD(lParam);
        ScreenToClient(child, &point);
        return RouteAppWindowInput(child, message, wParam, lParam, &point, window, data);
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
    case WM_MBUTTONDBLCLK:
        point.x = (short)LOWORD(lParam);
        point.y = (short)HIWORD(lParam);
        return RouteAppWindowInput(child, message, wParam, lParam, &point, window, data);
    case WM_SYSCOMMAND:
        switch (wParam & 0xfff0) {
        case SC_SIZE:
        case SC_MOVE:
            {
                DispatchApplicationEvent(EVENT_SIZE_MOVE_BEGIN, 0);
                LRESULT result = DefWindowProcA(child, WM_SYSCOMMAND, wParam, lParam);
                DispatchApplicationEvent(EVENT_SIZE_MOVE_END, 0);
                return result;
            }
        }
        break;
    case WM_COMMAND:
        switch (wParam) {
        case ID_WINDOW_VIEW_MODE_0:
            DispatchApplicationEvent(EVENT_WINDOW_VIEW_MODE_0, (LPARAM)window);
            return 0;
        case ID_WINDOW_VIEW_MODE_1:
            DispatchApplicationEvent(EVENT_WINDOW_VIEW_MODE_1, (LPARAM)window);
            return 0;
        case ID_WINDOW_VIEW_MODE_2:
            DispatchApplicationEvent(EVENT_WINDOW_VIEW_MODE_2, (LPARAM)window);
            return 0;
        case ID_WINDOW_VIEW_MODE_4:
            DispatchApplicationEvent(EVENT_WINDOW_VIEW_MODE_4, (LPARAM)window);
            return 0;
        case ID_WINDOW_VIEW_OPTION_0:
            DispatchApplicationEvent(EVENT_WINDOW_VIEW_OPTION_0, (LPARAM)window);
            return 0;
        case ID_WINDOW_VIEW_OPTION_1:
            DispatchApplicationEvent(EVENT_WINDOW_VIEW_OPTION_1, (LPARAM)window);
            return 0;
        case ID_WINDOW_MAXIMIZE:
            DispatchApplicationEvent(EVENT_WINDOW_MAXIMIZE, (LPARAM)window);
            return 0;
        case ID_WINDOW_UNDOCK:
            DispatchApplicationEvent(EVENT_WINDOW_UNDOCK, (LPARAM)window);
            return 0;
        case ID_WINDOW_CLOSE:
            DispatchApplicationEvent(EVENT_WINDOW_CLOSE, (LPARAM)window);
            return 0;
        case ID_WINDOW_MENU_BAR:
            if (g_fullscreenMode) {
                g_fullscreenMenuHidden = !g_fullscreenMenuHidden;
                SetMenu(g_mainWindow, g_fullscreenMenuHidden ? NULL : g_mainMenu);
            } else {
                g_menuDisabled = !g_menuDisabled;
                SetMenu(g_mainWindow, g_menuDisabled ? NULL : g_mainMenu);
            }
            return 0;
        case ID_WINDOW_OPTIONS:
            DispatchApplicationEvent(EVENT_OPTIONS, 0);
            return 0;
        case ID_WINDOW_HELP:
            // Mouse rectangles may answer the help request themselves.
            if (!data->mouseRectangles.count || !g_mouseSenseHelpContext ||
                RouteAppWindowInput(child, WM_APP_WINDOW_HELP, 0, 0, &g_mouseSenseHelpPoint,
                    window, data) == -1) {
                strcpy(g_sharedText, g_executableDirectory);
                strcat(g_sharedText, "help\\cfs.HLP");
                ShowApplicationHelp(g_mainWindow, g_sharedText, HELP_CONTEXTPOPUP,
                    window->window_type + 0xaf00);
            }
            return 0;
        }
        return DefWindowProcA(child, WM_COMMAND, wParam, lParam);
    case WM_INITMENU:
        {
            HMENU menu = (HMENU)wParam;
            CheckMenuItem(menu, ID_WINDOW_VIEW_MODE_0, MF_UNCHECKED);
            CheckMenuItem(menu, ID_WINDOW_VIEW_MODE_1, MF_UNCHECKED);
            CheckMenuItem(menu, ID_WINDOW_VIEW_MODE_2, MF_UNCHECKED);
            CheckMenuItem(menu, ID_WINDOW_VIEW_MODE_4, MF_UNCHECKED);
            CheckMenuItem(menu, ID_WINDOW_VIEW_OPTION_0, MF_UNCHECKED);
            CheckMenuItem(menu, ID_WINDOW_VIEW_OPTION_1, MF_UNCHECKED);
            CheckMenuItem(menu, ID_WINDOW_MAXIMIZE, MF_UNCHECKED);
            CheckMenuItem(menu, ID_WINDOW_UNDOCK, MF_UNCHECKED);
            CheckMenuItem(menu, ID_WINDOW_MENU_BAR, MF_UNCHECKED);
            EnableMenuItem(menu, ID_WINDOW_VIEW_MODE_0, MF_GRAYED);
            EnableMenuItem(menu, ID_WINDOW_VIEW_MODE_1, MF_GRAYED);
            EnableMenuItem(menu, ID_WINDOW_VIEW_MODE_2, MF_GRAYED);
            EnableMenuItem(menu, ID_WINDOW_VIEW_MODE_4, MF_GRAYED);
            EnableMenuItem(menu, ID_WINDOW_VIEW_OPTION_0, MF_GRAYED);
            EnableMenuItem(menu, ID_WINDOW_VIEW_OPTION_1, MF_GRAYED);
            EnableMenuItem(menu, ID_WINDOW_MAXIMIZE, MF_GRAYED);
            if (window->window_type == WINDOW_TYPE_VIEW) {
                EnableMenuItem(menu, ID_WINDOW_VIEW_MODE_0, MF_ENABLED);
                EnableMenuItem(menu, ID_WINDOW_VIEW_MODE_1, MF_ENABLED);
                EnableMenuItem(menu, ID_WINDOW_VIEW_MODE_2, MF_ENABLED);
                EnableMenuItem(menu, ID_WINDOW_VIEW_MODE_4, MF_ENABLED);
                EnableMenuItem(menu, ID_WINDOW_VIEW_OPTION_0, MF_ENABLED);
                EnableMenuItem(menu, ID_WINDOW_VIEW_OPTION_1, MF_ENABLED);
                EnableMenuItem(menu, ID_WINDOW_MAXIMIZE, MF_ENABLED);
                ViewBlockPrefix* view = (ViewBlockPrefix*)window->viewblock;
                if (view->reserved10 == 0) {
                    switch (view->viewMode) {
                    case 0: CheckMenuItem(menu, ID_WINDOW_VIEW_MODE_0, MF_CHECKED); break;
                    case 1: CheckMenuItem(menu, ID_WINDOW_VIEW_MODE_1, MF_CHECKED); break;
                    case 2: CheckMenuItem(menu, ID_WINDOW_VIEW_MODE_2, MF_CHECKED); break;
                    case 4: CheckMenuItem(menu, ID_WINDOW_VIEW_MODE_4, MF_CHECKED); break;
                    }
                } else if (view->reserved10 == 1) {
                    switch (view->viewOption) {
                    case 0: CheckMenuItem(menu, ID_WINDOW_VIEW_OPTION_0, MF_CHECKED); break;
                    case 1: CheckMenuItem(menu, ID_WINDOW_VIEW_OPTION_1, MF_CHECKED); break;
                    }
                }
                if (window->window_flags & 0x20000000)
                    CheckMenuItem(menu, ID_WINDOW_MAXIMIZE, MF_CHECKED);
            }
            if (window->window_flags & 0x40000000) {
                EnableMenuItem(menu, ID_WINDOW_MAXIMIZE, MF_GRAYED);
                CheckMenuItem(menu, ID_WINDOW_UNDOCK, MF_CHECKED);
            }
            if (!GetMenu(g_mainWindow))
                CheckMenuItem(menu, ID_WINDOW_MENU_BAR, MF_CHECKED);
            EnableMenuItem(menu, ID_WINDOW_MENU_BAR, g_flipChainActive ? MF_GRAYED : MF_ENABLED);
            EnableMenuItem(menu, ID_WINDOW_UNDOCK, g_flipChainActive ? MF_GRAYED : MF_ENABLED);
        }
        break;
    case WM_SIZING:
        window->window_flags &= ~0x1000;
        // Fall through: sizing is clamped like moving.
    case WM_MOVING:
        {
            RECT* moving = (RECT*)lParam;
            if (window->offscreen_num) {
                HWND parent = GetParent(child);
                GetClientRect(parent, &rectangle);
                ClientToScreen(parent, (POINT*)&rectangle.left);
                ClientToScreen(parent, (POINT*)&rectangle.right);
                if (moving->left < rectangle.left)
                    OffsetRect(moving, rectangle.left - moving->left, 0);
                if (moving->right > rectangle.right)
                    OffsetRect(moving, rectangle.right - moving->right, 0);
                if (moving->top < rectangle.top)
                    OffsetRect(moving, 0, rectangle.top - moving->top);
                if (moving->bottom > rectangle.bottom)
                    OffsetRect(moving, 0, rectangle.bottom - moving->bottom);
                IntersectRect(moving, moving, &rectangle);
            }
            if (g_flipChainActive)
                PresentAppWindowTracking(child, moving);
        }
        break;
    case WM_ENTERSIZEMOVE:
        DispatchApplicationEvent(EVENT_SIZE_MOVE_BEGIN, 0);
        if (!g_appWindowDockingDepth) {
            g_mainWindowSizeMoveActive = TRUE;
            g_appWindowSizeMoveActive = TRUE;
        }
        break;
    case WM_EXITSIZEMOVE:
        g_mainWindowSizeMoveActive = FALSE;
        g_appWindowSizeMoveActive = FALSE;
        GetClientRect(child, &rectangle);
        SendMessageA(child, WM_MOVE, 0, 0);
        if (window->blit_size.x != rectangle.right || window->blit_size.y != rectangle.bottom)
            SendMessageA(child, WM_SIZE, 0, 0);
        DispatchApplicationEvent(EVENT_SIZE_MOVE_END, 0);
        break;
    case WM_APP_WINDOW_DOCK:
        {
            // Applies the docking, visibility and placement flags of the window:
            // undocked windows move into their floating frame window.
            if (!window->screen_pix.size_x || !window->screen_pix.size_y)
                window->screen_pix = window->doc_pix;
            ++g_appWindowDockingDepth;
            LONG style = GetWindowLongA(child, GWL_STYLE);
            LONG exStyle = GetWindowLongA(child, GWL_EXSTYLE);
            BOOL visible = style & WS_VISIBLE;
            if (!visible && (window->window_flags & 0x80000000) && window->service_function) {
                GetClientRect(child, &rectangle);
                window->service_function(SERVICE_OPEN, window, 0, &rectangle);
            } else if (visible && !(window->window_flags & 0x80000000) && window->service_function) {
                GetClientRect(child, &rectangle);
                window->service_function(SERVICE_CLOSED, window, 0, &rectangle);
            }
            BOOL redraw = visible && !(window->window_flags & 0x80000000);
            if ((window->window_flags & 0x40000000) && GetParent(child) == g_mainWindow) {
                window->doc_pix = window->screen_pix;
                if (!window->undoc_pix.size_x || !window->undoc_pix.size_y) {
                    GetClientRect(child, &rectangle);
                    MapWindowPoints(child, NULL, (POINT*)&rectangle, 2);
                    AdjustWindowRectEx(&rectangle, GetWindowLongA(data->floating, GWL_STYLE), FALSE,
                        GetWindowLongA(data->floating, GWL_EXSTYLE));
                    window->undoc_pix.x = rectangle.left;
                    window->undoc_pix.y = rectangle.top;
                    window->undoc_pix.size_x = rectangle.right - rectangle.left;
                    window->undoc_pix.size_y = rectangle.bottom - rectangle.top;
                }
                SetParent(child, data->floating);
                MoveWindow(data->floating, window->undoc_pix.x, window->undoc_pix.y,
                    window->undoc_pix.size_x, window->undoc_pix.size_y, TRUE);
                if (window->window_flags & 0x80000000) {
                    ShowWindow(data->floating, SW_SHOW);
                    UpdateWindow(data->floating);
                }
                redraw = TRUE;
            } else if (!(window->window_flags & 0x40000000) && GetParent(child) != g_mainWindow) {
                ShowWindow(data->floating, SW_HIDE);
                UpdateWindow(data->floating);
                window->screen_pix = window->doc_pix;
                RECT mainClient;
                GetClientRect(g_mainWindow, &mainClient);
                GetClientRect(child, &rectangle);
                MapWindowPoints(child, g_mainWindow, (POINT*)&rectangle, 2);
                // Keep the floating position when it lies inside the main window.
                if (rectangle.left >= 0 && rectangle.top >= 0 &&
                    rectangle.right <= mainClient.right && rectangle.bottom <= mainClient.bottom) {
                    window->screen_pix.x = rectangle.left;
                    window->screen_pix.y = rectangle.top;
                    window->screen_pix.size_x = rectangle.right - rectangle.left;
                    window->screen_pix.size_y = rectangle.bottom - rectangle.top;
                    UpdateAppWindowUnitBox(window);
                    window->undoc_pix.size_x = 0;
                    window->undoc_pix.size_y = 0;
                }
                MoveWindow(child, window->screen_pix.x, window->screen_pix.y,
                    window->screen_pix.size_x, window->screen_pix.size_y, TRUE);
                SetParent(child, g_mainWindow);
                redraw = TRUE;
            }
            SetWindowLongA(child, GWL_STYLE, style);
            SetWindowLongA(child, GWL_EXSTYLE, exStyle);
            const UINT frameFlags = SWP_NOSIZE | SWP_NOMOVE | SWP_NOZORDER |
                SWP_NOACTIVATE | SWP_FRAMECHANGED;
            UINT positionFlags = (window->window_flags & 0x80000000) ?
                (frameFlags | SWP_SHOWWINDOW) : (frameFlags | SWP_HIDEWINDOW);
            SetWindowPos(child, NULL, 0, 0, 0, 0, positionFlags);
            if (redraw)
                RedrawWindow(g_mainWindow, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
            if (!(window->window_flags & 0x8000000))
                UpdateAppWindowPixelBox(window);
            ULONG flags = window->window_flags;
            if (flags & 0x100000)
                window->window_flags = flags & ~0x100000;
            else if ((flags & 0x7e00000) && !(flags & 0x80000))
                AlignAppWindowPosition(window);
            if (window->window_flags & 0x40000000) {
                GetClientRect(GetParent(child), &rectangle);
                MoveWindow(child, rectangle.left, rectangle.top, rectangle.right - rectangle.left,
                    rectangle.bottom - rectangle.top, TRUE);
            } else if (window->window_flags & 0x20000000) {
                rectangle = g_appWindowClientRect;
                MoveWindow(child, rectangle.left, rectangle.top, rectangle.right - rectangle.left,
                    rectangle.bottom - rectangle.top, TRUE);
            } else {
                MoveWindow(child, window->screen_pix.x, window->screen_pix.y,
                    window->screen_pix.size_x, window->screen_pix.size_y, TRUE);
            }
            ResizeAppWindowBacking(window, FALSE);
            if (redraw)
                SendMessageA(child, WM_EXITSIZEMOVE, 0, 0);
            if (GetParent(child) != g_mainWindow)
                SendMessageA(GetParent(child), WM_APP_WINDOW_DOCK, 0, 0);
            UpdateAppWindowStacking();
            --g_appWindowDockingDepth;
        }
        break;
    case WM_APP_WINDOW_RESIZE:
        ++g_windowOverlayGeneration;
        if (window && window->service_function)
            ResizeAppWindowBacking(window, TRUE);
        break;
    case WM_APP_WINDOW_IMAGE_CHANGED:
        ++g_windowOverlayGeneration;
        if (window) {
            if (window->service_function) {
                window->service_function(SERVICE_SET_IMAGE, window, 0, NULL);
                window->service_function(SERVICE_SET_IMAGE, window, (ULONG)&window->offscreen, NULL);
            }
            if (window)
                ReleaseAppWindowClipper(window);
        }
        break;
    }
    return DefWindowProcA(child, message, wParam, lParam);
}

// Original: COMBATFS.EXE 0x00405d40
// FUNCTION: COMBATFS 0x00405d40
void UpdateAppWindowStacking()
{
    ApplyAppWindowZOrder();
    if (!g_mainWindowSizeMoveActive)
        UpdateAppWindowSelection();
}
