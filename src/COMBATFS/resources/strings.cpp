#include "strings.h"
#include "memory/memory.h"
#include <windows.h>
#include <string.h>
// The original include set is unknown; with the declarations from
// <stdio.h> VC5 allocates registers in this unit as retail does.
#include <stdio.h>

// Providers for the string_* fields of FS6API at 0x0041bc80. Field names and
// offsets are verified from the shipped english/FrontUI.pdb and the EXE table.
// Local function names remain reconstructions; archive provenance is unknown.

// Original: COMBATFS.EXE 0x00410dd0
// FUNCTION: COMBATFS 0x00410dd0
char* CopyString(char* destination, const char* source)
{
    return strcpy(destination, source);
}

// Original: COMBATFS.EXE 0x00410e00
// FUNCTION: COMBATFS 0x00410e00
char* CopyStringBounded(char* destination, const char* source, size_t count)
{
    return strncpy(destination, source, count);
}

// Original: COMBATFS.EXE 0x00410e20
// FUNCTION: COMBATFS 0x00410e20
char* AppendString(char* destination, const char* source)
{
    return strcat(destination, source);
}

// Original: COMBATFS.EXE 0x00410e60
// FUNCTION: COMBATFS 0x00410e60
char* DuplicateString(const char* text)
{
    if (!text)
        return NULL;
    char* duplicate;
    AllocateMemory(1, StringLength(text) + 1, (void**)&duplicate, FALSE);
    lstrcpyA(duplicate, text);
    return duplicate;
}

// Original: COMBATFS.EXE 0x00410ea0
// FUNCTION: COMBATFS 0x00410ea0
size_t StringLength(const char* text)
{
    if (!text)
        return 0;
    return strlen(text);
}

// Original: COMBATFS.EXE 0x00410ec0
// FUNCTION: COMBATFS 0x00410ec0
int CompareStrings(const char* first, const char* second)
{
    return strcmp(first, second);
}

// Original: COMBATFS.EXE 0x00410f00
// FUNCTION: COMBATFS 0x00410f00
int CompareStringsIgnoreCase(const char* first, const char* second)
{
    return strcmpi(first, second);
}

// Original: COMBATFS.EXE 0x00410f20
// FUNCTION: COMBATFS 0x00410f20
char* RemoveStringCharacter(char* text, char character)
{
    int index = 0;
    while (text[index]) {
        if (text[index] == character)
            CopyString(text + index, text + index + 1);
        else
            ++index;
    }
    return text;
}

// Original: COMBATFS.EXE 0x00411070
// FUNCTION: COMBATFS 0x00411070
char* NextStringCharacter(const char* text)
{
    return CharNextA(text);
}

// Original: COMBATFS.EXE 0x00411080
// FUNCTION: COMBATFS 0x00411080
char* PreviousStringCharacter(const char* start, const char* current)
{
    return CharPrevA(start, current);
}

// GLOBAL: COMBATFS 0x0041c534
char g_stringEllipsis[] = "...";

// Original: COMBATFS.EXE 0x00410f60
// FUNCTION: COMBATFS 0x00410f60
unsigned long ShrinkString(char* destination, const char* source, unsigned long capacity)
{
    unsigned long length = StringLength(source);
    unsigned long markerLength = StringLength(g_stringEllipsis);
    unsigned long prefix = 0;
    if (capacity > length) {
        CopyString(destination, source);
        return 0;
    }
    if (capacity <= markerLength)
        return -1;

    unsigned long remaining = capacity;
    char* temporary;
    if (AllocateMemory(5, capacity, (void**)&temporary, TRUE) != 0)
        return -1;
    --capacity;
    while (remaining > markerLength) {
        temporary[capacity - prefix] = source[length];
        --remaining;
        if (remaining > markerLength) {
            --remaining;
            temporary[prefix] = source[prefix];
            ++prefix;
            --length;
        }
    }
    if (MoveMemoryBlock(temporary + prefix, g_stringEllipsis, markerLength) != 0)
        return -1;
    // Preserve the retail check of the copy result: a non-null destination
    // causes this path to return failure before freeing the temporary block.
    if (CopyString(destination, temporary))
        return -1;
    return FreeMemory((void**)&temporary) != 0 ? -1 : 0;
}
