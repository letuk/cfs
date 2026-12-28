#include "app_window_internal.h"
#include "graphics/display.h"
#include "application/events.h"
#include "graphics/graphics_clipping.h"
#include "graphics/graphics_initialization.h"
#include "graphics/graphics_overlay.h"
#include "graphics/graphics_release.h"
#include "graphics/graphics_surfaces.h"
#include "graphics/palette_state.h"

// Inferred name. The original finds layout records by offscreen_num at key
// offset zero; this 0x44-byte record ABI is not yet fully recovered.
// GLOBAL: COMBATFS 0x0041bbd8
RecordArray g_windowLayoutRecords = {0, 0, 32, 0x44, 0, FALSE, NULL};

// Original: COMBATFS.EXE 0x00408610
// FUNCTION: COMBATFS 0x00408610
void ReleaseWindowLayoutRecords()
{
    ReleaseRecordArray(&g_windowLayoutRecords);
}

// Marks the widest visible view window in view modes 0 and 1 with flag
// 0x1000 and recounts the visible fixed windows.
// Original: COMBATFS.EXE 0x00408620
// FUNCTION: COMBATFS 0x00408620
void UpdateAppWindowSelection()
{
    AWIND* selected = NULL;
    g_fixedWindowCount = 0;
    g_fixedWindowAtOriginCount = 0;
    for (HWND child = GetWindow(g_mainWindow, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT)) {
        AWIND* window = (AWIND*)GetWindowLongA(child, GWL_USERDATA);
        if (window) {
            window->window_flags &= ~0x1000;
            if (window->window_flags & 0x80000000) {
                if (window->window_type == WINDOW_TYPE_VIEW &&
                    (((ViewBlockPrefix*)window->viewblock)->viewMode == 0 ||
                     ((ViewBlockPrefix*)window->viewblock)->viewMode == 1) &&
                    (!selected || window->offscreen.dim.x > selected->offscreen.dim.x))
                    selected = window;
                if (window->window_flags & 0x100) {
                    ++g_fixedWindowCount;
                    if (!window->screen_pix.x && !window->screen_pix.y)
                        ++g_fixedWindowAtOriginCount;
                }
            }
        }
    }
    if (selected)
        selected->window_flags |= 0x1000;
}

// Reconstruction-only helper. The blit uses the destination rectangle's
// origin and the entire source rectangle.
inline void DrawFixedWindow(AWIND* view, AWIND* window, IMAGE* target)
{
    RECT destination;
    RECT source;
    destination.left = window->screen_pix.x;
    destination.top = window->screen_pix.y;
    if (!(view->window_flags & 0x20000000) && g_flipChainActive && g_graphicsWindowState == 1) {
        destination.left += view->screen_pix.x;
        destination.top += view->screen_pix.y;
    }
    destination.right = destination.left + window->screen_pix.size_x;
    destination.bottom = destination.top + window->screen_pix.size_y;
    source.left = 0;
    source.top = 0;
    source.right = window->screen_pix.size_x;
    source.bottom = window->screen_pix.size_y;
    CompositeAppWindowImage(window, target, (POINT*)&destination, &window->offscreen, &source);
}

// Draws the visible fixed windows over a view window, bottom of the z-order
// first. A view presented through the back buffer is drawn there directly.
// Original: COMBATFS.EXE 0x004086e0
// FUNCTION: COMBATFS 0x004086e0
void CompositeFixedWindows(AWIND* view)
{
    IMAGE surfaceImage;
    IMAGE* target;
    HWND child;

    if (view->offscreen_num && g_backSurface && g_graphicsWindowState == 1 && !g_paletteMode.dimmed &&
        !(view->window_flags & 0x10000)) {
        if (!LockGraphicsSurface(g_backSurface, &surfaceImage))
            return;
        target = &surfaceImage;
    } else {
        LockAppWindowImage(view);
        target = &view->offscreen;
    }
    for (child = GetWindow(GetWindow(g_mainWindow, GW_CHILD), GW_HWNDLAST); child;
         child = GetWindow(child, GW_HWNDPREV)) {
        AWIND* window = (AWIND*)GetWindowLongA(child, GWL_USERDATA);
        if (window && (window->window_flags & 0x80000000) && (window->window_flags & 0x100)) {
            if ((window->parent_size.x > view->blit_size.x + 2 ||
                 window->parent_size.x < view->blit_size.x - 2 ||
                 window->parent_size.y > view->blit_size.y + 2 ||
                 window->parent_size.y < view->blit_size.y - 2) && g_fullscreenMode != 2)
                FitFixedWindowToView(view, window);
            DrawFixedWindow(view, window, target);
        }
    }
    if (view->offscreen_num && g_backSurface && g_graphicsWindowState == 1 && !g_paletteMode.dimmed &&
        !(view->window_flags & 0x10000))
        UnlockGraphicsSurface(g_backSurface);
    else
        UnlockAppWindowImage(view);
}

extern BOOL g_fittingFixedWindow;

// Places a fixed window inside a view of a new size: scaled with the view when
// it is sizable, otherwise kept at the edge or centre its unit box selects.
// Original: COMBATFS.EXE 0x004088a0
// FUNCTION: COMBATFS 0x004088a0
void FitFixedWindowToView(AWIND* view, AWIND* window)
{
    if (!g_fittingFixedWindow) {
        g_fittingFixedWindow = TRUE;
        HWND child = ((AppWindowData*)window->api_data)->child;
        if (!(window->window_flags & 0x80400)) {
            int x;
            if (!window->screen_uni.x)
                x = 0;
            else if (window->screen_uni.x + window->screen_uni.size_x >= 0x2000)
                x = view->blit_size.x - window->blit_size.x - 1;
            else
                x = (view->blit_size.x - window->blit_size.x) / 2;
            int y;
            if (!window->screen_uni.y)
                y = 0;
            else if (window->screen_uni.y + window->screen_uni.size_y >= 0x1800)
                y = view->blit_size.y - window->blit_size.y - 1;
            else
                y = (view->blit_size.y - window->blit_size.y) / 2;
            SetWindowPos(child, NULL, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
        } else {
            int x = window->screen_uni.x * view->blit_size.x / 0x2000;
            int y = window->screen_uni.y * view->blit_size.y / 0x1800;
            int height = window->screen_uni.size_y * view->blit_size.y / 0x1800;
            int width = window->screen_uni.size_x * view->blit_size.x / 0x2000;
            SetWindowPos(child, NULL, x, y, width, height, SWP_NOZORDER);
        }
        window->parent_size.x = view->blit_size.x;
        window->parent_size.y = view->blit_size.y;
        g_fittingFixedWindow = FALSE;
    }
}
