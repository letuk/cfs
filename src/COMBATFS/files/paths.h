#ifndef COMBATFS_PATHS_H
#define COMBATFS_PATHS_H

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

// Reconstructed names for the path services and their DBCS-aware helpers.
ULONG BuildFilePath(char* destination, const char* drive, const char* directory,
                    const char* name);
void RemoveTrailingPathSeparator(char* path);
ULONG SplitPathComponents(const char* path, char* drive, char* directory,
                          char* name, char* extension);
BOOL IsNetworkPath(const char* path);
ULONG GetApplicationDirectory(char* directory);
ULONG ValidateFileName(const char* name);
ULONG ValidateFilePath(const char* path);

#ifdef __cplusplus
}
#endif

#endif
