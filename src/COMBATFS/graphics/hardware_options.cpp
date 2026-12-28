#include "hardware_options.h"
#include "application/application_state.h"

// GLOBAL: COMBATFS 0x0041e558
HARDWARE_SETTINGS g_hardwareSettings;

// GLOBAL: COMBATFS 0x00419150
const char g_hardwareSection[] = "HARDWARE";

// Original: COMBATFS.EXE 0x00417cc0
// FUNCTION: COMBATFS 0x00417cc0
BOOL WriteHardwareOption(HARDWARE_SETTINGS* settings, ULONG mask, const char* key, BOOL defaultValue)
{
    ULONG option = settings->Options & mask;
    BOOL enabled = option != 0;
    if (enabled == defaultValue)
        return WritePrivateProfileStringA(g_hardwareSection, key, NULL, g_profilePath);
    if (option)
        return WritePrivateProfileStringA(g_hardwareSection, key, "1", g_profilePath);
    return WritePrivateProfileStringA(g_hardwareSection, key, "0", g_profilePath);
}

// Original: COMBATFS.EXE 0x00417d40
// FUNCTION: COMBATFS 0x00417d40
void ReadHardwareOption(HARDWARE_SETTINGS* settings, ULONG mask, const char* key, BOOL defaultValue)
{
    if (GetPrivateProfileIntA(g_hardwareSection, key, defaultValue, g_profilePath))
        settings->Options |= mask;
    else
        settings->Options &= ~mask;
}
