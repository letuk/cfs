#include "graphics_surfaces.h"
#include "graphics_capabilities.h"

// Original: COMBATFS.EXE 0x00415770
// FUNCTION: COMBATFS 0x00415770
void SetGraphicsPalette(PALETTEENTRY* entries)
{
    int width, height, bits;
    GetGraphicsDisplayMode(&width, &height, &bits);
    if (g_directDraw && g_primarySurface && g_fullscreenMode && bits == 8 &&
        (g_displayCapabilities & 1) && !(g_displayCapabilities & 2)) {
        if (!g_surfacePalette)
            g_directDraw->CreatePalette(DDPCAPS_8BIT, entries, &g_surfacePalette, NULL);
        else
            g_surfacePalette->SetEntries(0, 0, 256, entries);
        g_primarySurface->SetPalette(g_surfacePalette);
    }
}

// Original: COMBATFS.EXE 0x00415c90
// FUNCTION: COMBATFS 0x00415c90
BOOL FillGraphicsSurface(IDirectDrawSurface* surface, RECT* rectangle, DWORD color)
{
    DDBLTFX effect;
    effect.dwSize = sizeof(effect);
    effect.dwFillColor = color;
    HRESULT result = surface->Blt(rectangle, NULL, NULL, DDBLT_COLORFILL | DDBLT_WAIT, &effect);
    return result == DD_OK;
}
