#ifndef COMBATFS_CURSOR_BITMAP_H
#define COMBATFS_CURSOR_BITMAP_H

#include "images.h"

#ifdef __cplusplus
extern "C" {
#endif

// Reconstructed private C record, allocated as 0x854 bytes by 0x00415f20.
// IMAGE is the original shared ABI. The surrounding names are inferred from
// creation, palette conversion, icon hotspot, and cursor damage-tracking code.
// Its cursor is borrowed; the DIB handle owns its pixel allocation.
typedef struct CursorBitmap CursorBitmap;
struct CursorBitmap
{
    HCURSOR cursor;
    HBITMAP bitmap;
    IMAGE image;
    RGBQUAD palette[256];
    POINT hotspot;
    RECT currentRect;
    RECT previousRect;
    ULONG convertedPalette[256];
    IMG_FORMAT convertedFormat;
};

void ReleaseCursorBitmap(CursorBitmap** bitmap);
int CreateCursorBitmap(CursorBitmap** bitmap);
int InitializeCursorBitmapImage(CursorBitmap* bitmap);
void ConvertCursorPalette(CursorBitmap* bitmap, IMG_FORMAT format);
void DrawCursorBitmap(CursorBitmap* bitmap);
void SetCursorBitmapCursor(CursorBitmap* bitmap, HCURSOR cursor);
void UpdateCursorBitmapPosition(CursorBitmap* bitmap);
void CompositeCursorBitmap(CursorBitmap* bitmap, IMAGE* destination);

#ifdef __cplusplus
}
#endif

#endif
