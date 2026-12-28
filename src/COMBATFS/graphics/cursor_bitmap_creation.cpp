#include "cursor_bitmap.h"
#include "memory/memory.h"

// Original: COMBATFS.EXE 0x00415f20
// FUNCTION: COMBATFS 0x00415f20
int CreateCursorBitmap(CursorBitmap** output)
{
    if (!output) return -1;
    CursorBitmap* bitmap = NULL;
    int result = AllocateMemory(1, sizeof(CursorBitmap), (void**)&bitmap, FALSE);
    if (!result) {
        bitmap->convertedFormat = IMG_MAX;
        for (unsigned i = 0; i < 256; ++i) {
            bitmap->palette[i].rgbRed = 0;
            bitmap->palette[i].rgbGreen = 0;
            bitmap->palette[i].rgbBlue = 0;
            bitmap->palette[i].rgbReserved = 0;
            bitmap->convertedPalette[i] = 0;
        }
        bitmap->palette[0].rgbRed = 0;
        bitmap->palette[0].rgbGreen = 0;
        bitmap->palette[0].rgbBlue = 0;
        bitmap->palette[1].rgbRed = 255;
        bitmap->palette[1].rgbGreen = 0;
        bitmap->palette[1].rgbBlue = 0;
        bitmap->palette[2].rgbRed = 0;
        bitmap->palette[2].rgbGreen = 255;
        bitmap->palette[2].rgbBlue = 0;
        bitmap->palette[3].rgbRed = 255;
        bitmap->palette[3].rgbGreen = 255;
        bitmap->palette[3].rgbBlue = 255;
        bitmap->hotspot.x = 0;
        bitmap->hotspot.y = 0;
        bitmap->currentRect.left = 0;
        bitmap->currentRect.top = 0;
        bitmap->currentRect.right = 0;
        bitmap->currentRect.bottom = 0;
        bitmap->previousRect.left = 0;
        bitmap->previousRect.top = 0;
        bitmap->previousRect.right = 0;
        bitmap->previousRect.bottom = 0;
        bitmap->cursor = NULL;
        bitmap->bitmap = NULL;
        result = InitializeCursorBitmapImage(bitmap);
    }
    if (result && bitmap) {
        if (bitmap->bitmap) DeleteObject(bitmap->bitmap);
        FreeMemory((void**)&bitmap);
    }
    *output = bitmap;
    return result;
}

// Original: COMBATFS.EXE 0x004161e0
// FUNCTION: COMBATFS 0x004161e0
int InitializeCursorBitmapImage(CursorBitmap* bitmap)
{
    if (!bitmap || bitmap->bitmap) return -1;
    int result = 0;
    void* bits = NULL;
    bitmap->image.format = IMG_MAX;
    bitmap->image.dim.x = 0;
    bitmap->image.dim.y = 0;
    bitmap->image.pitch = 0;
    bitmap->image.rowtbl = NULL;
    bitmap->image.len = 0;
    bitmap->image.image = NULL;
    bitmap->image.surface = NULL;
    struct {
        BITMAPINFOHEADER header;
        RGBQUAD colors[256];
    } info;
    HDC dc = GetDC(NULL);
    info.header.biSize = sizeof(BITMAPINFOHEADER);
    info.header.biPlanes = 1;
    info.header.biCompression = BI_RGB;
    info.header.biSizeImage = 0;
    info.header.biBitCount = 8;
    info.header.biWidth = 32;
    info.header.biHeight = -32;
    info.header.biClrUsed = 256;
    info.header.biClrImportant = 256;
    // Retail leaves the two pixels-per-meter fields unspecified.
    for (unsigned i = 0; i < 256; ++i) {
        info.colors[i].rgbRed = bitmap->palette[i].rgbRed;
        info.colors[i].rgbGreen = bitmap->palette[i].rgbGreen;
        info.colors[i].rgbBlue = bitmap->palette[i].rgbBlue;
        info.colors[i].rgbReserved = 0;
    }
    HBITMAP handle = CreateDIBSection(dc, (BITMAPINFO*)&info, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!handle) result = -1;
    else {
        bitmap->image.format = IMG_8_BIT_INDEXED;
        bitmap->image.dim.x = 32;
        bitmap->image.dim.y = 32;
        bitmap->image.pitch = 32;
        bitmap->image.rowtbl = NULL;
        bitmap->image.len = 1024;
        bitmap->image.image = (char*)bits;
        bitmap->image.surface = NULL;
    }
    // Retail releases the bitmap again whenever a failure is recorded.
    if (result && handle) {
        DeleteObject(handle);
        handle = NULL;
    }
    bitmap->bitmap = handle;
    if (dc) ReleaseDC(NULL, dc);
    return result;
}
