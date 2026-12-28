#include "file_search.h"
#include "memory/memory.h"
#include "resources/strings.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

// Reconstructed private C record: allocation size and offsets are verified in
// the retail search services. The public ABI passes it only as void*.
struct FileSearch
{
    HANDLE handle;
    WIN32_FIND_DATAA data;
    FILETYPE type;
    BOOL available;
};

typedef char VerifyFileSearchLayout[
    sizeof(FileSearch) == 332 && offsetof(FileSearch, data) == 4 &&
    offsetof(FileSearch, type) == 324 && offsetof(FileSearch, available) == 328 ? 1 : -1];
typedef char VerifyFindDataLayout[
    sizeof(FINDDATA) == 272 && offsetof(FINDDATA, filetype) == 260 &&
    offsetof(FINDDATA, filesize) == 264 && offsetof(FINDDATA, file_writable) == 268 ? 1 : -1];

// Original: COMBATFS.EXE 0x0040be80
// FUNCTION: COMBATFS 0x0040be80
ULONG OpenFileSearch(void** search, const char* directory, const char* pattern,
                     FILETYPE type)
{
    FileSearch* state;
    char path[MAX_PATH];
    AllocateMemory(1, sizeof(FileSearch), (void**)&state, FALSE);
    state->type = type;
    state->available = FALSE;
    *path = '\0';
    if (directory) {
        strcat(path, directory);
        if (path[strlen(path) - 1] != '\\')
            strcat(path, "\\");
    }
    if (pattern)
        strcat(path, pattern);
    else
        strcat(path, "*");
    if (type == TYPE_ALL) {
        strcat(path, ".*");
    } else if (GetFileTypeExtension(type, path + strlen(path)) == (ULONG)-1) {
        FreeMemory((void**)&state);
        return -1;
    }
    state->handle = FindFirstFileA(path, &state->data);
    if (state->handle == INVALID_HANDLE_VALUE) {
        FreeMemory((void**)&state);
        return -1;
    }
    state->available = TRUE;
    *search = state;
    return 0;
}

// Original: COMBATFS.EXE 0x0040c040
// FUNCTION: COMBATFS 0x0040c040
ULONG NextFileSearch(void* search, FINDDATA* result)
{
    FileSearch* state = (FileSearch*)search;
    char extension[256];
    BOOL found = FALSE;
    while (!found) {
        if (!state->available)
            return -1;
        if (state->data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (CompareStrings(state->data.cFileName, ".") != 0 &&
                CompareStrings(state->data.cFileName, "..") != 0) {
                strcpy(result->filename, state->data.cFileName);
                result->filetype = TYPE_DIRECTORY;
                result->filesize = 0;
                found = TRUE;
            }
        } else {
            // Retail calls the imported CRT splitter directly here.
            _splitpath(state->data.cFileName, NULL, NULL, result->filename, extension);
            FindFileType(extension, &result->filetype);
            result->filesize = state->data.nFileSizeLow;
            if (state->data.dwFileAttributes & FILE_ATTRIBUTE_READONLY)
                result->file_writable = 0;
            else
                result->file_writable = 1;
            found = TRUE;
        }
        state->available = FALSE;
        if (FindNextFileA(state->handle, &state->data))
            state->available = TRUE;
    }
    return 0;
}

// Original: COMBATFS.EXE 0x0040c170
// FUNCTION: COMBATFS 0x0040c170
ULONG CloseFileSearch(void** search)
{
    FindClose(((FileSearch*)*search)->handle);
    FreeMemory(search);
    return 0;
}
