#ifndef COMBATFS_HARDWARE_OPTIONS_H
#define COMBATFS_HARDWARE_OPTIONS_H

#include "hardware_settings.h"

#ifdef __cplusplus
extern "C" {
#endif

extern const char g_hardwareSection[];

void ReadHardwareOption(HARDWARE_SETTINGS* settings, ULONG mask, const char* key, BOOL defaultValue);
BOOL WriteHardwareOption(HARDWARE_SETTINGS* settings, ULONG mask, const char* key, BOOL defaultValue);

#ifdef __cplusplus
}
#endif

#endif
