// The provider declaration set affects AllocateTypedFilePath register
// allocation in VC5. The original include list is unknown.
#include "modules/modules.h"
#include "files.h"
#include "files_internal.h"
#include "file_errors.h"
#include "memory/memory.h"
#include "paths.h"
#include "resources/strings.h"
#include <stddef.h>
#include <string.h>

typedef char VerifyUInt64Layout[
    sizeof(UINT64) == 8 && offsetof(UINT64, lo) == 0 && offsetof(UINT64, hi) == 4 ? 1 : -1];

// Original: COMBATFS.EXE 0x0040c830
// FUNCTION: COMBATFS 0x0040c830
ULONG AllocateTypedFilePath(char** destination, const char* name, FILETYPE type)
{
    char extension[256];
    if (GetFileTypeExtension(type, extension) == (ULONG)-1)
        return -1;
    AllocateMemory(1, strlen(name) + strlen(extension) + 1, (void**)destination, FALSE);
    strcpy(*destination, name);
    strcat(*destination, extension);
    return 0;
}

// Original: COMBATFS.EXE 0x0040b410
// FUNCTION: COMBATFS 0x0040b410
ULONG FileExists(const char* name, FILETYPE type)
{
    char* path;
    ULONG result = 0;
    if (AllocateTypedFilePath(&path, name, type) != 0)
        return -1;
    if (GetFileAttributesA(path) == 0xffffffffUL)
        result = -1;
    FreeMemory((void**)&path);
    return result;
}

