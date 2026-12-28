#include "indexed_blits.h"

// Original: COMBATFS.EXE 0x00416870
// FUNCTION: COMBATFS 0x00416870
void BlitIndexed16(USHORT* destination, int destinationPitch, const BYTE* source,
    int sourcePitch, int width, int height, const ULONG* palette)
{
    // The pitches become the row-end skips.
    destinationPitch -= width * 2;
    sourcePitch -= width;
    for (; height > 0; --height) {
        for (int remaining = width; remaining > 0; --remaining) *destination++ = (USHORT)palette[*source++];
        source += sourcePitch;
        destination = (USHORT*)((char*)destination + destinationPitch);
    }
}

// Original: COMBATFS.EXE 0x004168e0
// FUNCTION: COMBATFS 0x004168e0
void BlitIndexed16Transparent(USHORT* destination, int destinationPitch, const BYTE* source,
    int sourcePitch, int width, int height, const ULONG* palette, ULONG transparent)
{
    // The pitches become the row-end skips.
    destinationPitch -= width * 2;
    sourcePitch -= width;
    for (; height > 0; --height) {
        for (int remaining = width; remaining > 0; --remaining) {
            if (*source != transparent) *destination = (USHORT)palette[*source];
            ++destination;
            ++source;
        }
        source += sourcePitch;
        destination = (USHORT*)((char*)destination + destinationPitch);
    }
}

// Retail evidence: this routine is hand-written assembly. It has no compiler
// frame, saves EBP, ESI, EDI, EBX in a non-VC5 order, splits each group of
// four pixels with AL/AH, keeps separate loops for opaque and fully
// transparent runs, and leaves an unreachable JE after the outer JNE. The
// whole-group test compares against the key with its upper word retained.
// Parameters are addressed from ESP after the four pushes:
// destination +14h, destinationPitch +18h, source +1Ch, sourcePitch +20h,
// width +24h, height +28h, palette +2Ch, transparent +30h.
// Original: COMBATFS.EXE 0x00416960
// FUNCTION: COMBATFS 0x00416960
__declspec(naked) void BlitIndexed16TransparentGroups(USHORT* destination,
    int destinationPitch, const BYTE* source, int sourcePitch, ULONG width, int height,
    const ULONG* palette, ULONG transparent)
{
    __asm {
        push ebp
        push esi
        push edi
        push ebx
        mov ecx, [esp + 24h]        // whole groups of four, in pixels
        and ecx, 0fffffffch
        mov eax, [esp + 20h]        // source row-end skip
        sub eax, ecx
        mov [esp + 20h], eax
        mov eax, [esp + 18h]        // destination row-end skip
        sub eax, ecx
        sub eax, ecx
        mov [esp + 18h], eax
        shr ecx, 2
        mov [esp + 24h], ecx        // groups per row
        mov edi, [esp + 14h]
        mov esi, [esp + 1ch]
        mov ebp, [esp + 2ch]
        xor ebx, ebx
        mov eax, [esp + 30h]        // replicate the key into all four bytes
        mov ah, al
        mov edx, eax
        shl edx, 10h
        or edx, eax
    mixedGroup:
        mov eax, [esi]
        cmp eax, edx
        je transparentGroup
    drawGroup:
        cmp al, dl
        je pixel1
        movzx ebx, al
        mov ebx, [ebp + ebx * 4]
        mov [edi], bx
    pixel1:
        cmp ah, dl
        je pixel2
        movzx ebx, ah
        mov ebx, [ebp + ebx * 4]
        mov [edi + 2], bx
    pixel2:
        shr eax, 10h
        cmp al, dl
        je pixel3
        movzx ebx, al
        mov ebx, [ebp + ebx * 4]
        mov [edi + 4], bx
    pixel3:
        cmp ah, dl
        je nextMixedGroup
        movzx ebx, ah
        mov ebx, [ebp + ebx * 4]
        mov [edi + 6], bx
    nextMixedGroup:
        add esi, 4
        add edi, 8
        dec ecx
        jne mixedGroup
        add esi, [esp + 20h]
        add edi, [esp + 18h]
        mov ecx, [esp + 24h]
        dec dword ptr [esp + 28h]
        jne mixedGroup
        je done
    transparentLoop:
        mov eax, [esi]
        cmp eax, edx
        jne drawGroup
    transparentGroup:
        add esi, 4
        add edi, 8
        dec ecx
        jne transparentLoop
        add esi, [esp + 20h]
        add edi, [esp + 18h]
        mov ecx, [esp + 24h]
        dec dword ptr [esp + 28h]
        jne transparentLoop
    done:
        pop ebx
        pop edi
        pop esi
        pop ebp
        ret 20h
    }
}

// Original: COMBATFS.EXE 0x00416a30
// FUNCTION: COMBATFS 0x00416a30
void BlitIndexed32(ULONG* destination, int destinationPitch, const BYTE* source,
    int sourcePitch, int width, int height, const ULONG* palette)
{
    // The pitches become the row-end skips.
    destinationPitch -= width * 4;
    sourcePitch -= width;
    for (; height > 0; --height) {
        for (int remaining = width; remaining > 0; --remaining) *destination++ = palette[*source++];
        source += sourcePitch;
        destination = (ULONG*)((char*)destination + destinationPitch);
    }
}

// Original: COMBATFS.EXE 0x00416aa0
// FUNCTION: COMBATFS 0x00416aa0
void BlitIndexed32Transparent(ULONG* destination, int destinationPitch, const BYTE* source,
    int sourcePitch, int width, int height, const ULONG* palette, ULONG transparent)
{
    // The pitches become the row-end skips.
    destinationPitch -= width * 4;
    sourcePitch -= width;
    for (; height > 0; --height) {
        for (int remaining = width; remaining > 0; --remaining) {
            if (*source != transparent) *destination = palette[*source];
            ++destination;
            ++source;
        }
        source += sourcePitch;
        destination = (ULONG*)((char*)destination + destinationPitch);
    }
}
