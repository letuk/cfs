#include "cursor_bitmap.h"
#include "indexed_blits.h"

// Original: COMBATFS.EXE 0x00416480
// FUNCTION: COMBATFS 0x00416480
void CompositeCursorBitmap(CursorBitmap* bitmap, IMAGE* destination)
{
    if (!bitmap || !destination || !bitmap->cursor) return;
    if (bitmap->convertedFormat != destination->format)
        ConvertCursorPalette(bitmap, destination->format);
    int width = bitmap->image.dim.x;
    int sourceX = 0;
    int sourceY = 0;
    int height = bitmap->image.dim.y;
    int y = bitmap->currentRect.top;
    int x = bitmap->currentRect.left;
    // Clip the cursor image against the destination.
    if (x < 0) { sourceX = -x; width += x; x = 0; }
    if (y < 0) { sourceY = -y; height += y; y = 0; }
    if (x + width > destination->dim.x) width = destination->dim.x - x;
    if (y + height > destination->dim.y) height = destination->dim.y - y;
    if (width <= 0 || height <= 0) return;
    switch (destination->format) {
    case IMG_32_BIT:
        BlitIndexed32Transparent(
            (ULONG*)(destination->image + y * destination->pitch + x * 4),
            destination->pitch,
            (BYTE*)bitmap->image.image + sourceY * bitmap->image.pitch + sourceX,
            bitmap->image.pitch, width, height, bitmap->convertedPalette, 2);
        return;
    case IMG_15_BIT:
    case IMG_16_BIT:
        ULONG* palette = bitmap->convertedPalette;
        BYTE* src = (BYTE*)bitmap->image.image + sourceY * bitmap->image.pitch + sourceX;
        USHORT* dst = (USHORT*)(destination->image + y * destination->pitch + x * 2);
        if (width & 3)
            BlitIndexed16Transparent(
                dst, destination->pitch, src, bitmap->image.pitch, width, height, palette, 2);
        else
            BlitIndexed16TransparentGroups(
                dst, destination->pitch, src, bitmap->image.pitch, width, height, palette, 2);
        return;
    }
}
