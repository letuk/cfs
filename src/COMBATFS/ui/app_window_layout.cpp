#include "window_mode.h"
#include "app_window_internal.h"
#include "graphics/palette_conversion.h"
#include <fs6/pixrect.h>
#include <stdlib.h>

// Copies one pending dirty rectangle of an app window from its memory DC to
// the window. Scaled windows widen the rectangle by a pixel on each side so
// the stretched edges are covered as well.
// Original: COMBATFS.EXE 0x004069d0
// FUNCTION: COMBATFS 0x004069d0
void* BlitAppWindowDirtyRectangle(void* record, void* context)
{
    PIXRECT* rectangle = (PIXRECT*)record;
    AWIND* window = (AWIND*)context;
    AppWindowData* data = (AppWindowData*)window->api_data;
    int sourceX, sourceY, x, y, width, height, sourceWidth, sourceHeight;
    if ((window->window_flags & 0x80400) &&
        (data->imageToClientX != 0x10000 || data->imageToClientY != 0x10000)) {
        if (rectangle->left)
            --rectangle->left;
        if (rectangle->top)
            --rectangle->top;
        if (rectangle->right < window->offscreen.dim.x - 1)
            ++rectangle->right;
        if (rectangle->bottom < window->offscreen.dim.y - 1)
            ++rectangle->bottom;
        x = rectangle->left * data->imageToClientX >> 16;
        y = rectangle->top * data->imageToClientY >> 16;
        width = ((rectangle->right - rectangle->left + 1) * data->imageToClientX + 0x8000) >> 16;
        height = ((rectangle->bottom - rectangle->top + 1) * data->imageToClientY + 0x8000) >> 16;
        sourceX = rectangle->left;
        sourceY = rectangle->top;
        sourceWidth = rectangle->right - rectangle->left + 1;
        sourceHeight = rectangle->bottom - rectangle->top + 1;
    } else {
        x = rectangle->left;
        y = rectangle->top;
        sourceX = x;
        sourceY = y;
        width = rectangle->right - rectangle->left + 1;
        height = rectangle->bottom - rectangle->top + 1;
        sourceWidth = width;
        sourceHeight = height;
    }
    if (data->paletteFlags & 4)
        DrawPaletteWindowBitmap(window, data->windowDC, x, y, width, height,
            data->dc, sourceX, sourceY, sourceWidth, sourceHeight);
    else
        StretchBlt(data->windowDC, x, y, width, height,
            data->dc, sourceX, sourceY, sourceWidth, sourceHeight, SRCCOPY);
    return NULL;
}

// Recomputes the pixel box of an app window from its unit box. Sizes close to
// a fixed window size snap to it while the main window is not being sized.
// Original: COMBATFS.EXE 0x00406780
// FUNCTION: COMBATFS 0x00406780
void UpdateAppWindowPixelBox(AWIND* window)
{
    unsigned long flags = window->window_flags;
    if (!(flags & 0x100) || !window->screen_pix.size_x) {
        window->screen_pix.x = (window->screen_uni.x * g_unitToPixelX >> 16) + g_appWindowClientRect.left;
        window->screen_pix.y = (window->screen_uni.y * g_unitToPixelY >> 16) + g_appWindowClientRect.top;
        window->screen_pix.size_x = window->screen_uni.size_x * g_unitToPixelX >> 16;
        window->screen_pix.size_y = window->screen_uni.size_y * g_unitToPixelY >> 16;
        if (!g_mainWindowSizeMoveActive) {
            long deltaX = window->screen_pix.size_x - window->min.x;
            long deltaY = window->screen_pix.size_y - window->min.y;
            if (window->min.x == window->max.x && window->min.x && (flags & 0x80000) &&
                abs(deltaX) <= 16 && abs(deltaY) <= 32)
                window->screen_pix.size_x = window->min.x;
            if (window->min.y == window->max.y && window->min.y && (flags & 0x80000) &&
                abs(deltaX) <= 16 && abs(deltaY) <= 32) {
                long bottom = window->screen_pix.y + window->screen_pix.size_y;
                window->screen_pix.size_y = window->min.y;
                if (!(flags & 0x4000000) && abs(g_appWindowClientRect.bottom - bottom) > 16) {
                    if (bottom > g_appWindowClientRect.bottom + 16)
                        window->screen_pix.y += deltaY;
                } else {
                    window->screen_pix.y = g_appWindowClientRect.bottom - window->min.y;
                }
            }
        }
        if (window->min.x == window->max.x && window->min.x && !(flags & 0x80000)) {
            window->screen_pix.size_x = window->max.x;
            if (window->screen_pix.x < 0 || window->screen_pix.x > g_appWindowClientRect.right)
                window->screen_pix.x = 0;
        }
        if (window->min.y == window->max.y && window->min.y && !(flags & 0x80000)) {
            window->screen_pix.size_y = window->max.y;
            if (window->screen_pix.y < 0 || window->screen_pix.y > g_appWindowClientRect.bottom)
                window->screen_pix.y = 0;
        }
    }
}

