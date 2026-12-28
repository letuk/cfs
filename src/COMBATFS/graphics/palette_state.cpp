#include "palette_state.h"
// Preserve the VC5 declaration set used for color table selection.
#include "images.h"
#include "input/keyboard_state.h"
#include "ui/app_window_internal.h"
#include "display.h"
#include "graphics_capabilities.h"
#include "ui/window_mode.h"
#include "application/events.h"
#include "memory/memory.h"
#include "graphics_surfaces.h"
// The original include set is unknown. With the project headers alone, VC5
// schedules the luminance terms of RebuildTransformedPalette differently
// from retail; the declarations from <stdio.h> reproduce the retail order.
#include <stdio.h>

// Alternative DIB color table for app windows. The retail executable only
// reads the flag and the table, so the standard tables are always selected.
// GLOBAL: COMBATFS 0x0041e3a0
PaletteModeState g_paletteMode = {FALSE, FALSE};

// Original: COMBATFS.EXE 0x0040fc00
// FUNCTION: COMBATFS 0x0040fc00
void GetApplicationPalette(RGB* colors)
{
    for (int index = 0; index < 256; ++index) {
        colors[index].red = g_graphicsPalette.colors[index].peRed;
        colors[index].green = g_graphicsPalette.colors[index].peGreen;
        colors[index].blue = g_graphicsPalette.colors[index].peBlue;
    }
}

// Original: COMBATFS.EXE 0x0040fc30
// FUNCTION: COMBATFS 0x0040fc30
void SetApplicationPalette(RGB* display, RGB* base)
{
    ++g_displayGeneration;
    // The ten static colors at each end follow the current display palette.
    for (int index = 0; index < 10; ++index) {
        g_dibColorTable[index].rgbRed = g_basePalette.colors[index].peRed = g_graphicsPalette.colors[index].peRed;
        g_dibColorTable[index].rgbGreen = g_basePalette.colors[index].peGreen = g_graphicsPalette.colors[index].peGreen;
        g_dibColorTable[index].rgbBlue = g_basePalette.colors[index].peBlue = g_graphicsPalette.colors[index].peBlue;
        g_dibColorTable[255 - index].rgbRed = g_basePalette.colors[255 - index].peRed = g_graphicsPalette.colors[255 - index].peRed;
        g_dibColorTable[255 - index].rgbGreen = g_basePalette.colors[255 - index].peGreen = g_graphicsPalette.colors[255 - index].peGreen;
        g_dibColorTable[255 - index].rgbBlue = g_basePalette.colors[255 - index].peBlue = g_graphicsPalette.colors[255 - index].peBlue;
    }
    if (display) {
        for (int index = 10; index < 246; ++index) {
            g_graphicsPalette.colors[index].peRed = display[index].red;
            g_graphicsPalette.colors[index].peGreen = display[index].green;
            g_graphicsPalette.colors[index].peBlue = display[index].blue;
            g_graphicsPalette.colors[index].peFlags = PC_RESERVED;
            g_basePalette.colors[index].peRed = base[index].red;
            g_basePalette.colors[index].peGreen = base[index].green;
            g_basePalette.colors[index].peBlue = base[index].blue;
            g_basePalette.colors[index].peFlags = PC_RESERVED;
            g_dibColorTable[index].rgbRed = display[index].red;
            g_dibColorTable[index].rgbGreen = display[index].green;
            g_dibColorTable[index].rgbBlue = display[index].blue;
        }
        RebuildTransformedPalette();
        SetGraphicsPalette(g_graphicsPalette.colors);
    }
}

