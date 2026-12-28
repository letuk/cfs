#ifndef COMBATFS_COMMAND_LINE_H
#define COMBATFS_COMMAND_LINE_H

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

const char* FindCommandLineOption(const char* commandLine, const char* name);
LONG CopyCommandLineValue(const char* value, char* destination, ULONG capacity);
LONG ReadCommandLineString(const char* name, char* destination, ULONG capacity);
LONG ReadCommandLineInteger(const char* name, int* value);
LONG ReadCommandLineDouble(const char* name, double* value);
ULONG GetCommandLineOptionState(const char* name);

#ifdef __cplusplus
}
#endif

#endif
