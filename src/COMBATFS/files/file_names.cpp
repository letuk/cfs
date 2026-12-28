#include "files.h"
#include "paths.h"
#include "resources/strings.h"
#include "memory/memory.h"
#include <stdlib.h>

// Original: COMBATFS.EXE 0x0040b320
// FUNCTION: COMBATFS 0x0040b320
ULONG GetTemporaryFileName(char* destination, const char* path)
{
    char prefix[] = "";
    // The retail stack layout gives the drive component a 256-byte buffer.
    char drive[256];
    char directory[MAX_PATH];
    char temporaryDirectory[MAX_PATH];
    char applicationDirectory[MAX_PATH];
    char name[MAX_PATH];
    if (!path) {
        GetApplicationDirectory(applicationDirectory);
        SplitFilePath(applicationDirectory, drive, directory, NULL, NULL);
        BuildFilePath(temporaryDirectory, drive, directory, NULL);
    } else {
        SplitFilePath(path, drive, directory, name, NULL);
        BuildFilePath(temporaryDirectory, drive, directory, name);
    }
    if (!GetTempFileNameA(temporaryDirectory, prefix, 0, destination))
        return -1;
    DeleteFileA(destination);
    destination[StringLength(destination) - 4] = '\0';
    return 0;
}

// Original: COMBATFS.EXE 0x0040c4d0
// FUNCTION: COMBATFS 0x0040c4d0
ULONG GetFileNameLength(const char* name, FILETYPE type, ULONG* length)
{
    char placeholder[] = "a.x";
    char* typedPath = NULL;
    char drive[256];
    char directory[MAX_PATH];
    char filename[512];
    char path[2 * MAX_PATH];
    char fullPath[2 * MAX_PATH];

    // Retail branches from every failed step to the same cleanup at 0x0040c615.
    if (AllocateTypedFilePath(&typedPath, name, type) != 0) {
        goto failure;
    }
    if (SplitFilePath(name, drive, directory, filename, NULL) != 0) {
        goto failure;
    }
    if (*drive) {
        *length = StringLength(typedPath);
        if (typedPath)
            FreeMemory((void**)&typedPath);
        return 0;
    }

    // Resolve a relative name against the current directory.
    if (BuildFilePath(path, drive, directory, placeholder) != 0) {
        goto failure;
    }
    if (!_fullpath(fullPath, path, sizeof(fullPath))) {
        goto failure;
    }
    if (SplitFilePath(fullPath, drive, directory, NULL, NULL) != 0) {
        goto failure;
    }
    if (BuildFilePath(path, drive, directory, filename) != 0) {
        goto failure;
    }
    if (typedPath)
        FreeMemory((void**)&typedPath);
    if (AllocateTypedFilePath(&typedPath, path, type) != 0) {
failure:
        *length = -1;
        if (typedPath)
            FreeMemory((void**)&typedPath);
        return -1;
    }
    *length = StringLength(typedPath);
    if (typedPath)
        FreeMemory((void**)&typedPath);
    return 0;
}
