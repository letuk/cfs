#include "main_window.h"
#include "window_mode.h"
#include "graphics/display.h"
#include "graphics/graphics_adapters.h"

// GLOBAL: COMBATFS 0x0041c930
BOOL g_systemColorsReplaced = FALSE;
// GLOBAL: COMBATFS 0x0041c938
COLORREF g_savedSystemColors[SYSTEM_COLOR_COUNT] = {0};
// GLOBAL: COMBATFS 0x0041baa8
COLORREF g_fullscreenSystemColors[SYSTEM_COLOR_COUNT] = {
    0x00a0b8c8, 0x00c7ddec, 0x00c7ddec, 0x00c7ddec, 0x00c7ddec,
    0x00c7ddec, 0x00c7ddec, 0x00000000, 0x00000000, 0x00000000,
    0x00ffffff, 0x00000000, 0x00c7ddec, 0x00d8f8ff, 0x00000000,
    0x00c7ddec, 0x00a0b8c8, 0x00a0b8c8, 0x00000000, 0x00000000,
    0x00d8f8ff, 0x00a0b8c8, 0x00d8f8ff, 0x00000000, 0x00d8f8ff};

// The retail color loop ends at the address of the saved window style.
// GLOBAL: COMBATFS 0x0041c99c
LONG g_savedWindowStyle = 0;

// GLOBAL: COMBATFS 0x0041c9a0
int g_displayChangeDepth = 0;
// Swaps the system colors for the application's palette-friendly scheme in
// full screen mode on a single monitor, and restores the saved colors.
// Original: COMBATFS.EXE 0x00402a00
// FUNCTION: COMBATFS 0x00402a00
void SetFullscreenSystemColors(BOOL enable)
{
    int elements[SYSTEM_COLOR_COUNT];
    int index;

    if (!g_fullscreenMode) enable = FALSE;
    if (g_displayMonitorCount > 1) enable = FALSE;
    for (index = 0; index < SYSTEM_COLOR_COUNT; ++index)
        elements[index] = index;
    if (!enable && g_systemColorsReplaced) {
        SetSysColors(SYSTEM_COLOR_COUNT, elements, g_savedSystemColors);
        g_systemColorsReplaced = FALSE;
    }
    if (enable) {
        if (!g_systemColorsReplaced) {
            for (index = 0; index < SYSTEM_COLOR_COUNT; ++index)
                g_savedSystemColors[index] = GetSysColor(index);
        }
        SetSysColors(SYSTEM_COLOR_COUNT, elements, g_fullscreenSystemColors);
        g_systemColorsReplaced = TRUE;
    }
}
