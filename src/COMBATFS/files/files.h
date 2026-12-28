#ifndef COMBATFS_FILES_H
#define COMBATFS_FILES_H

#include "file_types.h"
#include <fs6/files.h>

#ifdef __cplusplus
extern "C" {
#endif

extern DWORD g_fileError;

ULONG AllocateTypedFilePath(char** destination, const char* name, FILETYPE type);
ULONG FileExists(const char* name, FILETYPE type);
ULONG CreateFileRecord(AFILE** file, const char* name, FILETYPE type);
ULONG CreateFileDirectory(const char* name);
ULONG OpenFileRecord(AFILE** file, const char* name, FILETYPE type, FILEMODE mode);
ULONG CloseFileRecord(AFILE* file);
ULONG ReadFileRecord(AFILE* file, void* buffer, ULONG size, ULONG* bytesRead);
ULONG WriteFileRecord(AFILE* file, void* buffer, ULONG size, ULONG* bytesWritten);
ULONG GetFileRecordAttributes(ULONG* attributes, const char* name, FILETYPE type);
ULONG SetFileRecordAttributes(ULONG attributes, const char* name, FILETYPE type);
ULONG SetFileRecordPosition(AFILE* file, ULONG distance, FILEPOSITION origin);
ULONG GetFileRecordPosition(AFILE* file, ULONG* position);
ULONG GetFileRecordSize(AFILE* file, ULONG* size);
ULONG SetFileRecordSize(AFILE* file, ULONG size);
ULONG DeleteTypedFile(const char* name, FILETYPE type);
ULONG CopyTypedFile(const char* destination, FILETYPE destinationType,
                    const char* source, FILETYPE sourceType);
ULONG MoveTypedFile(const char* destination, FILETYPE destinationType,
                    const char* source, FILETYPE sourceType);
ULONG GetFreeDiskSpace(const char* path, UINT64* freeBytes);
ULONG GetFileRecordTime(AFILE* file, UINT64* created, UINT64* accessed, UINT64* written);
ULONG GetTemporaryFileName(char* destination, const char* path);
ULONG GetFileNameLength(const char* name, FILETYPE type, ULONG* length);
void OpenFileRecordOrAbort(AFILE** file, const char* name, FILETYPE type, FILEMODE mode);
void ReadFileRecordOrAbort(AFILE* file, void* buffer, ULONG size, ULONG* bytesRead);
void SetFileRecordPositionOrAbort(AFILE* file, ULONG distance, FILEPOSITION origin);
void CloseFileRecordOrAbort(AFILE* file);
ULONG MapTypedFile(const char* name, FILETYPE type, FILEMODE mode, void** view, ULONG* size);
ULONG UnmapTypedFile(void** view);
ULONG GetFileDiskType();

#ifdef __cplusplus
}
#endif

#endif
