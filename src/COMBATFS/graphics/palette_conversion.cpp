#include "palette_conversion.h"
#include "palette_state.h"
#include "modules/api_providers.h"
#include "ui/app_window_internal.h"
#include "ui/window_mode.h"
#include "memory/memory.h"
#include <string.h>

// Original ordered-dither data, not executable code. Thresholds are 0..50.
// GLOBAL: COMBATFS 0x004190e0
const BYTE g_indexedDitherThresholds[8][8] = {
    {0,38,9,47,2,40,11,50}, {25,12,35,22,27,15,37,24},
    {6,44,3,41,8,47,5,43}, {31,19,28,15,34,21,31,18},
    {1,39,11,49,0,39,10,48}, {27,14,36,23,26,13,35,23},
    {7,46,4,43,7,45,3,42}, {33,20,30,17,32,19,29,16}
};
// GLOBAL: COMBATFS 0x00419120
const BYTE g_trueColorDitherThresholds[4][4] = {
    {0,25,6,31}, {38,12,44,19}, {9,35,3,28}, {47,22,41,15}
};

// Original: COMBATFS.EXE 0x00410730
// FUNCTION: COMBATFS 0x00410730
void ConvertIndexedToPalette(const void* table, BYTE* destination, int destinationPitch,
    const void* pixels, int sourcePitch, int x, int y, int width, int height)
{
    const BYTE* lookup = (const BYTE*)table;
    // The lookup holds one 256-entry table per position in the 8x8 dither cell.
    int start = x;
    int right = width + x;
    int offset = y * sourcePitch + x;
    int end = height + y;
    const BYTE* source = (const BYTE*)pixels + offset;
    // Each pitch becomes the skip after processing a row.
    sourcePitch -= width;
    destinationPitch -= width;
    for (; y < end; ++y) {
        for (x = start; x < right; ++x)
            *destination++ = lookup[((y & 7) + (x & 7) * 8) * 256 + *source++];
        source += sourcePitch;
        destination += destinationPitch;
    }
}

// Reconstruction-only helper. Each channel selects one of six cube levels.
// VC5 shares the threshold load across all three inlined calls.
inline int DitherTrueColorChannel(int value, int row, int column)
{
    return value / 51 + (value % 51 > g_trueColorDitherThresholds[row & 3][column & 3]);
}

