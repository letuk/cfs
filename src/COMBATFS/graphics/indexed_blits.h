#ifndef COMBATFS_INDEXED_BLITS_H
#define COMBATFS_INDEXED_BLITS_H
#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

// Inferred private interfaces. Pitches are bytes; palettes have ULONG entries
// even for 16-bit destinations. The grouped entry requires positive height
// and width >= 4 divisible by four; its verified caller enforces this contract.
void BlitIndexed16(USHORT* destination, int destinationPitch, const BYTE* source,
    int sourcePitch, int width, int height, const ULONG* palette);
void BlitIndexed16Transparent(USHORT* destination, int destinationPitch, const BYTE* source,
    int sourcePitch, int width, int height, const ULONG* palette, ULONG transparent);
void BlitIndexed16TransparentGroups(USHORT* destination, int destinationPitch, const BYTE* source,
    int sourcePitch, ULONG width, int height, const ULONG* palette, ULONG transparent);
void BlitIndexed32(ULONG* destination, int destinationPitch, const BYTE* source,
    int sourcePitch, int width, int height, const ULONG* palette);
void BlitIndexed32Transparent(ULONG* destination, int destinationPitch, const BYTE* source,
    int sourcePitch, int width, int height, const ULONG* palette, ULONG transparent);

#ifdef __cplusplus
}
#endif

#endif
