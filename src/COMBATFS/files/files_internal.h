#ifndef COMBATFS_FILES_INTERNAL_H
#define COMBATFS_FILES_INTERNAL_H

#include "files.h"
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// The PDB exposes AFILE only as an opaque struct passed to stdcall free
// functions. Allocation and field accesses in COMBATFS verify this 16-byte
// record. Member names are inferred; no C++ object or vtable is evidenced.
typedef struct AFILE AFILE;
struct AFILE
{
    HANDLE handle;
    char* path;
    FILEMODE mode;
    FILETYPE type;
};

typedef char VerifyFileRecordLayout[
    sizeof(AFILE) == 16 && offsetof(AFILE, path) == 4 &&
    offsetof(AFILE, mode) == 8 && offsetof(AFILE, type) == 12 ? 1 : -1];

#ifdef __cplusplus
}
#endif

#endif
