#include "files.h"
#include "memory/memory.h"
#include "files_internal.h"

// Original: COMBATFS.EXE 0x0040cac0
// FUNCTION: COMBATFS 0x0040cac0
ULONG MapTypedFile(const char* name, FILETYPE type, FILEMODE mode, void** view, ULONG* size)
{
    if (mode != OPEN_READ)
        return -1;
    if (!view)
        return -1;
    char* path;
    *view = NULL;
    if (AllocateTypedFilePath(&path, name, type) != 0)
        return -1;
    HANDLE file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL,
                              OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    FreeMemory((void**)&path);
    if (file == INVALID_HANDLE_VALUE)
        return -1;
    DWORD length = GetFileSize(file, NULL);
    if (size)
        *size = length;
    HANDLE mapping = CreateFileMappingA(file, NULL, PAGE_READONLY, 0, 0, NULL);
    CloseHandle(file);
    // Retail checks -1 here, although Win32 returns NULL for mapping failure.
    if (mapping == INVALID_HANDLE_VALUE)
        return -1;
    *view = MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, 0);
    CloseHandle(mapping);
    return *view ? 0 : (ULONG)-1;
}

// Original: COMBATFS.EXE 0x0040cbb0
// FUNCTION: COMBATFS 0x0040cbb0
ULONG UnmapTypedFile(void** view)
{
    if (view) {
        if (*view)
            UnmapViewOfFile(*view);
        *view = NULL;
    }
    return 0;
}

// Original: COMBATFS.EXE 0x0040cbe0
// FUNCTION: COMBATFS 0x0040cbe0
ULONG GetFileRecordTime(AFILE* file, UINT64* created, UINT64* accessed, UINT64* written)
{
    return GetFileTime(file->handle, (FILETIME*)created, (FILETIME*)accessed,
        (FILETIME*)written) ? 0 : (ULONG)-1;
}
