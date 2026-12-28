#ifndef FS6_FILES_H
#define FS6_FILES_H

#include <windows.h>
#include "file_types.h"

#ifdef __cplusplus
extern "C" {
#endif

// Original opaque C interface and enum names from english/FrontUI.pdb.
typedef struct AFILE AFILE;

// Original two-word unsigned quantity (PDB type 0x11a2), not a Windows typedef.
typedef struct UINT64 UINT64;
struct UINT64
{
    ULONG lo;
    ULONG hi;
};

typedef enum FILEMODE
{
    OPEN_READ = 0,
    OPEN_READ_WRITE = 1,
    OPEN_WRITE = 2,
    OPEN_APPEND = 3
} FILEMODE;

typedef enum FILEPOSITION
{
    POSITION_BEGINNING = 0,
    POSITION_CURRENT = 1,
    POSITION_END = 2
} FILEPOSITION;

// Reconstructed names for the simulator's attribute bits, distinct from Win32.
typedef enum FileAttributeBits
{
    FileAttributeNormal = 1,
    FileAttributeReadOnly = 2,
    FileAttributeArchive = 4,
    FileAttributeHidden = 8,
    FileAttributeDirectory = 16
} FileAttributeBits;

#ifdef __cplusplus
}
#endif

#endif