// Original: COMBATFS.EXE 0x00410090
// FUNCTION: COMBATFS 0x00410090
PaletteConversionCache* GetWindowPaletteConversion(AWIND* window)
{
    PaletteConversionCache* cache = window->window_flags & 0x8000 ?
        &g_paletteConversionCacheAlternate : &g_paletteConversionCache;
    if (cache->generation == g_displayGeneration && cache->format == window->offscreen.format && cache->lookup)
        return cache;
    HDC screen = GetDC(NULL);
    if (!g_halftonePalette)
        g_halftonePalette = CreateHalftonePalette(screen);
    ReleaseDC(NULL, screen);
    cache->generation = g_displayGeneration;
    cache->format = window->offscreen.format;
    memset(&g_paletteBitmapInfo, 0, sizeof(g_paletteBitmapInfo));
    g_paletteBitmapInfo.header.biSize = sizeof(BITMAPINFOHEADER);
    g_paletteBitmapInfo.header.biPlanes = 1;
    g_paletteBitmapInfo.header.biBitCount = 8;
    PALETTEENTRY entries[256];
    g_paletteBitmapInfo.header.biClrUsed = GetPaletteEntries(g_halftonePalette, 0, 256, entries);
    for (int color = 0; color < 256; ++color)
        g_paletteBitmapInfo.indices[color] = (WORD)color;
    BYTE cube[216];
    int red, green, blue;
    int index = 0;
    for (int blueIndex = 0; blueIndex < 6; ++blueIndex)
        for (int greenIndex = 0; greenIndex < 6; ++greenIndex)
            for (int redIndex = 0; redIndex < 6; ++redIndex)
                cube[index++] = (BYTE)GetNearestPaletteIndex(g_halftonePalette,
                    RGB(redIndex * 255 / 5, greenIndex * 255 / 5, blueIndex * 255 / 5));

    if (window->window_flags & 0x8000) {
        if (!cache->lookup)
            AllocateMemory(4, 65536, &cache->lookup, FALSE);
        if (cache->lookup) {
            // The masked 15/16-bit value keeps four bits per channel; the
            // dropped low bits of red and green select the 4x4 dither cell.
            if (window->offscreen.format == IMG_15_BIT) {
                for (int pixel = 0; pixel < 0x10000; ++pixel) {
                    int row = (pixel & 1) | ((pixel >> 4) & 2);
                    int column = (pixel & 0x400) | ((pixel >> 4) & 0x800);
                    column >>= 10;
                    red = ((pixel >> 11) & 15) * 255 / 15;
                    green = ((pixel >> 6) & 15) * 255 / 15;
                    blue = ((pixel >> 1) & 15) * 255 / 15;
                    ((BYTE*)cache->lookup)[pixel] =
                        cube[DitherTrueColorChannel(red, row, column) +
                            (DitherTrueColorChannel(green, row, column) +
                            DitherTrueColorChannel(blue, row, column) * 6) * 6];
                }
                cache->convert = Convert15BitToPalette;
            } else {
                for (int pixel = 0; pixel < 0x10000; ++pixel) {
                    int row = (pixel & 1) | ((pixel >> 4) & 2);
                    int column = (pixel & 0x40) | ((pixel >> 4) & 0x80);
                    column >>= 6;
                    red = ((pixel >> 12) & 15) * 255 / 15;
                    green = ((pixel >> 7) & 15) * 255 / 15;
                    blue = ((pixel >> 1) & 15) * 255 / 15;
                    ((BYTE*)cache->lookup)[pixel] =
                        cube[DitherTrueColorChannel(red, row, column) +
                            (DitherTrueColorChannel(green, row, column) +
                            DitherTrueColorChannel(blue, row, column) * 6) * 6];
                }
                cache->convert = Convert16BitToPalette;
            }
        }
    } else {
        HDC dc;
        RGBQUAD colors[256];
        GetAppWindowDC(window, &dc);
        GetDIBColorTable(dc, 0, 256, colors);
        ReleaseAppWindowDC(window, dc);
        if (!cache->lookup)
            AllocateMemory(4, 16384, &cache->lookup, FALSE);
        if (cache->lookup) {
            for (int x = 0; x < 8; ++x)
                for (int y = 0; y < 8; ++y)
                    for (int entry = 0; entry < 256; ++entry) {
                        red = colors[entry].rgbRed;
                        green = colors[entry].rgbGreen;
                        blue = colors[entry].rgbBlue;
                        int threshold = g_indexedDitherThresholds[x & 7][y & 7];
                        ((BYTE*)cache->lookup)[(x * 8 + y) * 256 + entry] =
                            cube[red / 51 + (red % 51 > threshold) +
                            (green / 51 + (green % 51 > threshold) +
                            (blue / 51 + (blue % 51 > threshold)) * 6) * 6];
                    }
            cache->convert = ConvertIndexedToPalette;
        }
    }
    return cache;
}

// Original: COMBATFS.EXE 0x004107e0
// FUNCTION: COMBATFS 0x004107e0
void Convert15BitToPalette(const void* table, BYTE* destination, int destinationPitch,
    const void* pixels, int sourcePitch, int x, int y, int width, int height)
{
    const BYTE* lookup = (const BYTE*)table;
    int alignment = x & 3;
    if (alignment) {
        width += alignment;
        x -= alignment;
    }
    // From here on the width counts groups of four pixels.
    width = (width + 3) >> 2;
    sourcePitch -= width * 8;
    destinationPitch -= width * 4;
    unsigned phase = 0;
    // Retail uses the reduced pitch even for the initial y offset.
    const ULONG* source = (const ULONG*)((const BYTE*)pixels + y * sourcePitch + x * 2);
    // Each group reads two pixel pairs; the dither phase alternates by row.
    for (int row = height; row > 0; --row) {
        for (int group = width; group > 0; --group) {
            ULONG pair = *source++ & 0x7bde7bde;
            *destination++ = lookup[(pair & 0xffff) + phase];
            *destination++ = lookup[(pair >> 16) + phase + 1];
            pair = *source++ & 0x7bde7bde;
            *destination++ = lookup[(pair & 0xffff) + phase + 0x20];
            *destination++ = lookup[(pair >> 16) + phase + 0x21];
        }
        phase ^= 0x400;
        if (!phase)
            phase ^= 0x8000;
        source = (const ULONG*)((const BYTE*)source + sourcePitch);
        destination += destinationPitch;
    }
}

