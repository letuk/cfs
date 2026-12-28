#include "graphics/graphics_overlay.h"
#include "app_window_internal.h"
#include "graphics/indexed_blits.h"

// GLOBAL: COMBATFS 0x0041eac8
AppWindowPaletteCache g_windowPaletteCacheAlternate;

// Original: COMBATFS.EXE 0x00416b20
// FUNCTION: COMBATFS 0x00416b20
void CompositeAppWindowImage(AWIND* window, IMAGE* destination, const POINT* position,
    IMAGE* source, const RECT* sourceRectangle)
{
    int x, y, width, height;
    int sourceX, sourceY;
    sourceX = sourceRectangle->left;
    sourceY = sourceRectangle->top;
    width = sourceRectangle->right - sourceX;
    height = sourceRectangle->bottom - sourceY;
    x = position->x;
    y = position->y;
    if (sourceX < 0) { x -= sourceX; width += sourceX; sourceX = 0; }
    if (sourceY < 0) { height += sourceY; y -= sourceY; sourceY = 0; }
    if (x < 0) { sourceX -= x; width += x; x = 0; }
    if (y < 0) { height += y; sourceY -= y; y = 0; }
    if (sourceX + width > source->dim.x) width = source->dim.x - sourceX;
    if (sourceY + height > source->dim.y) height = source->dim.y - sourceY;
    if (x + width > destination->dim.x) width = destination->dim.x - x;
    if (y + height > destination->dim.y) height = destination->dim.y - y;
    if (width <= 0 || height <= 0) return;
    AppWindowData* data = (AppWindowData*)window->api_data;
    const ULONG* palette = GetAppWindowConvertedPalette(destination, window);
    switch (destination->format) {
    case IMG_32_BIT:
        if (data->region) {
            BlitIndexed32Transparent((ULONG*)(destination->image + y * destination->pitch) + x,
                destination->pitch,
                (BYTE*)source->image + sourceY * source->pitch + sourceX,
                source->pitch, width, height, palette, *(BYTE*)source->image);
            return;
        }
        BlitIndexed32((ULONG*)(destination->image + y * destination->pitch) + x,
            destination->pitch,
            (BYTE*)source->image + sourceY * source->pitch + sourceX,
            source->pitch, width, height, palette);
        return;
    case IMG_15_BIT:
    case IMG_16_BIT:
        if (data->region) {
            ULONG key = *(BYTE*)source->image;
            const BYTE* input = (BYTE*)source->image + sourceY * source->pitch + sourceX;
            USHORT* output = (USHORT*)(destination->image + y * destination->pitch) + x;
            // Widths that are a multiple of four use the grouped blitter.
            if (width & 3)
                BlitIndexed16Transparent(output, destination->pitch, input,
                    source->pitch, width, height, palette, key);
            else
                BlitIndexed16TransparentGroups(output, destination->pitch, input,
                    source->pitch, width, height, palette, key);
            return;
        }
        BlitIndexed16((USHORT*)(destination->image + y * destination->pitch) + x,
            destination->pitch,
            (BYTE*)source->image + sourceY * source->pitch + sourceX,
            source->pitch, width, height, palette);
        return;
    }
}
