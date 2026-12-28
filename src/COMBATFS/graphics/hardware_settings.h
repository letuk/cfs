#ifndef COMBATFS_HARDWARE_SETTINGS_H
#define COMBATFS_HARDWARE_SETTINGS_H

#include <windows.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Shared C ABI, recovered from FrontUI.pdb type 0x134c (field list 0x134b).
// Member names, types and offsets are original; the global name is inferred.
typedef struct HARDWARE_SETTINGS HARDWARE_SETTINGS;
struct HARDWARE_SETTINGS
{
    char Device[128];
    const GUID* DriverID;
    char Mode[40];
    ULONG Options;
    ULONG ModeW;
    ULONG ModeH;
    ULONG ModeC;
    ULONG ModeZ;
    ULONG Memory;
    char** List;
};

typedef char VerifyHardwareSettings[
    sizeof(HARDWARE_SETTINGS) == 200 &&
    offsetof(HARDWARE_SETTINGS, DriverID) == 128 &&
    offsetof(HARDWARE_SETTINGS, Mode) == 132 &&
    offsetof(HARDWARE_SETTINGS, Options) == 172 &&
    offsetof(HARDWARE_SETTINGS, ModeW) == 176 &&
    offsetof(HARDWARE_SETTINGS, ModeH) == 180 &&
    offsetof(HARDWARE_SETTINGS, ModeC) == 184 &&
    offsetof(HARDWARE_SETTINGS, ModeZ) == 188 &&
    offsetof(HARDWARE_SETTINGS, Memory) == 192 &&
    offsetof(HARDWARE_SETTINGS, List) == 196 ? 1 : -1];

extern HARDWARE_SETTINGS g_hardwareSettings;

// Commands of the FS6API hardware_settings provider (names inferred).
enum
{
    HARDWARE_SETTINGS_LOAD = 1,
    HARDWARE_SETTINGS_LOAD_DEFAULTS = 2,
    HARDWARE_SETTINGS_ENUMERATE_DEVICES = 3,
    HARDWARE_SETTINGS_ENUMERATE_MODES = 4,
    HARDWARE_SETTINGS_SAVE = 5,
    HARDWARE_SETTINGS_SAVE_DEFAULTS = 6
};

ULONG ProcessHardwareSettings(ULONG command, HARDWARE_SETTINGS* settings, ULONG reserved);
ULONG LoadHardwareSettings(HARDWARE_SETTINGS* settings, BOOL defaultsOnly);
ULONG SaveHardwareSettings(HARDWARE_SETTINGS* settings, BOOL defaultsOnly);
ULONG EnumerateDisplayDevices(HARDWARE_SETTINGS* settings);
ULONG EnumerateDisplayModes(HARDWARE_SETTINGS* settings);

#ifdef __cplusplus
}
#endif

#endif
