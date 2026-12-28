#include "paths.h"
#include "resources/strings.h"
#include "application/application_state.h"
#include <stdlib.h>
#include <string.h>

// Original: COMBATFS.EXE 0x0040bcc0
// FUNCTION: COMBATFS 0x0040bcc0
ULONG SplitPathComponents(const char* path, char* drive, char* directory,
                          char* name, char* extension)
{
    if (!path)
        return -1;
    if (CompareStrings(path, "") == 0) {
        if (drive)
            CopyString(drive, "");
        if (directory)
            CopyString(directory, "");
        if (name)
            CopyString(name, "");
        if (extension)
            CopyString(extension, "");
    } else {
        // The retail executable imports this implementation from MSVCRT.dll.
        _splitpath(path, drive, directory, name, extension);
    }
    return 0;
}

// Original: COMBATFS.EXE 0x0040bd60
// FUNCTION: COMBATFS 0x0040bd60
BOOL IsNetworkPath(const char* path)
{
    if (path && path[0] == '\\' && path[1] == '\\')
        return TRUE;
    return FALSE;
}

// Original: COMBATFS.EXE 0x0040be50
// FUNCTION: COMBATFS 0x0040be50
ULONG GetApplicationDirectory(char* directory)
{
    strcpy(directory, g_executableDirectory);
    return 0;
}

// Reconstruction-only helper. Retail measures the separator even though
// the comparison only needs the final character.
inline void TrimLastCharacter(char* path, const char* separator)
{
    StringLength(separator);
    char* last = path;
    // Walk by character so a DBCS trail byte is never taken as '\'.
    while (*path) {
        last = path;
        path = CharNextA(path);
    }
    if (CompareStringsIgnoreCase(last, separator) == 0)
        *last = '\0';
}

// Original: COMBATFS.EXE 0x0040ca70
// FUNCTION: COMBATFS 0x0040ca70
void RemoveTrailingPathSeparator(char* path)
{
    TrimLastCharacter(path, "\\");
}

// Original: COMBATFS.EXE 0x0040ba40
// FUNCTION: COMBATFS 0x0040ba40
ULONG BuildFilePath(char* destination, const char* drive, const char* directory,
                    const char* name)
{
    // STRING: COMBATFS 0x0041c8c4
    char path[2 * MAX_PATH] = "";
    if (!destination)
        return -1;
    if (drive && StringLength(drive)) {
        AppendString(path, drive);
        if (StringLength(path) == 1)
            AppendString(path, ":");
        RemoveTrailingPathSeparator(path);
    }
    if (directory && StringLength(directory)) {
        if (*directory != '\\' && StringLength(path))
            AppendString(path, "\\");
        AppendString(path, directory);
        RemoveTrailingPathSeparator(path);
    }
    if (name && StringLength(name)) {
        if (*name != '\\' && StringLength(path))
            AppendString(path, "\\");
        AppendString(path, name);
    }
    if (StringLength(path) >= MAX_PATH) {
        *destination = '\0';
        return -1;
    }
    CopyString(destination, path);
    return 0;
}
