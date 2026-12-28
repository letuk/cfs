#include "cursor_bitmap.h"
#include "memory/memory.h"
#include <stddef.h>

typedef char VerifyCursorBitmapLayout[
    sizeof(CursorBitmap) == 0x854 && offsetof(CursorBitmap, bitmap) == 4 &&
    offsetof(CursorBitmap, image) == 8 && offsetof(CursorBitmap, palette) == 0x28 &&
    offsetof(CursorBitmap, hotspot) == 0x428 && offsetof(CursorBitmap, currentRect) == 0x430 &&
    offsetof(CursorBitmap, previousRect) == 0x440 &&
    offsetof(CursorBitmap, convertedPalette) == 0x450 &&
    offsetof(CursorBitmap, convertedFormat) == 0x850 ? 1 : -1];

// Original: COMBATFS.EXE 0x004160a0
// FUNCTION: COMBATFS 0x004160a0
void ReleaseCursorBitmap(CursorBitmap** bitmap)
{
    if (bitmap && *bitmap) {
        if ((*bitmap)->bitmap)
            DeleteObject((*bitmap)->bitmap);
        FreeMemory((void**)bitmap);
    }
}
