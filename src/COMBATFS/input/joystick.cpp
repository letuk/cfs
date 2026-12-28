#include "joystick.h"
#include "graphics/graphics_initialization.h"
#include "memory/memory.h"
#include "resources/resources.h"
#include "resources/strings.h"
#include <regstr.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// GLOBAL: COMBATFS 0x0041c260
BOOL g_joystickPovCentered = TRUE;

// Devices are probed one more per enumeration until all are known; the last
// newly probed device is polled repeatedly first to let its driver settle.
// GLOBAL: COMBATFS 0x0041c264
BOOL g_joystickProbeIncremental = TRUE;

// GLOBAL: COMBATFS 0x0041c268
UINT g_joystickProbeLimit = 1;

// Default label texts, replaced from string resources 0x8012 and 0x8013.
// GLOBAL: COMBATFS 0x0041c270
char g_joystickButtonLabel[56] = "IDS_CUSTOM_CONTROLS_BUTTON_TEXT goes here! ";

// GLOBAL: COMBATFS 0x0041c2a8
char g_joystickAxisLabel[52] = "IDS_CUSTOM_CONTROLS_AXIS_TEXT goes here! ";

// GLOBAL: COMBATFS 0x0041c9f8
JoystickDevice g_joysticks[16] = {0};

// GLOBAL: COMBATFS 0x0041e378
BOOL g_joysticksEnumerated = FALSE;

// GLOBAL: COMBATFS 0x0041e37c
ULONG g_joystickCount = 0;

// GLOBAL: COMBATFS 0x0041e380
BOOL g_joystickLabelsLoaded = FALSE;

// GLOBAL: COMBATFS 0x0041e384
ULONG g_joystickButtonLabelLength = 0;

// GLOBAL: COMBATFS 0x0041e388
ULONG g_joystickAxisLabelLength = 0;

// Original: COMBATFS.EXE 0x0040cd80
// FUNCTION: COMBATFS 0x0040cd80
ULONG CountJoysticks()
{
    ULONG attached = 0;
    UINT devices = joyGetNumDevs();
    if (!devices)
        return 0;
    if (!g_joystickCount)
        FillMemoryBlock(g_joysticks, 0, sizeof(g_joysticks));
    for (UINT id = 0; id < 16; ++id) {
        if (id >= devices || id >= g_joystickProbeLimit)
            break;
        JOYINFOEX info;
        if (g_joystickProbeIncremental && id == g_joystickProbeLimit - 1) {
            for (int poll = 16; poll; --poll) {
                info.dwSize = sizeof(info);
                info.dwFlags = JOY_RETURNALL;
                joyGetPosEx(id, &info);
                Sleep(10);
            }
            Sleep(100);
        }
        info.dwSize = sizeof(info);
        info.dwFlags = JOY_RETURNALL;
        if (joyGetPosEx(id, &info) == JOYERR_NOERROR) {
            ++attached;
            ULONG index;
            for (index = 0; index < g_joystickCount; ++index) {
                if (g_joysticks[index].device == id + 1)
                    break;
            }
            if (index >= g_joystickCount) {
                joyGetDevCapsA(id, &g_joysticks[g_joystickCount].caps, sizeof(JOYCAPSA));
                g_joysticks[g_joystickCount++].device = id + 1;
            }
        }
    }
    if (g_joystickProbeIncremental && g_joystickProbeLimit < devices)
        ++g_joystickProbeLimit;
    else
        g_joystickProbeIncremental = FALSE;
    g_joysticksEnumerated = TRUE;
    return attached;
}