// Original: COMBATFS.EXE 0x004108e0
// FUNCTION: COMBATFS 0x004108e0
void Convert16BitToPalette(const void* table, BYTE* destination, int destinationPitch,
    const void* pixels, int sourcePitch, int x, int y, int width, int height)
{
    const BYTE* lookup = (const BYTE*)table;
    int alignment = x & 3;
    if (alignment) {
        width += alignment;
        x -= alignment;
    }
    // From here on the width counts groups of four pixels.
    width = (width + 3) >> 2;
    sourcePitch -= width * 8;
    destinationPitch -= width * 4;
    unsigned phase = 0;
    // Retail uses the reduced pitch even for the initial y offset.
    const ULONG* source = (const ULONG*)((const BYTE*)pixels + y * sourcePitch + x * 2);
    // Each group reads two pixel pairs; the dither phase alternates by row.
    for (int row = height; row > 0; --row) {
        for (int group = width; group > 0; --group) {
            ULONG pair = *source++ & 0xf79ef79e;
            *destination++ = lookup[(pair & 0xffff) + phase];
            *destination++ = lookup[(pair >> 16) + phase + 1];
            pair = *source++ & 0xf79ef79e;
            *destination++ = lookup[(pair & 0xffff) + phase + 0x20];
            *destination++ = lookup[(pair >> 16) + phase + 0x21];
        }
        phase ^= 0x40;
        if (!phase)
            phase ^= 0x800;
        source = (const ULONG*)((const BYTE*)source + sourcePitch);
        destination += destinationPitch;
    }
}

// Original: COMBATFS.EXE 0x004109e0
// FUNCTION: COMBATFS 0x004109e0
void DrawPaletteWindowBitmap(AWIND* window, HDC destination, int x, int y, int width, int height,
    HDC source, int sourceX, int sourceY, int sourceWidth, int sourceHeight)
{
    HGDIOBJ bitmapHandle = GetCurrentObject(source, OBJ_BITMAP);
    PaletteConversionCache* cache = GetWindowPaletteConversion(window);
    BITMAP bitmap;
    GetObjectA(bitmapHandle, sizeof(bitmap), &bitmap);
    if (!g_paletteStretchBuffer || g_paletteStretchBufferSize < ((sourceWidth + 3) & ~3) * sourceHeight) {
        if (g_paletteStretchBuffer)
            FreeMemory(&g_paletteStretchBuffer);
        g_paletteStretchBufferSize = ((sourceWidth + 3) & ~3) * sourceHeight;
        AllocateMemory(4, g_paletteStretchBufferSize, &g_paletteStretchBuffer, FALSE);
    }
    if (g_paletteStretchBuffer && cache && bitmap.bmBits && !(window->window_flags & 0x200)) {
        if (sourceWidth >= bitmap.bmWidth - sourceX)
            sourceWidth = bitmap.bmWidth - sourceX;
        if (sourceHeight >= bitmap.bmHeight - sourceY)
            sourceHeight = bitmap.bmHeight - sourceY;
        cache->convert(cache->lookup, (BYTE*)g_paletteStretchBuffer, (sourceWidth + 3) & ~3,
            bitmap.bmBits, bitmap.bmWidthBytes, sourceX, sourceY, sourceWidth, sourceHeight);
        g_paletteBitmapInfo.header.biWidth = sourceWidth;
        g_paletteBitmapInfo.header.biHeight = -sourceHeight;
        StretchDIBits(destination, x, y, width, height, 0, 0, sourceWidth, sourceHeight,
            g_paletteStretchBuffer, (BITMAPINFO*)&g_paletteBitmapInfo, DIB_PAL_COLORS, SRCCOPY);
    } else {
        StretchBlt(destination, x, y, width, height, source, sourceX, sourceY, sourceWidth, sourceHeight, SRCCOPY);
    }
}
