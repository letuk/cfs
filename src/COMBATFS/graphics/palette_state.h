#ifndef COMBATFS_PALETTE_STATE_H
#define COMBATFS_PALETTE_STATE_H

#include <windows.h>
#include <stddef.h>
#include "palette_conversion.h"
#include <fs6/rgb.h>

#ifdef __cplusplus
extern "C" {
#endif

// Fixed storage for the native variable-length LOGPALETTE C ABI. The record
// header and color entries agree with retail static data and indexed accesses.
typedef struct PaletteDefinition PaletteDefinition;
struct PaletteDefinition
{
    WORD version;
    WORD count;
    PALETTEENTRY colors[256];
};

typedef char VerifyPaletteDefinition[
    sizeof(PaletteDefinition) == 1028 && offsetof(PaletteDefinition, colors) == 4 ? 1 : -1];

// Retail stores adjacent 32-bit flags at 0x0041e3a0 and 0x0041e3a4.
// The aggregate and field names are inferred; the C storage layout is verified.
typedef struct PaletteModeState PaletteModeState;
struct PaletteModeState
{
    BOOL dimmed;
    BOOL alternateDibColorTableActive;
};
typedef char VerifyPaletteModeState[sizeof(PaletteModeState) == 8 &&
    offsetof(PaletteModeState, dimmed) == 0 &&
    offsetof(PaletteModeState, alternateDibColorTableActive) == 4 ? 1 : -1];

// Current display palette, including the static system colors.
extern PaletteDefinition g_graphicsPalette;
extern PaletteDefinition g_basePalette;
extern RGBQUAD g_alternateDibColorTable[256];
extern RGBQUAD g_dibColorTable[256];
extern RGBQUAD g_transformedPalette[256];
extern PaletteModeState g_paletteMode;
extern HPALETTE g_systemPalette;
extern HPALETTE g_halftonePalette;
extern PaletteConversionCache g_paletteConversionCache;
extern PaletteConversionCache g_paletteConversionCacheAlternate;
extern PaletteConversionCache g_sparePaletteCache;
extern void* g_paletteStretchBuffer;

void GetApplicationPalette(RGB* colors);
void SetApplicationPalette(RGB* display, RGB* base);
void SetPaletteDimmed(BOOL dimmed);
void RebuildTransformedPalette();
void ReleasePaletteCaches();
typedef struct AWIND AWIND;
void SelectAppWindowColorTable(AWIND* window);

#ifdef __cplusplus
}
#endif

#endif
