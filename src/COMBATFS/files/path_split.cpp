#include "paths.h"
#include "file_types.h"
#include "resources/strings.h"

// Original: COMBATFS.EXE 0x0040bb90
// FUNCTION: COMBATFS 0x0040bb90
ULONG SplitFilePath(const char* path, char* drive, char* directory, char* name,
                    FILETYPE* type)
{
    char networkRoot[256] = "";
    char extension[256];
    if (type)
        *type = TYPE_NONE;
    if (!path)
        return -1;
    if (drive && IsNetworkPath(path)) {
        CopyString(networkRoot, "\\\\");
        char* separator = networkRoot + 2;
        CopyString(separator, path + 2);
        do {
            separator = CharNextA(separator);
        } while (*separator != '\\' && *separator);
        SplitPathComponents(separator, NULL, directory, name, extension);
        *separator = '\0';
        CopyString(drive, networkRoot);
    } else {
        SplitPathComponents(path, drive, directory, name, extension);
    }
    if (*extension && type) {
        if (FindFileType(extension, type) != 0)
            RegisterFileType(extension, type);
    }
    return 0;
}
