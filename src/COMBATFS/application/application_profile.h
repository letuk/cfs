#ifndef COMBATFS_APPLICATION_PROFILE_H
#define COMBATFS_APPLICATION_PROFILE_H

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

BOOL HasApplicationProfileSection(const char* section);
BOOL HasApplicationProfileKeyword(const char* section, const char* keyword);
ULONG ClearApplicationProfileSection(const char* section);
ULONG ReadApplicationProfileInteger(const char* section, const char* keyword, ULONG* value);
ULONG WriteApplicationProfileInteger(const char* section, const char* keyword, ULONG value);
ULONG ReadApplicationProfileIntegerArray(const char* section, const char* keyword, ULONG* values, ULONG count);
ULONG WriteApplicationProfileIntegerArray(const char* section, const char* keyword, ULONG* values, ULONG count);
ULONG ReadApplicationProfileDouble(const char* section, const char* keyword, double* value);
ULONG WriteApplicationProfileDouble(const char* section, const char* keyword, double value);
ULONG ReadApplicationProfileDoubleArray(const char* section, const char* keyword, double* values, ULONG count);
ULONG WriteApplicationProfileDoubleArray(const char* section, const char* keyword, double* values, ULONG count);
ULONG ReadApplicationProfileString(const char* section, const char* keyword, char* value, ULONG capacity);
ULONG WriteApplicationProfileString(const char* section, const char* keyword, const char* value);

#ifdef __cplusplus
}
#endif

#endif
