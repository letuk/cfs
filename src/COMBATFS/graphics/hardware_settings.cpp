#include "hardware_settings.h"
#include "hardware_options.h"
#include "hardware_selection.h"
#include "application/application_state.h"
#include "application/events.h"
#include <fs6/global.h>
#include "modules/modules.h"
#include "application/application_busy.h"
#include "graphics_adapters.h"
#include "resources/strings.h"
#include <stdlib.h>
#include <string.h>

// GLOBAL: COMBATFS 0x00419160
const char g_displayModeFormat[] = "%dx%dx%d";

// Reconstructed option-record name; the three-field ABI and table values
// are verified at 0x0041c658 and in its reader/writer loops.
struct HardwareOption
{
    ULONG mask;
    const char* key;
    BOOL defaultValue;
};

// GLOBAL: COMBATFS 0x0041c658
HardwareOption g_hardwareOptions[] = {
    {1, "DirectDrawDisable", FALSE},
    {4, "Direct3D", TRUE},
    {2, "DirectDraw", FALSE},
    {0x10, "Filter", TRUE},
    {0x20, "Dither", TRUE},
    {0x80, "MipMap", TRUE},
    {0x40, "PageFlip", TRUE},
    {0x1000, "Fog", TRUE},
    {0x400, "Texture8Bit", FALSE},
    {0x800, "TextureShrink", FALSE},
    {0x2000, "TripleBuffer", FALSE},
    {0x4000, "NoLOD", FALSE},
    {0, NULL, FALSE}
};

typedef char VerifyHardwareOption[sizeof(HardwareOption) == 12 ? 1 : -1];

// Original: COMBATFS.EXE 0x00417d90
// FUNCTION: COMBATFS 0x00417d90
ULONG LoadHardwareSettings(HARDWARE_SETTINGS* settings, BOOL defaultsOnly)
{
    ZeroMemory(settings, sizeof(*settings));
    if (defaultsOnly) {
        settings->Options = 0;
        for (int index = 0; g_hardwareOptions[index].mask; ++index)
            if (g_hardwareOptions[index].defaultValue)
                settings->Options |= g_hardwareOptions[index].mask;
    } else {
        GetPrivateProfileStringA(g_hardwareSection, "Device", "", settings->Device,
            sizeof(settings->Device), g_profilePath);
        GetPrivateProfileStringA(g_hardwareSection, "Mode", "", settings->Mode,
            sizeof(settings->Mode), g_profilePath);
        for (HardwareOption* option = g_hardwareOptions; option->mask; ++option)
            ReadHardwareOption(settings, option->mask, option->key, option->defaultValue);
    }
    if (!settings->Device[0] && !(settings->Options & 1))
        SelectDefaultDrawAdapter(settings);
    if (!settings->DriverID && (settings->Options & 4))
        SelectDefault3DDevice(settings);

    char* mode = settings->Mode;
    settings->ModeW = atoi(mode);
    while (*mode && *mode != 'x') ++mode;
    if (*mode) ++mode;
    settings->ModeH = atoi(mode);
    while (*mode && *mode != 'x') ++mode;
    if (*mode) ++mode;
    settings->ModeC = atoi(mode);
    while (*mode && *mode != 'x') ++mode;
    if (*mode) ++mode;
    settings->ModeZ = atoi(mode);
    if (!settings->ModeC)
        settings->ModeC = 16;
    if (!settings->ModeW || !settings->ModeH) {
        // Import ID 2 points to the shared GLOBAL C ABI. ModuleImport uses
        // its common FS6LINK prefix; this cast recovers the actual interface.
        GLOBAL* globals = (GLOBAL*)g_builtinImports[0].linkage;
        // Retail tests performance modes 3 and 5 separately even though they
        // select the same default resolution.
        if (globals) {
            switch (globals->perf_mode) {
            case 1:
                settings->ModeW = 320;
                settings->ModeH = 200;
                break;
            case 3:
                settings->ModeW = 640;
                settings->ModeH = 480;
                break;
            case 5:
                settings->ModeW = 640;
                settings->ModeH = 480;
                break;
            default:
                settings->ModeW = 640;
                settings->ModeH = 480;
                break;
            }
        } else {
            settings->ModeW = 640;
            settings->ModeH = 480;
        }
        wsprintfA(settings->Mode, g_displayModeFormat, settings->ModeW, settings->ModeH, settings->ModeC);
    }
    return 0;
}

// Original: COMBATFS.EXE 0x00417fa0
// FUNCTION: COMBATFS 0x00417fa0
ULONG SaveHardwareSettings(HARDWARE_SETTINGS* settings, BOOL defaultsOnly)
{
    if (defaultsOnly) {
        WritePrivateProfileStringA(g_hardwareSection, NULL, NULL, g_profilePath);
    } else {
        WritePrivateProfileStringA(g_hardwareSection, "Device", settings->Device, g_profilePath);
        WritePrivateProfileStringA(g_hardwareSection, "Mode", settings->Mode, g_profilePath);
        for (HardwareOption* option = g_hardwareOptions; option->mask; ++option)
            WriteHardwareOption(settings, option->mask, option->key, option->defaultValue);
    }
    PostMessageA(g_mainWindow, 0x46f, 0, 0);
    return 0;
}

