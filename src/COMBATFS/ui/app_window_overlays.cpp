#include "graphics/graphics_overlay.h"
#include "app_window_internal.h"
#include "graphics/graphics_release.h"
#include "graphics/graphics_surfaces.h"
#include "application/events.h"

// Original: COMBATFS.EXE 0x00416d70
// FUNCTION: COMBATFS 0x00416d70
void TransferWindowOverlays(HRGN region)
{
    struct {
        RGNDATAHEADER header;
        RECT rectangles[200];
    } damage;
    // Retail reuses both rectangles for the active graphics window below.
    RECT area;
    RECT local;
    damage.header.nCount = 0;
    GetRegionData(region, sizeof(damage), (RGNDATA*)&damage);
    if (!damage.header.nCount) return;
    IMAGE image;
    image.dim.x = g_displayWidth;
    image.dim.y = g_displayHeight;
    image.image = NULL;
    for (HWND child = GetWindow(GetWindow(g_mainWindow, GW_CHILD), GW_HWNDLAST); child;
        child = GetWindow(child, GW_HWNDPREV)) {
        AWIND* window = (AWIND*)GetWindowLongA(child, GWL_USERDATA);
        if (!window || (window->window_flags & 0x100) ||
            !(window->window_flags & 0x80000000) || window->offscreen_num || !window->api_data)
            continue;
        AppWindowData* data = (AppWindowData*)window->api_data;
        for (int i = 0; i < (int)damage.header.nCount; ++i) {
            if (!IntersectRect(&area, &data->screenRect, &damage.rectangles[i])) continue;
            if (!image.image && !LockGraphicsSurface(g_backSurface, &image)) return;
            LONG originX = data->screenRect.left;
            LONG originY = data->screenRect.top;
            local.left = area.left - originX;
            local.top = area.top - originY;
            local.right = area.right - originX;
            local.bottom = area.bottom - originY;
            // The intersection's top-left corner is the destination position.
            CompositeAppWindowImage(window, &image, (POINT*)&area, &window->offscreen, &local);
        }
    }
    if (image.image) UnlockGraphicsSurface(g_backSurface);
    if (g_activeGraphicsWindow && (g_displayCapabilities & 4)) {
        GetWindowRect(g_activeGraphicsWindow, &area);
        local = area;
        MapWindowPoints(NULL, g_mainWindow, (POINT*)&local, 2);
        HDC desktop = GetDC(NULL);
        HDC destination;
        g_backSurface->GetDC(&destination);
        BitBlt(destination, local.left, local.top, local.right - local.left,
            local.bottom - local.top, desktop, area.left, area.top, SRCCOPY);
        g_backSurface->ReleaseDC(destination);
        ReleaseDC(NULL, desktop);
    }
}
