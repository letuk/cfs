#include "app_window_internal.h"
#include "window_mode.h"

// GLOBAL: COMBATFS 0x0041e6c0
AppWindowPaletteCache g_windowPaletteCache;
// Original: COMBATFS.EXE 0x004178b0
// FUNCTION: COMBATFS 0x004178b0
const ULONG* GetAppWindowConvertedPalette(IMAGE* destination, AWIND* window)
{
    AppWindowData* data = (AppWindowData*)window->api_data;
    AppWindowPaletteCache* cache;
    if (data->paletteFlags & 2)
        cache = &g_windowPaletteCache;
    else
        cache = &g_windowPaletteCacheAlternate;
    if (cache->generation != g_displayGeneration || cache->format != destination->format) {
        cache->generation = g_displayGeneration;
        cache->format = destination->format;
        int index;
        HDC dc;
        RGBQUAD colors[256];
        GetAppWindowDC(window, &dc);
        GetDIBColorTable(dc, 0, 256, colors);
        ReleaseAppWindowDC(window, dc);
        // Each converted table returns directly in retail.
        if (cache->format == IMG_15_BIT) {
            for (index = 0; index < 256; ++index)
                cache->colors[index] = (((colors[index].rgbRed & ~7) << 5) |
                    (colors[index].rgbGreen & ~7)) << 2 | (colors[index].rgbBlue >> 3);
            return cache->colors;
        } else if (cache->format == IMG_16_BIT) {
            for (index = 0; index < 256; ++index)
                cache->colors[index] = (((colors[index].rgbRed & ~7) << 5) |
                    (colors[index].rgbGreen & ~3)) << 3 | (colors[index].rgbBlue >> 3);
            return cache->colors;
        } else if (cache->format == IMG_32_BIT) {
            for (index = 0; index < 256; ++index)
                cache->colors[index] = (colors[index].rgbRed << 16) | (colors[index].rgbGreen << 8) |
                    colors[index].rgbBlue;
        }
    }
    return cache->colors;
}
