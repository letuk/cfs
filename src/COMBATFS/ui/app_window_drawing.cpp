#include "app_window_internal.h"
#include "graphics/graphics_surfaces.h"
#include "graphics/graphics_release.h"
#include "graphics/graphics_initialization.h"
#include "graphics/palette_state.h"

// GLOBAL: COMBATFS 0x0041e53c
HGDIOBJ g_previousWindowBitmap;

// Original: COMBATFS.EXE 0x00412fa0
// FUNCTION: COMBATFS 0x00412fa0
ULONG LockAppWindowImage(AWIND* window)
{
    if (!window) return (ULONG)-1;
    AppWindowData* data = (AppWindowData*)window->api_data;
    if (window->offscreen_num) {
        // A successful back-buffer lock replaces the window's own pixels,
        // pitch and format with those of the locked surface.
        IMAGE image;
        image.image = data->pixels;
        image.pitch = data->pitch;
        image.format = window->offscreen.format;
        if (window->window_flags & 0x2000) return (ULONG)-1;
        if (g_backSurface && g_graphicsWindowState == 1 && !g_paletteMode.dimmed &&
            !(window->window_flags & 0x10000)) {
            if (window->window_flags & 0x4000)
                window->offscreen.surface = g_backSurface;
            else if (LockGraphicsSurface(g_backSurface, &image))
                window->offscreen.surface = g_backSurface;
        }
        window->window_flags |= 0x2000;
        g_previousWindowImageFormat = window->offscreen.format;
        window->offscreen.pitch = image.pitch;
        window->offscreen.image = image.image;
        window->offscreen.format = image.format;
        if (window->offscreen.rowtbl && window->offscreen.rowtbl[0] != image.image) {
            BITMAP bitmap;
            GetObjectA(data->bitmap, sizeof(bitmap), &bitmap);
            for (int row = 0; row < bitmap.bmHeight; ) {
                window->offscreen.rowtbl[row++] = image.image;
                image.image += image.pitch;
            }
        }
    }
    return 0;
}

// Original: COMBATFS.EXE 0x004130d0
// FUNCTION: COMBATFS 0x004130d0
ULONG UnlockAppWindowImage(AWIND* window)
{
    if (!window) return (ULONG)-1;
    if (window->offscreen_num) {
        if (!(window->window_flags & 0x2000)) return (ULONG)-1;
        if (g_backSurface && g_graphicsWindowState == 1 && !g_paletteMode.dimmed &&
            !(window->window_flags & 0x14000))
            UnlockGraphicsSurface(g_backSurface);
        window->offscreen.surface = NULL;
        window->window_flags &= ~0x2000UL;
        window->offscreen.format = g_previousWindowImageFormat;
    }
    return 0;
}

// Original: COMBATFS.EXE 0x00413150
// FUNCTION: COMBATFS 0x00413150
ULONG GetAppWindowDC(AWIND* window, HDC* dc)
{
    if (!window) return (ULONG)-1;
    AppWindowData* data = (AppWindowData*)window->api_data;
    if (window->offscreen_num && g_backSurface && g_graphicsWindowState == 1 &&
        !g_paletteMode.dimmed && !(window->window_flags & 0x10000)) {
        if (window->window_flags & 0x2000) {
            UnlockAppWindowImage(window);
            window->window_flags |= 0x2000;
        }
        *dc = NULL;
        g_backSurface->GetDC(dc);
        if (g_flipChainActive && !(window->window_flags & 0x20000000)) {
            IntersectClipRect(*dc, data->screenRect.left, data->screenRect.top,
                data->screenRect.right, data->screenRect.bottom);
            SetViewportOrgEx(*dc, data->screenRect.left, data->screenRect.top, NULL);
        }
    } else {
        g_previousWindowBitmap = SelectObject(data->dc, data->bitmap);
        *dc = data->dc;
    }
    return 0;
}

// Original: COMBATFS.EXE 0x00413240
// FUNCTION: COMBATFS 0x00413240
ULONG ReleaseAppWindowDC(AWIND* window, HDC dc)
{
    if (!window || !dc) return (ULONG)-1;
    AppWindowData* data = (AppWindowData*)window->api_data;
    if (window->offscreen_num && g_backSurface && g_graphicsWindowState == 1 &&
        !g_paletteMode.dimmed && !(window->window_flags & 0x10000)) {
        g_backSurface->ReleaseDC(dc);
        if (window->window_flags & 0x2000) {
            window->window_flags &= ~0x2000UL;
            LockAppWindowImage(window);
        }
    } else if (dc == data->dc) {
        SelectObject(data->dc, g_previousWindowBitmap);
    }
    return 0;
}
