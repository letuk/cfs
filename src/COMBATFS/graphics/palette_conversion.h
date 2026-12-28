#ifndef COMBATFS_PALETTE_CONVERSION_H
#define COMBATFS_PALETTE_CONVERSION_H

#include <fs6/app_window.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Verified private C callback ABI: an explicit lookup argument, nine stack
// arguments and ret 36. This is a static cache record, not a C++ vtable.
typedef void (*PalettePixelConverter)(const void* lookup, BYTE* destination, int destinationPitch,
    const void* source, int sourcePitch, int x, int y, int width, int height);
typedef struct PaletteConversionCache PaletteConversionCache;
struct PaletteConversionCache
{
    void* lookup;
    unsigned generation;
    IMG_FORMAT format;
    PalettePixelConverter convert;
};
typedef struct IndexedBitmapInfo IndexedBitmapInfo;
struct IndexedBitmapInfo
{
    BITMAPINFOHEADER header;
    WORD indices[256];
};
typedef char VerifyPaletteConversionCache[sizeof(PaletteConversionCache) == 16 &&
    offsetof(PaletteConversionCache, convert) == 12 ? 1 : -1];
typedef char VerifyIndexedBitmapInfo[sizeof(IndexedBitmapInfo) == 0x228 &&
    offsetof(IndexedBitmapInfo, indices) == 40 ? 1 : -1];

extern IndexedBitmapInfo g_paletteBitmapInfo;
extern int g_paletteStretchBufferSize;
PaletteConversionCache* GetWindowPaletteConversion(AWIND* window);
void ConvertIndexedToPalette(const void*, BYTE*, int, const void*, int, int, int, int, int);
void Convert15BitToPalette(const void*, BYTE*, int, const void*, int, int, int, int, int);
void Convert16BitToPalette(const void*, BYTE*, int, const void*, int, int, int, int, int);
void DrawPaletteWindowBitmap(AWIND* window, HDC destination, int x, int y, int width, int height,
    HDC source, int sourceX, int sourceY, int sourceWidth, int sourceHeight);

#ifdef __cplusplus
}
#endif

#endif
