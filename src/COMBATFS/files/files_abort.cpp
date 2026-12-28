#include "files_internal.h"
#include "file_errors.h"
#include "memory/memory.h"
#include "resources/strings.h"

// Original: COMBATFS.EXE 0x0040c6f0
// FUNCTION: COMBATFS 0x0040c6f0
void OpenFileRecordOrAbort(AFILE** file, const char* name, FILETYPE type, FILEMODE mode)
{
    if (OpenFileRecord(file, name, type, mode) != 0)
        ReportFatalFileError(FileErrorOpen, name);
}

// Original: COMBATFS.EXE 0x0040c720
// FUNCTION: COMBATFS 0x0040c720
void ReadFileRecordOrAbort(AFILE* file, void* buffer, ULONG size, ULONG* bytesRead)
{
    if (ReadFileRecord(file, buffer, size, bytesRead) != 0)
        ReportFatalFileError(FileErrorRead, file ? file->path : NULL);
}

// Original: COMBATFS.EXE 0x0040c770
// FUNCTION: COMBATFS 0x0040c770
void SetFileRecordPositionOrAbort(AFILE* file, ULONG distance, FILEPOSITION origin)
{
    if (SetFileRecordPosition(file, distance, origin) != 0)
        ReportFatalFileError(FileErrorSeek, file ? file->path : NULL);
}

// Original: COMBATFS.EXE 0x0040c7b0
// FUNCTION: COMBATFS 0x0040c7b0
void CloseFileRecordOrAbort(AFILE* file)
{
    char filename[256];
    BOOL success = FALSE;
    *filename = '\0';
    if (file) {
        success = CloseHandle(file->handle);
        if (!success)
            CopyString(filename, file->path);
        FreeMemory((void**)&file->path);
        FreeMemory((void**)&file);
    }
    if (!success)
        ReportFatalFileError(FileErrorClose, filename);
}