// Original: COMBATFS.EXE 0x0040cef0
// FUNCTION: COMBATFS 0x0040cef0
ULONG GetJoystickData(JOYID id, JOYDATA* data)
{
    WORD available = 0;
    if (!g_joysticksEnumerated)
        return -1;
    if (!g_graphicsWindowState)
        return -1;
    UINT device = g_joysticks[id].device - 1;
    if (device > 16)
        return -1;
    UINT caps = g_joysticks[id].caps.wCaps;
    if (caps & JOYCAPS_HASPOV)
        available = 0x40;
    if (caps & JOYCAPS_HASV)
        available |= 0x20;
    if (caps & JOYCAPS_HASU)
        available |= 0x10;
    if (caps & JOYCAPS_HASR)
        available |= 0x08;
    if (caps & JOYCAPS_HASZ)
        available |= 0x04;
    JOYINFOEX info;
    info.dwSize = sizeof(info);
    info.dwFlags = JOY_RETURNALL | JOY_RETURNCENTERED;
    // X and Y are always available.
    data->axis_flags &= available | 0x03;
    MMRESULT result = joyGetPosEx(device, &info);
    if (result != JOYERR_NOERROR)
        return -1;
    DWORD mask = 1;
    for (int n = 0; mask; mask <<= 1, ++n)
        data->button[n] = (mask & info.dwButtons) != 0;
    // Buttons 32..40 report the point-of-view hat directions and release.
    memset(&data->button[32], 0, 32 * sizeof(data->button[0]));
    if (g_joysticks[id].caps.wCaps & JOYCAPS_HASPOV) {
        // The low-angle branch jumps directly to the shared north case
        // at 0x0040d01d, skipping both high-angle checks.
        if (info.dwPOV < 2250) {
            goto north;
        } else if (info.dwPOV >= 33750 && info.dwPOV < 35900) {
north:
            data->button[32] = 1;
            g_joystickPovCentered = FALSE;
        } else if (info.dwPOV < 6750) {
            data->button[33] = 1;
            g_joystickPovCentered = FALSE;
        } else if (info.dwPOV < 11250) {
            data->button[34] = 1;
            g_joystickPovCentered = FALSE;
        } else if (info.dwPOV < 15750) {
            data->button[35] = 1;
            g_joystickPovCentered = FALSE;
        } else if (info.dwPOV < 20250) {
            data->button[36] = 1;
            g_joystickPovCentered = FALSE;
        } else if (info.dwPOV < 24750) {
            data->button[37] = 1;
            g_joystickPovCentered = FALSE;
        } else if (info.dwPOV < 29250) {
            data->button[38] = 1;
            g_joystickPovCentered = FALSE;
        } else if (info.dwPOV < 33750) {
            data->button[39] = 1;
            g_joystickPovCentered = FALSE;
        } else if (info.dwPOV == JOY_POVCENTERED && !g_joystickPovCentered) {
            data->button[40] = 1;
            g_joystickPovCentered = TRUE;
        }
    }
    ULONG flags = data->axis_flags;
    if (flags & 0x01)
        data->axis[0] = info.dwXpos - 0x8000;
    if (flags & 0x02)
        data->axis[1] = info.dwYpos - 0x8000;
    if (flags & 0x04)
        data->axis[2] = info.dwZpos - 0x8000;
    if (flags & 0x08)
        data->axis[3] = info.dwRpos - 0x8000;
    if (flags & 0x10)
        data->axis[4] = info.dwUpos - 0x8000;
    if (flags & 0x20)
        data->axis[5] = info.dwVpos - 0x8000;
    if (flags & 0x40)
        data->axis[6] = info.dwPOV;
    return 0;
}

// Original: COMBATFS.EXE 0x0040d190
// FUNCTION: COMBATFS 0x0040d190
LONG ReadJoystickCapabilities(JOYID id, JOYCAPSA* caps, char* oemName)
{
    char keyName[256];
    BYTE oemKey[256];
    char valueName[256];
    BYTE name[256];
    HKEY key;
    DWORD size;
    joyGetDevCapsA(g_joysticks[id].device - 1, &g_joysticks[id].caps, sizeof(JOYCAPSA));
    *caps = g_joysticks[id].caps;
    sprintf(keyName, "%s\\%s\\%s", REGSTR_PATH_JOYCONFIG, caps->szRegKey, REGSTR_KEY_JOYCURR);
    LONG status = RegOpenKeyExA(HKEY_LOCAL_MACHINE, keyName, 0, KEY_ALL_ACCESS, &key);
    if (status != ERROR_SUCCESS)
        return status;
    size = sizeof(oemKey);
    sprintf(valueName, "Joystick%dOEMName", g_joysticks[id].device);
    status = RegQueryValueExA(key, valueName, NULL, NULL, oemKey, &size);
    RegCloseKey(key);
    if (status != ERROR_SUCCESS) {
        *oemName = '\0';
        return -1;
    }
    sprintf(keyName, "%s\\%s", REGSTR_PATH_JOYOEM, oemKey);
    status = RegOpenKeyExA(HKEY_LOCAL_MACHINE, keyName, 0, KEY_ALL_ACCESS, &key);
    if (status != ERROR_SUCCESS)
        return status;
    size = sizeof(name);
    status = RegQueryValueExA(key, REGSTR_VAL_JOYOEMNAME, NULL, NULL, name, &size);
    RegCloseKey(key);
    CopyString(oemName, (const char*)name);
    return status;
}

