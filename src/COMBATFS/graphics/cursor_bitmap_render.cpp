#include "cursor_bitmap.h"
#include "memory/memory.h"

// Original: COMBATFS.EXE 0x004160d0
// FUNCTION: COMBATFS 0x004160d0
void ConvertCursorPalette(CursorBitmap* bitmap, IMG_FORMAT format)
{
    if (!bitmap || (format != IMG_32_BIT && format != IMG_16_BIT && format != IMG_15_BIT))
        return;
    switch (format) {
    default:
    {
        // Unreachable after the format check above; retail keeps it.
        for (int n = 0; n < 256; ++n)
            bitmap->convertedPalette[n] = 0;
        return;
    }
    case IMG_32_BIT:
    {
        bitmap->convertedFormat = IMG_32_BIT;
        for (unsigned k = 0; k < 256; ++k) {
            RGBQUAD& color = bitmap->palette[k];
            bitmap->convertedPalette[k] = (color.rgbRed << 16) | (color.rgbGreen << 8) | color.rgbBlue;
        }
        return;
    }
    case IMG_16_BIT:
    {
        bitmap->convertedFormat = IMG_16_BIT;
        for (unsigned j = 0; j < 256; ++j) {
            RGBQUAD& color = bitmap->palette[j];
            bitmap->convertedPalette[j] = ((color.rgbGreen & ~3) |
                ((color.rgbRed & ~7) << 5)) << 3 | (color.rgbBlue >> 3);
        }
        return;
    }
    case IMG_15_BIT:
    {
        bitmap->convertedFormat = IMG_15_BIT;
        for (unsigned i = 0; i < 256; ++i) {
            RGBQUAD& color = bitmap->palette[i];
            bitmap->convertedPalette[i] = (((color.rgbRed & ~7) << 5) |
                (color.rgbGreen & ~7)) << 2 | (color.rgbBlue >> 3);
        }
        return;
    }
    }
}

// Original: COMBATFS.EXE 0x00416350
// FUNCTION: COMBATFS 0x00416350
void DrawCursorBitmap(CursorBitmap* bitmap)
{
    if (!bitmap || !bitmap->cursor || !bitmap->bitmap) return;
    FillMemoryBlock(bitmap->image.image, 2, bitmap->image.len);
    HDC screen = GetDC(NULL);
    HDC dc = CreateCompatibleDC(screen);
    HGDIOBJ previous = SelectObject(dc, bitmap->bitmap);
    SetTextColor(dc, RGB(255,255,255));
    SetBkColor(dc, RGB(0,0,0));
    DrawIconEx(dc, 0, 0, bitmap->cursor, 0, 0, 0, NULL, DI_NORMAL);
    SelectObject(dc, previous);
    DeleteDC(dc);
    ReleaseDC(NULL, screen);
}

// Original: COMBATFS.EXE 0x004163f0
// FUNCTION: COMBATFS 0x004163f0
void SetCursorBitmapCursor(CursorBitmap* bitmap, HCURSOR cursor)
{
    if (!bitmap || !bitmap->bitmap || bitmap->cursor == cursor) return;
    bitmap->cursor = cursor;
    if (cursor) {
        ICONINFO info;
        GetIconInfo(cursor, &info);
        if (info.hbmMask) DeleteObject(info.hbmMask);
        if (info.hbmColor) DeleteObject(info.hbmColor);
        bitmap->hotspot.x = info.xHotspot;
        bitmap->hotspot.y = info.yHotspot;
        DrawCursorBitmap(bitmap);
    } else {
        bitmap->hotspot.x = 0;
        bitmap->hotspot.y = 0;
    }
}
