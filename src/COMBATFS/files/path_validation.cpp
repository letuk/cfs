#include "paths.h"
#include "validation.h"

// Original: COMBATFS.EXE 0x0040c300
// FUNCTION: COMBATFS 0x0040c300
ULONG ValidateFileName(const char* name)
{
    if (!name)
        return -1;
    unsigned characters = 0;
    const char* current = name;
    while (*current) {
        switch (*current) {
        case '"':
        case '&':
        case '*':
        case '/':
        case ':':
        case '<':
        case '>':
        case '?':
        case '\\':
        case '|':
            return -1;
        }
        current = CharNextA(current);
        ++characters;
    }
    return characters ? MD_ERROR_NO_ERROR : MD_ERROR_EMPTY_STRING;
}

// Original: COMBATFS.EXE 0x0040c3f0
// FUNCTION: COMBATFS 0x0040c3f0
ULONG ValidateFilePath(const char* path)
{
    if (!path)
        return -1;
    unsigned characters = 0;
    const char* current = path;
    while (*current) {
        switch (*current) {
        case '"':
        case '&':
        case '*':
        case '/':
        case '<':
        case '>':
        case '?':
        case '|':
            return -1;
        }
        current = CharNextA(current);
        ++characters;
    }
    return characters ? MD_ERROR_NO_ERROR : MD_ERROR_EMPTY_STRING;
}