// Original: COMBATFS.EXE 0x0040d320
// FUNCTION: COMBATFS 0x0040d320
ULONG GetJoystickType(JOYID id, JOYTYPE* type)
{
    char* text;
    char oemName[256];
    char label[256];
    JOYCAPSA caps;
    char rudderName[256];
    LONG status = ReadJoystickCapabilities(id, &caps, oemName);
    if (status != ERROR_SUCCESS && status != -1)
        return -1;
    CopyStringBounded(type->device_name, oemName, sizeof(type->device_name));
    sprintf(rudderName, "%s_r", oemName);
    if (caps.wCaps & JOYCAPS_HASR)
        type->rudder_active = 1;
    else
        type->rudder_active = 0;
    type->num_axes = caps.wNumAxes;
    type->max_buttons = caps.wMaxButtons;
    // String resources 0xb000..0xb0ff name the known joystick models.
    UINT stringId;
    // A registered model name skips the generic fallback. The retail
    // branches from both searches straight to the shared result store.
    if (status == ERROR_SUCCESS && (caps.wCaps & JOYCAPS_HASR)) {
        for (stringId = 0xb000; stringId < 0xb100; ++stringId) {
            LoadResourceString(stringId, label, sizeof(label));
            if (!CompareStrings(rudderName, label))
                goto found;
        }
    } else if (status == ERROR_SUCCESS) {
        for (stringId = 0xb000; stringId < 0xb100; ++stringId) {
            LoadResourceString(stringId, label, sizeof(label));
            if (!CompareStrings(oemName, label))
                goto found;
        }
    }
    // Without a registered name use the generic model; a three-axis stick
    // with a rudder counts as two axes plus the rudder.
    if (caps.wCaps & JOYCAPS_HASR) {
        if (type->num_axes == 3)
            sprintf(oemName, "Generic_%d_r", 2);
        else
            sprintf(oemName, "Generic_%d_r", type->num_axes);
    } else {
        sprintf(oemName, "Generic_%d", type->num_axes);
    }
    if (!type->device_name[0]) {
        LoadResourceStringAllocated(0x73, &text);
        sprintf(type->device_name, text, type->num_axes);
        FreeMemory((void**)&text);
    }
    for (stringId = 0xb000; stringId < 0xb100; ++stringId) {
        LoadResourceString(stringId, label, sizeof(label));
        if (!CompareStrings(oemName, label)) {
found:
            type->joystring_id = stringId;
            return 0;
        }
    }
    return -1;
}

// Original: COMBATFS.EXE 0x0040d510
// FUNCTION: COMBATFS 0x0040d510
void SenseJoystick(JOYID id, JOYSENSE sense, JOYCODE* code)
{
    JOYDATA initial;
    JOYDATA current;
    FillMemoryBlock(&initial, 0, sizeof(initial));
    initial.axis_flags = 0xffff;
    GetJoystickData(id, &initial);
    DWORD start = timeGetTime();
    *code = CODE_NULL;
    for (;;) {
        FillMemoryBlock(&current, 0, sizeof(current));
        current.axis_flags = 0xffff;
        GetJoystickData(id, &current);
        if (sense == ANY || sense == BUTTON_ONLY) {
            for (ULONG index = 0; index < 64; ++index) {
                if (initial.button[index] != current.button[index]) {
                    *code = (JOYCODE)(index + 17);
                    return;
                }
            }
        }
        if (sense == ANY || sense == AXIS_ONLY) {
            for (ULONG index = 0; index < 16; ++index) {
                LONG delta = initial.axis[index] - current.axis[index];
                if (delta < 0)
                    delta = -delta;
                if (delta > 5000) {
                    *code = (JOYCODE)(index + 1);
                    return;
                }
            }
        }
        if (timeGetTime() - start > 5000) {
            *code = CODE_NULL;
            return;
        }
    }
}

// Original: COMBATFS.EXE 0x0040d640
// FUNCTION: COMBATFS 0x0040d640
void JoystickCodeToString(JOYCODE code, char* text, ULONG capacity)
{
    // The capacity argument is not used by retail.
    if (!g_joystickLabelsLoaded) {
        g_joystickLabelsLoaded = TRUE;
        g_joystickButtonLabelLength = LoadResourceString(0x8012, g_joystickButtonLabel, 50);
        g_joystickAxisLabelLength = LoadResourceString(0x8013, g_joystickAxisLabel, 50);
    }
    *text = '\0';
    if (code >= 17 && code <= 80)
        wsprintfA(text, "%s%2.2d", g_joystickButtonLabel, code - 16);
    if (code >= 1 && code <= 16)
        wsprintfA(text, "%s%2.2d", g_joystickAxisLabel, code);
}

// Original: COMBATFS.EXE 0x0040d6e0
// FUNCTION: COMBATFS 0x0040d6e0
void JoystickStringToCode(char* input, JOYCODE* code)
{
    if (!g_joystickLabelsLoaded) {
        g_joystickLabelsLoaded = TRUE;
        g_joystickButtonLabelLength = LoadResourceString(0x8012, g_joystickButtonLabel, 50);
        g_joystickAxisLabelLength = LoadResourceString(0x8013, g_joystickAxisLabel, 50);
    }
    char* text = input;
    *code = CODE_NULL;
    if (!CompareMemoryBlocks(text, g_joystickButtonLabel, g_joystickButtonLabelLength)) {
        *code = (JOYCODE)17;
        // Retail keeps the advanced text for the axis comparison below.
        text += g_joystickButtonLabelLength;
        *code = (JOYCODE)(*code + atoi(text) - 1);
        if (*code > 80)
            *code = CODE_NULL;
    }
    if (!CompareMemoryBlocks(text, g_joystickAxisLabel, g_joystickAxisLabelLength)) {
        *code = (JOYCODE)1;
        *code = (JOYCODE)(*code + atoi(text + g_joystickAxisLabelLength) - 1);
        if (*code > 16)
            *code = CODE_NULL;
    }
}
