#ifndef COMBATFS_PRIVATE_PROFILE_H
#define COMBATFS_PRIVATE_PROFILE_H

#include "files/file_types.h"

#ifdef __cplusplus
extern "C" {
#endif

BOOL HasPrivateProfileSection(const char* section, const char* file, FILETYPE type);
BOOL HasPrivateProfileKeyword(const char* section, const char* keyword, const char* file, FILETYPE type);
ULONG ClearPrivateProfileSection(const char* section, const char* file, FILETYPE type);
ULONG ReadPrivateProfileInteger(const char* section, const char* keyword, ULONG* value, const char* file, FILETYPE type);
ULONG WritePrivateProfileInteger(const char* section, const char* keyword, ULONG value, const char* file, FILETYPE type);
ULONG FlushConfigurationFile(const char* file, FILETYPE type);
ULONG ReadPrivateProfileIntegerArray(const char* section, const char* keyword, ULONG* values, ULONG count, const char* file, FILETYPE type);
ULONG WritePrivateProfileIntegerArray(const char* section, const char* keyword, ULONG* values, ULONG count, const char* file, FILETYPE type);
ULONG ReadPrivateProfileDouble(const char* section, const char* keyword, double* value, const char* file, FILETYPE type);
ULONG WritePrivateProfileDouble(const char* section, const char* keyword, double value, const char* file, FILETYPE type);
ULONG ReadPrivateProfileDoubleArray(const char* section, const char* keyword, double* values, ULONG count, const char* file, FILETYPE type);
ULONG WritePrivateProfileDoubleArray(const char* section, const char* keyword, double* values, ULONG count, const char* file, FILETYPE type);
ULONG ReadPrivateProfileString(const char* section, const char* keyword, char* value, ULONG capacity, const char* file, FILETYPE type);
ULONG WritePrivateConfigurationString(const char* section, const char* keyword, const char* value, const char* file, FILETYPE type);

#ifdef __cplusplus
}
#endif

#endif
