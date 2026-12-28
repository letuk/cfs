#include "private_profile.h"
#include "files/files.h"
#include "memory/memory.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Original: COMBATFS.EXE 0x0040a1d0
// FUNCTION: COMBATFS 0x0040a1d0
BOOL HasPrivateProfileSection(const char* section, const char* file, FILETYPE type)
{
    char keys[4] = {0};
    char* path;
    BOOL found = FALSE;
    if (AllocateTypedFilePath(&path, file, type) == 0) {
        if (GetPrivateProfileStringA(section, NULL, keys, keys, sizeof(keys), path) > 0)
            found = TRUE;
        FreeMemory((void**)&path);
    }
    return found;
}

// Original: COMBATFS.EXE 0x0040a240
// FUNCTION: COMBATFS 0x0040a240
BOOL HasPrivateProfileKeyword(const char* section, const char* keyword, const char* file, FILETYPE type)
{
    char value[4] = {0};
    char* path;
    BOOL found = FALSE;
    if (AllocateTypedFilePath(&path, file, type) == 0) {
        if (GetPrivateProfileStringA(section, keyword, value, value, sizeof(value), path) > 0)
            found = TRUE;
        FreeMemory((void**)&path);
    }
    return found;
}

// Original: COMBATFS.EXE 0x0040a2b0
// FUNCTION: COMBATFS 0x0040a2b0
ULONG ClearPrivateProfileSection(const char* section, const char* file, FILETYPE type)
{
    // STRING: COMBATFS 0x0041c9e0
    char empty[] = "\0";
    char* path;
    if (AllocateTypedFilePath(&path, file, type) == (ULONG)-1)
        return -1;
    WritePrivateProfileSectionA(section, empty, path);
    FreeMemory((void**)&path);
    return 0;
}

// Original: COMBATFS.EXE 0x0040a300
// FUNCTION: COMBATFS 0x0040a300
ULONG ReadPrivateProfileInteger(const char* section, const char* keyword, ULONG* value, const char* file, FILETYPE type)
{
    char* path;
    if (AllocateTypedFilePath(&path, file, type) == (ULONG)-1)
        return -1;
    *value = GetPrivateProfileIntA(section, keyword, *value, path);
    FreeMemory((void**)&path);
    return 0;
}

// Original: COMBATFS.EXE 0x0040a350
// FUNCTION: COMBATFS 0x0040a350
ULONG WritePrivateProfileInteger(const char* section, const char* keyword, ULONG value, const char* file, FILETYPE type)
{
    char text[16];
    char* path;
    if (AllocateTypedFilePath(&path, file, type) == (ULONG)-1)
        return -1;
    sprintf(text, "%d", (LONG)value);
    WritePrivateProfileStringA(section, keyword, text, path);
    FreeMemory((void**)&path);
    return 0;
}

// Original: COMBATFS.EXE 0x0040a3c0
// FUNCTION: COMBATFS 0x0040a3c0
ULONG FlushConfigurationFile(const char* file, FILETYPE type)
{
    char* path;
    if (AllocateTypedFilePath(&path, file, type) == (ULONG)-1)
        return -1;
    WritePrivateProfileStringA(NULL, NULL, NULL, path);
    FreeMemory((void**)&path);
    return 0;
}

// Original: COMBATFS.EXE 0x0040a400
// FUNCTION: COMBATFS 0x0040a400
ULONG ReadPrivateProfileIntegerArray(const char* section, const char* keyword, ULONG* values, ULONG count, const char* file, FILETYPE type)
{
    char* path;
    if (AllocateTypedFilePath(&path, file, type) == (ULONG)-1)
        return -1;
    char* text;
    ULONG capacity = count * 15;
    if (AllocateMemory(1, capacity, (void**)&text, FALSE) != 0) {
        FreeMemory((void**)&path);
        return -1;
    }
    *text = '\0';
    GetPrivateProfileStringA(section, keyword, text, text, capacity, path);
    if (*text) {
        char* cursor = text;
        for (ULONG i = 0; i < count; ++i) {
            values[i] = strtoul(cursor, &cursor, 0);
            cursor += strspn(cursor, ", ");
        }
    }
    FreeMemory((void**)&text);
    FreeMemory((void**)&path);
    return 0;
}