// Original: COMBATFS.EXE 0x0040b460
// FUNCTION: COMBATFS 0x0040b460
ULONG CreateFileRecord(AFILE** file, const char* name, FILETYPE type)
{
    AllocateMemory(1, sizeof(AFILE), (void**)file, FALSE);
    if (AllocateTypedFilePath(&(*file)->path, name, type) != 0) {
        FreeMemory((void**)file);
        return -1;
    }
    (*file)->type = type;
    (*file)->mode = OPEN_READ_WRITE;
    (*file)->handle = CreateFileA((*file)->path, GENERIC_READ | GENERIC_WRITE,
                                 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if ((*file)->handle == INVALID_HANDLE_VALUE) {
        FreeMemory((void**)&(*file)->path);
        FreeMemory((void**)file);
        return -1;
    }
    return 0;
}

// Original: COMBATFS.EXE 0x0040b4f0
// FUNCTION: COMBATFS 0x0040b4f0
ULONG CreateFileDirectory(const char* name)
{
    char* path = NULL;
    if (AllocateTypedFilePath(&path, name, TYPE_NONE) != 0)
        return -1;
    // Retail returns immediately on failure, leaving the allocated path live.
    if (!CreateDirectoryA(path, NULL))
        return -1;
    return FreeMemory((void**)&path) != 0 ? (ULONG)-1 : 0;
}

// Original: COMBATFS.EXE 0x0040b540
// FUNCTION: COMBATFS 0x0040b540
ULONG OpenFileRecord(AFILE** file, const char* name, FILETYPE type, FILEMODE mode)
{
    AllocateMemory(1, sizeof(AFILE), (void**)file, FALSE);
    if (!*file) {
        g_fileError = 0;
        return -1;
    }
    if (AllocateTypedFilePath(&(*file)->path, name, type) != 0) {
        FreeMemory((void**)file);
        return -1;
    }
    (*file)->type = type;
    (*file)->mode = mode;
    switch (mode) {
    case OPEN_READ:
        (*file)->handle = CreateFileA((*file)->path, GENERIC_READ, 0, NULL,
                                     OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        break;
    case OPEN_READ_WRITE:
        (*file)->handle = CreateFileA((*file)->path, GENERIC_READ | GENERIC_WRITE,
                                     0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        break;
    case OPEN_WRITE:
        (*file)->handle = CreateFileA((*file)->path, GENERIC_WRITE, 0, NULL,
                                     OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        break;
    case OPEN_APPEND:
        (*file)->handle = CreateFileA((*file)->path, GENERIC_WRITE, 0, NULL,
                                     OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        SetFilePointer((*file)->handle, 0, NULL, FILE_END);
        break;
    default:
        (*file)->handle = INVALID_HANDLE_VALUE;
        break;
    }
    if ((*file)->handle == INVALID_HANDLE_VALUE) {
        g_fileError = GetLastError();
        FreeMemory((void**)&(*file)->path);
        FreeMemory((void**)file);
        return -1;
    }
    return 0;
}

// Original: COMBATFS.EXE 0x0040b680
// FUNCTION: COMBATFS 0x0040b680
ULONG CloseFileRecord(AFILE* file)
{
    ULONG result = 0;
    if (!file) {
        g_fileError = 0;
        return -1;
    }
    BOOL closed = CloseHandle(file->handle);
    if (!closed) {
        g_fileError = GetLastError();
        result = -1;
    }
    FreeMemory((void**)&file->path);
    FreeMemory((void**)&file);
    return result;
}

// Original: COMBATFS.EXE 0x0040b6d0
// FUNCTION: COMBATFS 0x0040b6d0
ULONG ReadFileRecord(AFILE* file, void* buffer, ULONG size, ULONG* bytesRead)
{
    DWORD transferred;
    if (bytesRead)
        *bytesRead = 0;
    if (file) {
        BOOL success = ReadFile(file->handle, buffer, size, &transferred, NULL);
        if (bytesRead)
            *bytesRead = transferred;
        if (success)
            return 0;
        g_fileError = GetLastError();
    }
    return -1;
}

// Original: COMBATFS.EXE 0x0040b730
// FUNCTION: COMBATFS 0x0040b730
ULONG WriteFileRecord(AFILE* file, void* buffer, ULONG size, ULONG* bytesWritten)
{
    DWORD transferred;
    if (bytesWritten)
        *bytesWritten = 0;
    if (!file)
        return -1;
    BOOL success = WriteFile(file->handle, buffer, size, &transferred, NULL);
    if (bytesWritten)
        *bytesWritten = transferred;
    return success ? 0 : (ULONG)-1;
}

// Original: COMBATFS.EXE 0x0040b780
// FUNCTION: COMBATFS 0x0040b780
ULONG GetFileRecordAttributes(ULONG* attributes, const char* name, FILETYPE type)
{
    char* path;
    if (AllocateTypedFilePath(&path, name, type) != 0)
        return -1;
    DWORD native = GetFileAttributesA(path);
    if (native == 0xffffffffUL) {
        FreeMemory((void**)&path);
        return -1;
    }
    *attributes = 0;
    if (native & FILE_ATTRIBUTE_NORMAL)
        *attributes = FileAttributeNormal;
    if (native & FILE_ATTRIBUTE_ARCHIVE)
        *attributes |= FileAttributeArchive;
    if (native & FILE_ATTRIBUTE_READONLY)
        *attributes |= FileAttributeReadOnly;
    if (native & FILE_ATTRIBUTE_HIDDEN)
        *attributes |= FileAttributeHidden;
    if (native & FILE_ATTRIBUTE_DIRECTORY)
        *attributes |= FileAttributeDirectory;
    FreeMemory((void**)&path);
    return 0;
}

// Original: COMBATFS.EXE 0x0040b800
// FUNCTION: COMBATFS 0x0040b800
ULONG SetFileRecordAttributes(ULONG attributes, const char* name, FILETYPE type)
{
    char* path;
    if (AllocateTypedFilePath(&path, name, type) != 0)
        return -1;
    if (GetFileAttributesA(path) == 0xffffffffUL) {
        FreeMemory((void**)&path);
        return -1;
    }
    DWORD native = 0;
    if (attributes & FileAttributeNormal)
        native = FILE_ATTRIBUTE_NORMAL;
    if (attributes & FileAttributeArchive)
        native |= FILE_ATTRIBUTE_ARCHIVE;
    if (attributes & FileAttributeReadOnly)
        native |= FILE_ATTRIBUTE_READONLY;
    if (attributes & FileAttributeHidden)
        native |= FILE_ATTRIBUTE_HIDDEN;
    if (attributes & FileAttributeDirectory)
        native |= FILE_ATTRIBUTE_DIRECTORY;
    BOOL success = SetFileAttributesA(path, native);
    FreeMemory((void**)&path);
    return success ? 0 : (ULONG)-1;
}

// Original: COMBATFS.EXE 0x0040b8a0
// FUNCTION: COMBATFS 0x0040b8a0
ULONG SetFileRecordPosition(AFILE* file, ULONG distance, FILEPOSITION origin)
{
    if (!file) {
        g_fileError = 0;
        return -1;
    }
    if (GetFileSize(file->handle, NULL) < distance) {
        g_fileError = 0;
        return -1;
    }
    if (SetFilePointer(file->handle, distance, NULL, origin) == 0xffffffffUL) {
        g_fileError = GetLastError();
        return -1;
    }
    return 0;
}

// Original: COMBATFS.EXE 0x0040b910
// FUNCTION: COMBATFS 0x0040b910
ULONG GetFileRecordPosition(AFILE* file, ULONG* position)
{
    if (!file)
        return -1;
    *position = SetFilePointer(file->handle, 0, NULL, FILE_CURRENT);
    return 0;
}

// Original: COMBATFS.EXE 0x0040b940
// FUNCTION: COMBATFS 0x0040b940
ULONG GetFileRecordSize(AFILE* file, ULONG* size)
{
    if (!file)
        return -1;
    *size = GetFileSize(file->handle, NULL);
    return 0;
}

// Original: COMBATFS.EXE 0x0040b970
// FUNCTION: COMBATFS 0x0040b970
ULONG SetFileRecordSize(AFILE* file, ULONG size)
{
    if (!file)
        return -1;
    DWORD position = SetFilePointer(file->handle, 0, NULL, FILE_CURRENT);
    SetFilePointer(file->handle, size, NULL, FILE_BEGIN);
    SetEndOfFile(file->handle);
    SetFilePointer(file->handle, position, NULL, FILE_BEGIN);
    return 0;
}

// Original: COMBATFS.EXE 0x0040c190
// FUNCTION: COMBATFS 0x0040c190
ULONG DeleteTypedFile(const char* name, FILETYPE type)
{
    char* path;
    if (AllocateTypedFilePath(&path, name, type) != 0)
        return -1;
    if (!DeleteFileA(path)) {
        FreeMemory((void**)&path);
        return -1;
    }
    FreeMemory((void**)&path);
    return 0;
}

// Original: COMBATFS.EXE 0x0040c1e0
// FUNCTION: COMBATFS 0x0040c1e0
ULONG CopyTypedFile(const char* destination, FILETYPE destinationType,
                    const char* source, FILETYPE sourceType)
{
    char* destinationPath;
    char* sourcePath;
    if (AllocateTypedFilePath(&sourcePath, source, sourceType) != 0)
        return -1;
    if (AllocateTypedFilePath(&destinationPath, destination, destinationType) != 0) {
        FreeMemory((void**)&sourcePath);
        return -1;
    }
    if (!CopyFileA(sourcePath, destinationPath, TRUE)) {
        FreeMemory((void**)&sourcePath);
        FreeMemory((void**)&destinationPath);
        return -1;
    }
    FreeMemory((void**)&sourcePath);
    FreeMemory((void**)&destinationPath);
    return 0;
}

// Original: COMBATFS.EXE 0x0040c270
// FUNCTION: COMBATFS 0x0040c270
ULONG MoveTypedFile(const char* destination, FILETYPE destinationType,
                    const char* source, FILETYPE sourceType)
{
    char* destinationPath;
    char* sourcePath;
    if (AllocateTypedFilePath(&sourcePath, source, sourceType) != 0)
        return -1;
    if (AllocateTypedFilePath(&destinationPath, destination, destinationType) != 0) {
        FreeMemory((void**)&sourcePath);
        return -1;
    }
    if (!MoveFileA(sourcePath, destinationPath)) {
        FreeMemory((void**)&sourcePath);
        FreeMemory((void**)&destinationPath);
        return -1;
    }
    FreeMemory((void**)&sourcePath);
    FreeMemory((void**)&destinationPath);
    return 0;
}

// Original: COMBATFS.EXE 0x0040bd80
// FUNCTION: COMBATFS 0x0040bd80
ULONG GetFreeDiskSpace(const char* path, UINT64* freeBytes)
{
    char applicationDirectory[MAX_PATH];
    char drive[256];
    DWORD sectorsPerCluster, bytesPerSector, numberOfFreeClusters, totalNumberOfClusters;
    if (!path) {
        GetApplicationDirectory(applicationDirectory);
        SplitFilePath(applicationDirectory, drive, NULL, NULL, NULL);
    } else {
        SplitFilePath(path, drive, NULL, NULL, NULL);
    }
    AppendString(drive, "\\");
    freeBytes->hi = 0;
    freeBytes->lo = 0;
    if (!GetDiskFreeSpaceA(drive, &sectorsPerCluster, &bytesPerSector,
                           &numberOfFreeClusters, &totalNumberOfClusters))
        return -1;
    sectorsPerCluster = bytesPerSector * sectorsPerCluster;
    // Retail evidence: the 32x32->64 bit product is an __asm block. The
    // function has the EBP frame VC5 builds around inline assembly, and the
    // surrounding C reads and writes the variables through memory.
    ULARGE_INTEGER bytes;
    __asm {
        mov eax, sectorsPerCluster
        mul numberOfFreeClusters
        mov bytes.LowPart, eax
        mov bytes.HighPart, edx
    }
    freeBytes->lo = bytes.LowPart;
    freeBytes->hi = bytes.HighPart;
    return 0;
}

// Original: COMBATFS.EXE 0x0040be40 (shared with the CRT _matherr handler)
ULONG GetFileDiskType()
{
    return 0;
}