// Original: COMBATFS.EXE 0x0040fd60
// FUNCTION: COMBATFS 0x0040fd60
void SetPaletteDimmed(BOOL dimmed)
{
    ++g_displayGeneration;
    SetHardwarePresentationActive(!dimmed);
    HDC dc = GetDC(g_mainWindow);
    int rasterCaps = GetDeviceCaps(dc, RASTERCAPS);
    ReleaseDC(g_mainWindow, dc);
    if (rasterCaps & RC_PALETTE) {
        g_paletteMode.dimmed = dimmed;
        RebuildTransformedPalette();
        if (!dimmed) {
            dc = GetDC(g_mainWindow);
            SelectPalette(dc, g_systemPalette, FALSE);
            RealizePalette(dc);
            ReleaseDC(g_mainWindow, dc);
        }
        RedrawWindow(g_mainWindow, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
    } else {
        g_paletteMode.dimmed = FALSE;
        ReleasePaletteCaches();
    }
    if (dimmed)
        DispatchApplicationEvent(0x100f8, 0);
    else
        DispatchApplicationEvent(0x100f9, 0);
}

// Original: COMBATFS.EXE 0x0040fe40
// FUNCTION: COMBATFS 0x0040fe40
void RebuildTransformedPalette()
{
    for (int index = 0; index < 256; ++index) {
        int red = g_basePalette.colors[index].peRed;
        int green = g_basePalette.colors[index].peGreen;
        int blue = g_basePalette.colors[index].peBlue;
        if (g_paletteMode.dimmed) {
            blue = (red * 299 + green * 587 + blue * 114) / 1000 / 2;
            red = green = blue;
        } else if ((index >= 10 && index <= 105) || (index >= 118 && index < 246)) {
            int luminance = (red * 299 + green * 587 + blue * 114) / 1000;
            red = luminance * 210 / 255;
            green = luminance * 53 / 255;
            blue = 0;
        }
        g_transformedPalette[index].rgbRed = (BYTE)red;
        g_transformedPalette[index].rgbGreen = (BYTE)green;
        g_transformedPalette[index].rgbBlue = (BYTE)blue;
    }
}

// Original: COMBATFS.EXE 0x004106e0
// FUNCTION: COMBATFS 0x004106e0
void ReleasePaletteCaches()
{
    FreeMemory(&g_paletteConversionCache.lookup);
    FreeMemory(&g_paletteConversionCacheAlternate.lookup);
    FreeMemory(&g_sparePaletteCache.lookup);
    FreeMemory(&g_paletteStretchBuffer);
    if (g_halftonePalette) {
        DeleteObject(g_halftonePalette);
        g_halftonePalette = NULL;
    }
}

// Brings the DIB color table of an app window up to date after a palette or
// display change. Flag 4 marks windows whose image needs a palette-matched
// copy on a palettized display.
// Original: COMBATFS.EXE 0x0040ff70
// FUNCTION: COMBATFS 0x0040ff70
void SelectAppWindowColorTable(AWIND* window)
{
    AppWindowData* data = (AppWindowData*)window->api_data;
    int width;
    int height;
    int bits;

    if (data->generation == g_displayGeneration)
        return;
    data->generation = g_displayGeneration;
    GetGraphicsDisplayMode(&width, &height, &bits);
    if (g_displayCapabilities & 4) {
        HDC dc = GetDC(NULL);
        bits = GetDeviceCaps(dc, BITSPIXEL) * GetDeviceCaps(dc, PLANES);
        ReleaseDC(NULL, dc);
    }
    if (bits <= 8) {
        switch (window->offscreen.format) {
        case IMG_8_BIT_INDEXED:
            data->paletteFlags |= 4;
            break;
        case IMG_15_BIT:
        case IMG_16_BIT:
            data->paletteFlags |= 4;
            break;
        default:
            data->paletteFlags &= ~4;
            break;
        }
    } else {
        data->paletteFlags &= ~4;
    }
    if (!(data->paletteFlags & 2) && !(window->window_flags & 0x8000)) {
        if (g_paletteMode.alternateDibColorTableActive)
            SetDIBColorTable(data->dc, 0, 256, g_alternateDibColorTable);
        else if (window->window_flags & 0x200)
            SetDIBColorTable(data->dc, 0, 256, g_transformedPalette);
        else
            SetDIBColorTable(data->dc, 0, 256, g_dibColorTable);
    }
}
