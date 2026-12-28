#include "app_window_backing.h"
#include "window_regions.h"
#include "graphics/graphics_window_surface.h"
#include "input/mouse_sense_internal.h"
#include "app_window_internal.h"
#include "graphics/graphics_capabilities.h"
#include "graphics/graphics_release.h"
#include "graphics/display.h"
#include "memory/memory.h"
#include <string.h>

// Native DIB union: indexed RGBQUADs or BI_BITFIELDS masks occupy the same
// verified 1024-byte storage after BITMAPINFOHEADER.
struct WindowBitmapInfo
{
    BITMAPINFOHEADER header;
    union { RGBQUAD colors[256]; DWORD masks[256]; };
};
typedef char VerifyWindowBitmapInfo[sizeof(WindowBitmapInfo) == 0x428 ? 1 : -1];

// Original: COMBATFS.EXE 0x00407650
// FUNCTION: COMBATFS 0x00407650
void* ResizeWindowMouseSense(void* record, void* context)
{
    UpdateMouseSense((AWIND*)context, ((MouseSenseRecord*)record)->mouse);
    return NULL;
}

// Original: COMBATFS.EXE 0x00406b30
// FUNCTION: COMBATFS 0x00406b30
void ResizeAppWindowBacking(AWIND* window, BOOL notify)
{
    AppWindowData* data = (AppWindowData*)window->api_data;
    RECT client;
    GetClientRect(data->child, &client);
    if (client.right < 0 || client.bottom < 0)
        return;
    IMAGE* offscreen = &window->offscreen;
    ULONG oldPitch = offscreen->pitch;
    PIXPOINT oldSize = window->offscreen.dim;
    IMG_FORMAT oldFormat = offscreen->format;
    int width = client.right - client.left;
    int height = client.bottom - client.top;
    ULONG flags = window->window_flags;
    if (flags & 0x10000) { width /= 2; height /= 2; }
    window->offscreen.dim.x = width;
    window->offscreen.dim.y = height;
    window->blit_size.x = width;
    window->blit_size.y = height;
    if (window->min.x && width < window->min.x)
        window->blit_size.x = window->offscreen.dim.x = window->min.x;
    if (window->max.x && window->offscreen.dim.x > window->max.x)
        window->blit_size.x = window->offscreen.dim.x = window->max.x;
    if (window->min.y && height < window->min.y)
        window->blit_size.y = window->offscreen.dim.y = window->min.y;
    if (window->max.y && window->offscreen.dim.y > window->max.y)
        window->blit_size.y = window->offscreen.dim.y = window->max.y;
    if (window->viewblock && window->window_type != WINDOW_TYPE_PANEL) {
        if (!(window->offscreen.dim.x & 1)) ++window->offscreen.dim.x;
        if (!(window->offscreen.dim.y & 1)) ++window->offscreen.dim.y;
        if (g_directDraw && !(flags & 0x40000000)) {
            int displayWidth, displayHeight, bits;
            GetGraphicsDisplayMode(&displayWidth, &displayHeight, &bits);
            if (g_fullscreenMode) {
                displayWidth = min(displayWidth, g_displayWidth);
                displayHeight = min(displayHeight, g_displayHeight);
            } else {
                displayWidth = min(displayWidth, g_appWindowClientRect.right - g_appWindowClientRect.left);
                displayHeight = min(displayHeight, g_appWindowClientRect.bottom - g_appWindowClientRect.top);
            }
            if (window->offscreen.dim.x > displayWidth) window->blit_size.x = window->offscreen.dim.x = displayWidth;
            if (window->offscreen.dim.y > displayHeight) window->blit_size.y = window->offscreen.dim.y = displayHeight;
        }
    }
    // A nonzero offscreen number identifies a shared layout. Retail checks
    // this same number again after the callbacks when binding its members.
    WindowLayoutRecord* layout;
    IMAGE* image;
    HBITMAP* bitmap;
    if (window->offscreen_num) {
        int parentWidth = g_appWindowClientRect.right - g_appWindowClientRect.left;
        int parentHeight = g_appWindowClientRect.bottom - g_appWindowClientRect.top;
        layout = (WindowLayoutRecord*)FindRecord(&g_windowLayoutRecords, 0, &window->offscreen_num, 4, FALSE);
        if (!layout) return;
        image = &layout->image;
        oldSize = layout->image.dim;
        oldPitch = layout->image.pitch;
        oldFormat = image->format;
        layout->image.dim.x = 0; layout->image.dim.y = 0;
        VisitRecords(&layout->members, layout, AccumulateWindowLayoutSize);
        bitmap = &layout->bitmap;
        if (layout->image.dim.x > parentWidth * 75 / 100 && layout->image.dim.y > parentHeight * 75 / 100) {
            layout->image.dim.x = max(layout->image.dim.x, parentWidth);
            layout->image.dim.y = max(layout->image.dim.y, parentHeight);
        }
    } else {
        image = offscreen;
        bitmap = &data->bitmap;
    }
    WindowBitmapInfo info;
    info.header.biSize = sizeof(BITMAPINFOHEADER);
    info.header.biPlanes = 1;
    info.header.biCompression = BI_RGB;
    info.header.biSizeImage = 0;
    info.header.biClrUsed = 0;
    info.header.biClrImportant = 0;
    memset(info.colors, 0, sizeof(info.colors));
    if (window->window_type == WINDOW_TYPE_VIEW && window->viewblock) {
        int displayWidth, displayHeight, bits;
        GetGraphicsDisplayMode(&displayWidth, &displayHeight, &bits);
        if (bits <= 8)
            image->format = IMG_15_BIT;
        else if (bits == 15)
            image->format = IMG_15_BIT;
        else if (bits == 16)
            image->format = IMG_16_BIT;
        else
            image->format = IMG_15_BIT;
    }

    int bytesPerPixel;
    if (image->format == IMG_32_BIT) {
        info.header.biBitCount = 32;
        bytesPerPixel = 4;
    } else if (image->format == IMG_24_BIT) {
        info.header.biBitCount = 24;
        bytesPerPixel = 3;
    } else if (image->format == IMG_16_BIT) {
        info.header.biBitCount = 16;
        info.header.biCompression = BI_BITFIELDS;
        info.masks[0] = 0xf800;
        info.masks[1] = 0x7e0;
        info.masks[2] = 0x1f;
        bytesPerPixel = 2;
    } else if (image->format == IMG_15_BIT) {
        info.header.biBitCount = 16;
        bytesPerPixel = 2;
    } else {
        image->format = IMG_8_BIT_INDEXED;
        info.header.biBitCount = 8;
        bytesPerPixel = 1;
    }
    info.header.biWidth = (image->dim.x + 3) & ~3;
    info.header.biHeight = -image->dim.y;
    image->pitch = ((image->dim.x + 3) & ~3) * bytesPerPixel;
    if (image->pitch != oldPitch || image->dim.y != oldSize.y || image->format != oldFormat) {
        image->len = image->pitch * image->dim.y;
        if (image->image) { DeleteObject(*bitmap); image->image = NULL; }
        *bitmap = CreateDIBSection(data->windowDC, (BITMAPINFO*)&info, DIB_RGB_COLORS,
            (void**)&image->image, NULL, 0);
        data->pixels = image->image;
        data->pitch = image->pitch;
        memset(image->image, 0, image->len);
        if (image->rowtbl) FreeMemory((void**)&image->rowtbl);
        AllocateMemory(1, image->dim.y * sizeof(char*), (void**)&image->rowtbl, FALSE);
        char* row = image->image;
        for (int y = 0; y < image->dim.y; row += image->pitch)
            image->rowtbl[y++] = row;
        data->generation = (unsigned)-1;
    }
    if (g_directDraw && window->service_function && window->offscreen_num &&
        (!g_backSurface || image->pitch != oldPitch || image->dim.y != oldSize.y || image->format != oldFormat)) {
        window->service_function(SERVICE_SET_IMAGE, window, 0, NULL);
        if (g_backSurface) g_backSurface->Release();
        g_backSurface = CreateAppWindowSurface(info.header.biWidth, -info.header.biHeight);
    }
    if (window->service_function && window->offscreen_num) {
        BOOL usedSurface = FALSE;
        if (g_directDraw && g_direct3D && g_backSurface)
            image->surface = g_backSurface;
        else
            image->surface = NULL;
        if (notify) window->service_function(SERVICE_SET_IMAGE, window, 0, NULL);
        window->service_function(SERVICE_SET_IMAGE, window, (ULONG)image, &usedSurface);
        image->surface = NULL;
        if (!usedSurface && g_backSurface) { g_backSurface->Release(); g_backSurface = NULL; }
    }
    if (window->offscreen_num) VisitRecords(&layout->members, layout, BindWindowLayoutImage);
    if (!(window->window_flags & 0x90400)) {
        data->imageToClientX = data->imageToClientY = data->clientToImageX = data->clientToImageY = 0x10000;
    } else {
        data->imageToClientX = (client.right * 0x10000 + 0x8000) / window->blit_size.x;
        data->imageToClientY = (client.bottom * 0x10000 + 0x8000) / window->blit_size.y;
        data->clientToImageX = (window->blit_size.x * 0x10000 + 0x8000) / client.right;
        data->clientToImageY = (window->blit_size.y * 0x10000 + 0x8000) / client.bottom;
    }
    UpdateAppWindowRegion(window);
    if (data->mouseRectangles.count) VisitRecords(&data->mouseRectangles, window, ResizeWindowMouseSense);
}