// Original: COMBATFS.EXE 0x0040a4f0
// FUNCTION: COMBATFS 0x0040a4f0
ULONG WritePrivateProfileIntegerArray(const char* section, const char* keyword, ULONG* values, ULONG count, const char* file, FILETYPE type)
{
    char* path;
    if (AllocateTypedFilePath(&path, file, type) == (ULONG)-1)
        return -1;
    char* text;
    if (AllocateMemory(1, count * 15, (void**)&text, FALSE) != 0) {
        FreeMemory((void**)&path);
        return -1;
    }
    *text = '\0';
    for (ULONG i = 0; i < count; ++i) {
        if (i)
            strcat(text, ",");
        char number[16];
        sprintf(number, "%d", (LONG)values[i]);
        strcat(text, number);
    }
    WritePrivateProfileStringA(section, keyword, text, path);
    FreeMemory((void**)&text);
    FreeMemory((void**)&path);
    return 0;
}

// Original: COMBATFS.EXE 0x0040a620
// FUNCTION: COMBATFS 0x0040a620
ULONG ReadPrivateProfileDouble(const char* section, const char* keyword, double* value, const char* file, FILETYPE type)
{
    char text[30];
    char* path;
    if (AllocateTypedFilePath(&path, file, type) == (ULONG)-1)
        return -1;
    *text = '\0';
    GetPrivateProfileStringA(section, keyword, text, text, sizeof(text), path);
    if (*text)
        *value = strtod(text, NULL);
    FreeMemory((void**)&path);
    return 0;
}

// Original: COMBATFS.EXE 0x0040a6a0
// FUNCTION: COMBATFS 0x0040a6a0
ULONG WritePrivateProfileDouble(const char* section, const char* keyword, double value, const char* file, FILETYPE type)
{
    char text[30];
    char* path;
    if (AllocateTypedFilePath(&path, file, type) == (ULONG)-1)
        return -1;
    sprintf(text, "%f", value);
    WritePrivateProfileStringA(section, keyword, text, path);
    FreeMemory((void**)&path);
    return 0;
}

// Original: COMBATFS.EXE 0x0040a710
// FUNCTION: COMBATFS 0x0040a710
ULONG ReadPrivateProfileDoubleArray(const char* section, const char* keyword, double* values, ULONG count, const char* file, FILETYPE type)
{
    char* path;
    if (AllocateTypedFilePath(&path, file, type) == (ULONG)-1)
        return -1;
    char* text;
    ULONG capacity = count * 30;
    if (AllocateMemory(1, capacity, (void**)&text, FALSE) != 0) {
        FreeMemory((void**)&path);
        return -1;
    }
    *text = '\0';
    GetPrivateProfileStringA(section, keyword, text, text, capacity, path);
    if (*text) {
        char* cursor = text;
        for (ULONG i = 0; i < count; ++i) {
            values[i] = strtod(cursor, &cursor);
            cursor += strspn(cursor, ", ");
        }
    }
    FreeMemory((void**)&text);
    FreeMemory((void**)&path);
    return 0;
}

// Original: COMBATFS.EXE 0x0040a800
// FUNCTION: COMBATFS 0x0040a800
ULONG WritePrivateProfileDoubleArray(const char* section, const char* keyword, double* values, ULONG count, const char* file, FILETYPE type)
{
    char* path;
    if (AllocateTypedFilePath(&path, file, type) == (ULONG)-1)
        return -1;
    char* text;
    if (AllocateMemory(1, count * 30, (void**)&text, FALSE) != 0) {
        FreeMemory((void**)&path);
        return -1;
    }
    *text = '\0';
    for (ULONG i = 0; i < count; ++i) {
        if (i)
            strcat(text, ",");
        char number[30];
        sprintf(number, "%f", values[i]);
        strcat(text, number);
    }
    WritePrivateProfileStringA(section, keyword, text, path);
    FreeMemory((void**)&text);
    FreeMemory((void**)&path);
    return 0;
}

// Original: COMBATFS.EXE 0x0040a940
// FUNCTION: COMBATFS 0x0040a940
ULONG ReadPrivateProfileString(const char* section, const char* keyword, char* value, ULONG capacity, const char* file, FILETYPE type)
{
    char* path;
    if (AllocateTypedFilePath(&path, file, type) == (ULONG)-1)
        return 0;
    ULONG length = GetPrivateProfileStringA(section, keyword, value, value, capacity, path);
    FreeMemory((void**)&path);
    return length;
}

// Original: COMBATFS.EXE 0x0040a9a0
// FUNCTION: COMBATFS 0x0040a9a0
ULONG WritePrivateConfigurationString(const char* section, const char* keyword, const char* value, const char* file, FILETYPE type)
{
    char* path;
    if (AllocateTypedFilePath(&path, file, type) == (ULONG)-1)
        return -1;
    WritePrivateProfileStringA(section, keyword, value, path);
    FreeMemory((void**)&path);
    return 0;
}
