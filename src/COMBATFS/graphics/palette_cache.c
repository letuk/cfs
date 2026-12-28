#include "palette_state.h"

// Contiguous DIB tables at 0x0041f000 and 0x0041f400. The indexed bitmap
// header immediately follows the last color at 0x0041f800.
// GLOBAL: COMBATFS 0x0041f000
RGBQUAD g_alternateDibColorTable[256];
// GLOBAL: COMBATFS 0x0041f400
RGBQUAD g_dibColorTable[256];
// GLOBAL: COMBATFS 0x0041f800
IndexedBitmapInfo g_paletteBitmapInfo;

// GLOBAL: COMBATFS 0x0041fa28
void* g_paletteStretchBuffer;

// Cached GDI palettes, conversion lookups and scratch storage.
// GLOBAL: COMBATFS 0x0041fa30
PaletteConversionCache g_paletteConversionCache;
// GLOBAL: COMBATFS 0x0041fa40
RGBQUAD g_transformedPalette[256];
// GLOBAL: COMBATFS 0x0041fe40
HPALETTE g_halftonePalette;
// GLOBAL: COMBATFS 0x0041fe50
PaletteConversionCache g_paletteConversionCacheAlternate;
// GLOBAL: COMBATFS 0x0041fe60
int g_paletteStretchBufferSize;
// Inferred third cache. ReleasePaletteCaches frees its first field just
// like the other two lookups. Its 16-byte alignment and the next global
// at 0x0041fe80 agree with the cache layout. Only lookup is observed.
// GLOBAL: COMBATFS 0x0041fe70
PaletteConversionCache g_sparePaletteCache;
// GLOBAL: COMBATFS 0x0041ffa4
HPALETTE g_systemPalette;
