#include "graphics_clipping.h"
#include "ui/app_window_internal.h"
#include "application/application_loop.h"
#include "application/events.h"
#include "graphics_initialization.h"
#include "graphics_overlay.h"
#include "graphics_release.h"
#include "overlay_damage.h"

// The VC5 ddraw.h supplies the actual COM interfaces. Retail calls verify
// IDirectDraw CreateClipper/FlipToGDISurface at slots 4/10, and clipper
// Release/SetHWnd at slots 2/8, including their argument lists.

// Adds the screen area of an app window to the overlay region redrawn with
// the next frame: only its pending dirty rectangles when the window tracks
// them and a partial update is requested.
// Original: COMBATFS.EXE 0x004174f0
// FUNCTION: COMBATFS 0x004174f0
void InvalidateAppWindowOverlay(HWND child, BOOL partial)
{
    AWIND* window = (AWIND*)GetWindowLongA(child, GWL_USERDATA);
    AppWindowData* data = (AppWindowData*)window->api_data;
    if (!(window->window_flags & 0x40000100)) {
        if ((window->window_flags & 0x10000000) && partial) {
            VisitRecords(&data->dirtyRectangles, &data->screenRect, AddDirtyRectangleToOverlay);
        } else {
            AddOverlayDamage(data->screenRect);
        }
    }
    if (window->window_flags & 0x10000000)
        ResetRecordCount(&data->dirtyRectangles);
}

// Adds one inclusive dirty rectangle of an app window, offset by its screen
// rectangle, to the overlay region.
// Original: COMBATFS.EXE 0x004175d0
// FUNCTION: COMBATFS 0x004175d0
void* AddDirtyRectangleToOverlay(void* record, void* context)
{
    PIXRECT* rectangle = (PIXRECT*)record;
    RECT* screen = (RECT*)context;
    PIXRECT area = *rectangle;
    area.left += screen->left;
    area.top += screen->top;
    area.right += screen->left + 1;
    area.bottom += screen->top + 1;
    AddOverlayDamage(area);
    return NULL;
}

// Original: COMBATFS.EXE 0x00417660
// FUNCTION: COMBATFS 0x00417660
void AttachGraphicsClipper(HWND window)
{
    if (g_activeGraphicsWindow && g_activeGraphicsWindow != window)
        DetachGraphicsClipper();
    if (g_flipChainActive && window && !g_activeGraphicsWindow) {
        g_activeGraphicsWindow = window;
        if (!(g_displayCapabilities & 4)) {
            LONG style = GetWindowLongA(g_mainWindow, GWL_STYLE);
            SetWindowLongA(g_mainWindow, GWL_STYLE, style & ~WS_CLIPCHILDREN);
            g_directDraw->CreateClipper(0, &g_graphicsClipper, NULL);
            g_graphicsClipper->SetHWnd(0, g_mainWindow);
            g_directDraw->FlipToGDISurface();
        }
    }
}

// Original: COMBATFS.EXE 0x00417700
// FUNCTION: COMBATFS 0x00417700
void DetachGraphicsClipper()
{
    if (g_activeGraphicsWindow) {
        if (!(g_displayCapabilities & 4)) {
            LONG style = GetWindowLongA(g_mainWindow, GWL_STYLE);
            SetWindowLongA(g_mainWindow, GWL_STYLE, style | WS_CLIPCHILDREN);
            g_graphicsClipper->Release();
            g_graphicsClipper = NULL;
        }
        g_overlayRedrawCount = 3;
        g_activeGraphicsWindow = NULL;
    }
}

// Original: COMBATFS.EXE 0x00417760
// FUNCTION: COMBATFS 0x00417760
void SetRequestedGraphicsWindow(HWND window)
{
    if (window && !g_activeGraphicsWindow) {
        AttachGraphicsClipper(window);
        g_requestedGraphicsWindow = window;
        return;
    }
    if (g_requestedGraphicsWindow == g_activeGraphicsWindow)
        DetachGraphicsClipper();
    g_requestedGraphicsWindow = window;
}

// Presents a frame while an app window is moved or sized in full screen
// mode. A moved window takes its new position at once; a resized one is
// hidden and only its new frame rectangle is drawn.
// Original: COMBATFS.EXE 0x004177a0
// FUNCTION: COMBATFS 0x004177a0
void PresentAppWindowTracking(HWND child, RECT* rectangle)
{
    AWIND* window = (AWIND*)GetWindowLongA(child, GWL_USERDATA);
    AppWindowData* data = (AppWindowData*)window->api_data;
    BOOL resized;
    if (g_flipChainActive && g_graphicsWindowState == 1 && g_backSurface) {
        resized = !(window->blit_size.x == rectangle->right - rectangle->left &&
                    window->blit_size.y == rectangle->bottom - rectangle->top);
        if (resized) {
            window->window_flags &= ~0x80000000;
            g_overlayFrameRect = *rectangle;
        } else {
            data->screenRect = *rectangle;
            window->screen_pix.x = rectangle->left;
            window->screen_pix.y = rectangle->top;
        }
        g_overlayRedrawCount = 1;
        PrepareGraphicsFrame();
        g_applicationFrameHandler();
        PresentGraphicsFrame();
        if (resized) {
            g_overlayFrameRect.right = 0;
            g_overlayFrameRect.left = 0;
            window->window_flags |= 0x80000000;
        }
    }
}
