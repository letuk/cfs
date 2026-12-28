#ifndef COMBATFS_FILE_SEARCH_H
#define COMBATFS_FILE_SEARCH_H

#include "file_types.h"

#ifdef __cplusplus
extern "C" {
#endif

// Original public result layout and member names from FrontUI.pdb (0x11ce).
typedef struct FINDDATA FINDDATA;
struct FINDDATA
{
    char filename[MAX_PATH];
    FILETYPE filetype;
    ULONG filesize;
    int file_writable;
};

// The original C ABI uses opaque void* search handles, not virtual objects.
ULONG OpenFileSearch(void** search, const char* directory, const char* pattern,
                     FILETYPE type);
ULONG NextFileSearch(void* search, FINDDATA* result);
ULONG CloseFileSearch(void** search);

#ifdef __cplusplus
}
#endif

#endif
