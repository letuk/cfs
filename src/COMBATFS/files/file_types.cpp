#include "file_types.h"
#include "memory/memory.h"
#include "resources/strings.h"
#include <string.h>

// GLOBAL: COMBATFS 0x0041c040
const char* g_builtinFileExtensions[TYPE_ADDON_BASE] = {
    "",
    // STRING: COMBATFS 0x0041c234
    ".BGL",
    // STRING: COMBATFS 0x0041c22c
    ".STN",
    // STRING: COMBATFS 0x0041c224
    ".MOD",
    // STRING: COMBATFS 0x0041c220
    ".R8",
    // STRING: COMBATFS 0x0041c218
    ".R81",
    // STRING: COMBATFS 0x0041c210
    ".R82",
    // STRING: COMBATFS 0x0041c20c
    ".0",
    // STRING: COMBATFS 0x0041c208
    ".1",
    // STRING: COMBATFS 0x0041c200
    ".PAL",
    // STRING: COMBATFS 0x0041c1f8
    ".HAZ",
    // STRING: COMBATFS 0x0041c1f0
    ".PCX",
    // STRING: COMBATFS 0x0041c1e8
    ".BMP",
    // STRING: COMBATFS 0x0041c1e0
    ".PIX",
    // STRING: COMBATFS 0x0041c1d8
    ".VIS",
    // STRING: COMBATFS 0x0041c1d0
    ".AIR",
    // STRING: COMBATFS 0x0041c1c8
    ".GAU",
    // STRING: COMBATFS 0x0041c1c0
    ".ICN",
    // STRING: COMBATFS 0x0041c1b8
    ".BIN",
    // STRING: COMBATFS 0x0041c1b0
    ".WAV",
    // STRING: COMBATFS 0x0041c1a8
    ".MDL",
    // STRING: COMBATFS 0x0041c1a0
    ".DLL",
    // STRING: COMBATFS 0x0041c198
    ".FS6",
    // STRING: COMBATFS 0x0041c190
    ".BND",
    // STRING: COMBATFS 0x0041c188
    ".NDL",
    // STRING: COMBATFS 0x0041c180
    ".PNL",
    // STRING: COMBATFS 0x0041c178
    ".ADV",
    // STRING: COMBATFS 0x0041c170
    ".SIM",
    // STRING: COMBATFS 0x0041c168
    ".LOG",
    // STRING: COMBATFS 0x0041c160
    ".VID",
    // STRING: COMBATFS 0x0041c158
    ".TMP",
    // STRING: COMBATFS 0x0041c150
    ".TXR",
    // STRING: COMBATFS 0x0041c148
    ".LES",
    // STRING: COMBATFS 0x0041c140
    ".CHL",
    // STRING: COMBATFS 0x0041c138
    ".DRV",
    // STRING: COMBATFS 0x0041c130
    ".SC1",
    // STRING: COMBATFS 0x0041b0ac
    ".CFG",
    // STRING: COMBATFS 0x0041c128
    ".MIS",
    // STRING: COMBATFS 0x0041c120
    ".QCB",
    // STRING: COMBATFS 0x0041c118
    ".FLT",
    // STRING: COMBATFS 0x0041c110
    ".CMG",
    // STRING: COMBATFS 0x0041c108
    ".TXT",
    // STRING: COMBATFS 0x0041c100
    ".PLN",
    // STRING: COMBATFS 0x0041c0fc
    ".DP",
    // STRING: COMBATFS 0x0041c0f4
    ".CDP"
};

// GLOBAL: COMBATFS 0x0041c9ec
int g_registeredFileTypeCount = 0;

// GLOBAL: COMBATFS 0x0041c9f0
char** g_registeredFileExtensions = NULL;

// Original: COMBATFS.EXE 0x0040b9c0
// FUNCTION: COMBATFS 0x0040b9c0
ULONG RegisterFileType(char* extension, FILETYPE* type)
{
    strupr(extension);
    if (FindFileType(extension, type) == (ULONG)-1) {
        if (g_registeredFileTypeCount == 0)
            AllocateMemory(1, sizeof(char*), (void**)&g_registeredFileExtensions, FALSE);
        else
            ReallocateMemory(1, (g_registeredFileTypeCount + 1) * sizeof(char*),
                             (void**)&g_registeredFileExtensions);
        *type = (FILETYPE)(g_registeredFileTypeCount + TYPE_ADDON_BASE);
        g_registeredFileExtensions[g_registeredFileTypeCount] = DuplicateString(extension);
        ++g_registeredFileTypeCount;
    }
    return 0;
}

// Original: COMBATFS.EXE 0x0040c8f0
// FUNCTION: COMBATFS 0x0040c8f0
ULONG FindFileType(char* extension, FILETYPE* type)
{
    strupr(extension);
    for (int i = 0; i < TYPE_ADDON_BASE; ++i) {
        if (strcmp(extension, g_builtinFileExtensions[i]) == 0) {
            *type = (FILETYPE)i;
            return 0;
        }
    }
    for (i = 0; i < g_registeredFileTypeCount; ++i) {
        if (strcmp(extension, g_registeredFileExtensions[i]) == 0) {
            *type = (FILETYPE)(i + TYPE_ADDON_BASE);
            return 0;
        }
    }
    return -1;
}

// Original: COMBATFS.EXE 0x0040c9d0
// FUNCTION: COMBATFS 0x0040c9d0
ULONG GetFileTypeExtension(FILETYPE type, char* extension)
{
    if (type == TYPE_DIRECTORY) {
        *extension = '\0';
        return 0;
    }
    if (type < TYPE_ADDON_BASE) {
        strcpy(extension, g_builtinFileExtensions[type]);
        return 0;
    }
    if (type < g_registeredFileTypeCount + TYPE_ADDON_BASE) {
        strcpy(extension, g_registeredFileExtensions[type - TYPE_ADDON_BASE]);
        return 0;
    }
    return -1;
}