// Recomputes the unit box of an app window from its pixel box, rounding to
// the nearest unit.
// Original: COMBATFS.EXE 0x00406920
// FUNCTION: COMBATFS 0x00406920
void UpdateAppWindowUnitBox(AWIND* window)
{
    if (!(window->window_flags & 0x100) && window->screen_pix.size_x > 1 &&
        window->screen_pix.size_y > 1) {
        window->screen_uni.x = (g_unitToPixelX / 2 +
            (window->screen_pix.x - g_appWindowClientRect.left) * 0x10000) / g_unitToPixelX;
        window->screen_uni.y = (g_unitToPixelY / 2 +
            (window->screen_pix.y - g_appWindowClientRect.top) * 0x10000) / g_unitToPixelY;
        window->screen_uni.size_x = (g_unitToPixelX / 2 + window->screen_pix.size_x * 0x10000) /
            g_unitToPixelX;
        window->screen_uni.size_y = (g_unitToPixelY / 2 + window->screen_pix.size_y * 0x10000) /
            g_unitToPixelY;
    }
}

// Applies the docking flags of an app window to its pixel position and keeps
// undocked windows below the 20 pixel title area.
// Original: COMBATFS.EXE 0x004074d0
// FUNCTION: COMBATFS 0x004074d0
void AlignAppWindowPosition(AWIND* window)
{
    unsigned long flags = window->window_flags;
    if (flags & 0x2000000)
        window->screen_pix.y = 0;
    else if (flags & 0x4000000)
        window->screen_pix.y = g_appWindowClientRect.bottom - window->screen_pix.size_y;
    else if (flags & 0x200000)
        window->screen_pix.y = (g_appWindowClientRect.bottom - window->screen_pix.size_y) / 2;
    if (flags & 0x800000)
        window->screen_pix.x = 0;
    else if (flags & 0x1000000)
        window->screen_pix.x = g_appWindowClientRect.right - window->screen_pix.size_x;
    else if (flags & 0x400000)
        window->screen_pix.x = (g_appWindowClientRect.right - window->screen_pix.size_x) / 2;
    if (!(flags & 0x2000000) && window->screen_pix.y < 20)
        window->screen_pix.y = 20;
    if (!(flags & 0x800000) && window->screen_pix.x < 0)
        window->screen_pix.x = 0;
}

// Original: COMBATFS.EXE 0x00407590
// FUNCTION: COMBATFS 0x00407590
void* AccumulateWindowLayoutSize(void* record, void* context)
{
    WindowLayoutMemberPrefix* member = (WindowLayoutMemberPrefix*)record;
    WindowLayoutRecord* layout = (WindowLayoutRecord*)context;
    layout->image.dim.x = max(layout->image.dim.x, member->window->offscreen.dim.x);
    layout->image.dim.y = max(layout->image.dim.y, member->window->offscreen.dim.y);
    return NULL;
}

// Original: COMBATFS.EXE 0x004075d0
// FUNCTION: COMBATFS 0x004075d0
void* BindWindowLayoutImage(void* record, void* context)
{
    WindowLayoutMemberPrefix* member = (WindowLayoutMemberPrefix*)record;
    WindowLayoutRecord* layout = (WindowLayoutRecord*)context;
    AppWindowData* data = (AppWindowData*)member->window->api_data;
    member->window->offscreen.format = layout->image.format;
    member->window->offscreen.image = layout->image.image;
    member->window->offscreen.pitch = layout->image.pitch;
    member->window->offscreen.rowtbl = layout->image.rowtbl;
    member->window->offscreen.len = layout->image.len;
    data->bitmap = layout->bitmap;
    data->generation = (unsigned)-1;
    BITMAP bitmap;
    GetObjectA(layout->bitmap, sizeof(bitmap), &bitmap);
    data->pixels = (char*)bitmap.bmBits;
    data->pitch = bitmap.bmWidthBytes;
    return NULL;
}
