#include "application_profile.h"
#include "application_state.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "memory/memory.h"

// Original: COMBATFS.EXE 0x00409c40
// FUNCTION: COMBATFS 0x00409c40
BOOL HasApplicationProfileSection(const char* section)
{
    char keys[4] = {0};
    return GetPrivateProfileStringA(section, NULL, keys, keys,
                                    sizeof(keys), g_profilePath) > 0;
}

// Original: COMBATFS.EXE 0x00409c80
// FUNCTION: COMBATFS 0x00409c80
BOOL HasApplicationProfileKeyword(const char* section, const char* keyword)
{
    char value[4] = {0};
    return GetPrivateProfileStringA(section, keyword, value, value,
                                    sizeof(value), g_profilePath) > 0;
}

// Original: COMBATFS.EXE 0x00409cc0
// FUNCTION: COMBATFS 0x00409cc0
ULONG ClearApplicationProfileSection(const char* section)
{
    char empty[] = "\0";
    WritePrivateProfileSectionA(section, empty, g_profilePath);
    return 0;
}

// Original: COMBATFS.EXE 0x00409cf0
// FUNCTION: COMBATFS 0x00409cf0
ULONG ReadApplicationProfileInteger(const char* section, const char* keyword, ULONG* value)
{
    *value = GetPrivateProfileIntA(section, keyword, *value, g_profilePath);
    return 0;
}

// Original: COMBATFS.EXE 0x00409d20
// FUNCTION: COMBATFS 0x00409d20
ULONG WriteApplicationProfileInteger(const char* section, const char* keyword, ULONG value)
{
    char text[16];
    sprintf(text, "%d", (LONG)value);
    WritePrivateProfileStringA(section, keyword, text, g_profilePath);
    return 0;
}

// Original: COMBATFS.EXE 0x00409d60
// FUNCTION: COMBATFS 0x00409d60
ULONG ReadApplicationProfileIntegerArray(const char* section, const char* keyword, ULONG* values, ULONG count)
{
    char* text;
    ULONG capacity = count * 15;
    if (AllocateMemory(1, capacity, (void**)&text, FALSE) != 0)
        return -1;
    *text = '\0';
    GetPrivateProfileStringA(section, keyword, text, text, capacity, g_profilePath);
    if (*text) {
        char* cursor = text;
        for (ULONG i = 0; i < count; ++i) {
            values[i] = strtoul(cursor, &cursor, 0);
            cursor += strspn(cursor, ", ");
        }
    }
    FreeMemory((void**)&text);
    return 0;
}

// Original: COMBATFS.EXE 0x00409e20
// FUNCTION: COMBATFS 0x00409e20
ULONG WriteApplicationProfileIntegerArray(const char* section, const char* keyword, ULONG* values, ULONG count)
{
    char* text;
    if (AllocateMemory(1, count * 15, (void**)&text, FALSE) != 0)
        return -1;
    *text = '\0';
    for (ULONG i = 0; i < count; ++i) {
        if (i)
            strcat(text, ",");
        char number[16];
        sprintf(number, "%d", (LONG)values[i]);
        strcat(text, number);
    }
    WritePrivateProfileStringA(section, keyword, text, g_profilePath);
    FreeMemory((void**)&text);
    return 0;
}

// Original: COMBATFS.EXE 0x00409f20
// FUNCTION: COMBATFS 0x00409f20
ULONG ReadApplicationProfileDouble(const char* section, const char* keyword, double* value)
{
    char text[30];
    *text = '\0';
    GetPrivateProfileStringA(section, keyword, text, text, sizeof(text), g_profilePath);
    if (*text)
        *value = strtod(text, NULL);
    return 0;
}

// Original: COMBATFS.EXE 0x00409f70
// FUNCTION: COMBATFS 0x00409f70
ULONG WriteApplicationProfileDouble(const char* section, const char* keyword, double value)
{
    char text[30];
    sprintf(text, "%f", value);
    WritePrivateProfileStringA(section, keyword, text, g_profilePath);
    return 0;
}

// Original: COMBATFS.EXE 0x00409fc0
// FUNCTION: COMBATFS 0x00409fc0
ULONG ReadApplicationProfileDoubleArray(const char* section, const char* keyword, double* values, ULONG count)
{
    char* text;
    ULONG capacity = count * 30;
    if (AllocateMemory(1, capacity, (void**)&text, FALSE) != 0)
        return -1;
    *text = '\0';
    GetPrivateProfileStringA(section, keyword, text, text, capacity, g_profilePath);
    if (*text) {
        char* cursor = text;
        for (ULONG i = 0; i < count; ++i) {
            values[i] = strtod(cursor, &cursor);
            cursor += strspn(cursor, ", ");
        }
    }
    FreeMemory((void**)&text);
    return 0;
}

// Original: COMBATFS.EXE 0x0040a080
// FUNCTION: COMBATFS 0x0040a080
ULONG WriteApplicationProfileDoubleArray(const char* section, const char* keyword, double* values, ULONG count)
{
    char* text;
    if (AllocateMemory(1, count * 30, (void**)&text, FALSE) != 0)
        return -1;
    *text = '\0';
    for (ULONG i = 0; i < count; ++i) {
        if (i)
            strcat(text, ",");
        char number[30];
        sprintf(number, "%f", values[i]);
        strcat(text, number);
    }
    WritePrivateProfileStringA(section, keyword, text, g_profilePath);
    FreeMemory((void**)&text);
    return 0;
}

// Original: COMBATFS.EXE 0x0040a180
// FUNCTION: COMBATFS 0x0040a180
ULONG ReadApplicationProfileString(const char* section, const char* keyword, char* value, ULONG capacity)
{
    return GetPrivateProfileStringA(section, keyword, value, value, capacity, g_profilePath);
}

// Original: COMBATFS.EXE 0x0040a1b0
// FUNCTION: COMBATFS 0x0040a1b0
ULONG WriteApplicationProfileString(const char* section, const char* keyword, const char* value)
{
    WritePrivateProfileStringA(section, keyword, value, g_profilePath);
    return 0;
}