// DirectDraw enumeration callback that appends the display name of every
// usable adapter at the List cursor.
// Original: COMBATFS.EXE 0x00418040
// FUNCTION: COMBATFS 0x00418040
BOOL CALLBACK AddDisplayDeviceName(GUID* guid, LPSTR description, LPSTR name, void* context)
{
    IDirectDraw* draw = NULL;
    char deviceName[128];

    if (DirectDrawCreate(guid, &draw, NULL) == DD_OK) {
        HARDWARE_SETTINGS* settings = (HARDWARE_SETTINGS*)context;
        ComposeDrawAdapterName(deviceName, description, name);
        if (IsNativeDrawAdapter(guid, description, name) || (settings->Options & 4)) {
            *settings->List = DuplicateString(deviceName);
            ++settings->List;
        }
        draw->Release();
    }
    return DDENUMRET_OK;
}

// Fills the caller's List array with display device names and a NULL end.
// Original: COMBATFS.EXE 0x004180e0
// FUNCTION: COMBATFS 0x004180e0
ULONG EnumerateDisplayDevices(HARDWARE_SETTINGS* settings)
{
    SetApplicationBusy(TRUE);
    if (!(settings->Options & 1)) {
        EnumerateDrawAdapters(AddDisplayDeviceName, settings);
        *settings->List = NULL;
        SetApplicationBusy(FALSE);
        return 0;
    }
    settings->List[0] = DuplicateString("display");
    settings->List[1] = NULL;
    SetApplicationBusy(FALSE);
    return 0;
}

// DirectDraw mode callback. Without a 3D device only 16-bit modes are
// offered; with one, the mode depth must be a supported render depth and,
// above 640 pixels wide, two frame buffers plus 1 MB must fit in memory.
// Original: COMBATFS.EXE 0x00418150
// FUNCTION: COMBATFS 0x00418150
HRESULT CALLBACK AddDisplayModeName(DDSURFACEDESC* mode, void* context)
{
    int bits = mode->ddpfPixelFormat.dwRGBBitCount;
    int width = mode->dwWidth;
    int height = mode->dwHeight;
    HARDWARE_SETTINGS* settings = (HARDWARE_SETTINGS*)context;
    char text[40];

    if (!settings->DriverID) {
        if (bits != 16) return DDENUMRET_OK;
    } else {
        if (bits != 32 && bits != 24 && bits != 16) return DDENUMRET_OK;
        if (bits == 16 && !(g_hardware3DDescription.dwDeviceRenderBitDepth & DDBD_16))
            return DDENUMRET_OK;
        if (bits == 24 && !(g_hardware3DDescription.dwDeviceRenderBitDepth & DDBD_24))
            return DDENUMRET_OK;
        if (bits == 32 && !(g_hardware3DDescription.dwDeviceRenderBitDepth & DDBD_32))
            return DDENUMRET_OK;
        if (settings->Memory && width != 640 &&
            settings->Memory < (ULONG)(bits / 8 * height * width * 2 + 0x100000))
            return DDENUMRET_OK;
    }
    wsprintfA(text, g_displayModeFormat, width, height, bits);
    *settings->List = DuplicateString(text);
    ++settings->List;
    return DDENUMRET_OK;
}

// Returns the local video memory reported by DirectDraw 4 plus the memory of
// the current primary surface, or 0 when it cannot be queried.
// Original: COMBATFS.EXE 0x00418240
// FUNCTION: COMBATFS 0x00418240
DWORD GetDisplayMemory(IDirectDraw* draw)
{
    IDirectDraw4* draw4;
    DWORD total;
    DWORD available;
    DDSCAPS2 caps = {DDSCAPS_LOCALVIDMEM};
    DDSURFACEDESC mode;

    memset(&mode, 0, sizeof(mode));
    total = 0;
    available = 0;
    mode.dwSize = sizeof(mode);
    draw->GetDisplayMode(&mode);
    if (draw->QueryInterface(IID_IDirectDraw4, (void**)&draw4) == DD_OK) {
        draw4->GetAvailableVidMem(&caps, &total, &available);
        draw4->Release();
    }
    if (total)
        total += (mode.ddpfPixelFormat.dwRGBBitCount >> 3) * mode.dwWidth * mode.dwHeight;
    return total;
}

// Fills the caller's List array with "WxHxC" mode names and a NULL end.
// Original: COMBATFS.EXE 0x004182f0
// FUNCTION: COMBATFS 0x004182f0
ULONG EnumerateDisplayModes(HARDWARE_SETTINGS* settings)
{
    char text[40];

    SetApplicationBusy(TRUE);
    settings->Options &= ~0x10000000;
    settings->DriverID = NULL;
    if (!(settings->Options & 1)) {
        IDirectDraw* draw;
        if (CreateSelectedDrawAdapter(settings->Device, &draw)) {
            if (settings->Options & 4) SelectDefault3DDevice(settings);
            settings->Memory = GetDisplayMemory(draw);
            draw->EnumDisplayModes(0, NULL, settings, AddDisplayModeName);
            draw->Release();
        }
        *settings->List = NULL;
        SetApplicationBusy(FALSE);
        return 0;
    }
    wsprintfA(text, g_displayModeFormat, 640, 480, 16);
    settings->List[0] = DuplicateString(text);
    settings->List[1] = NULL;
    SetApplicationBusy(FALSE);
    return 0;
}
