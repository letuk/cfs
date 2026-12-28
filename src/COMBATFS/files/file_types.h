#ifndef COMBATFS_FILE_TYPES_H
#define COMBATFS_FILE_TYPES_H

#include <windows.h>

#include <fs6/file_types.h>

#ifdef __cplusplus
extern "C" {
#endif

extern const char* g_builtinFileExtensions[TYPE_ADDON_BASE];
extern int g_registeredFileTypeCount;
extern char** g_registeredFileExtensions;

ULONG FindFileType(char* extension, FILETYPE* type);
ULONG RegisterFileType(char* extension, FILETYPE* type);
ULONG GetFileTypeExtension(FILETYPE type, char* extension);
ULONG SplitFilePath(const char* path, char* drive, char* directory, char* name,
                    FILETYPE* type);

#ifdef __cplusplus
}
#endif

#endif
