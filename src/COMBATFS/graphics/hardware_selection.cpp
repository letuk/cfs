#include "hardware_selection.h"
#include "graphics_adapters.h"
#include <string.h>

// GLOBAL: COMBATFS 0x004194f0
extern "C" const IID IID_IDirect3DHALDevice;

// GLOBAL: COMBATFS 0x0041eed0
D3DDEVICEDESC g_hardware3DDescription;

// Original: COMBATFS.EXE 0x00417a30
// FUNCTION: COMBATFS 0x00417a30
ULONG ProcessHardwareSettings(ULONG command, HARDWARE_SETTINGS* settings, ULONG reserved)
{
    switch (command) {
    case HARDWARE_SETTINGS_LOAD:
    case HARDWARE_SETTINGS_LOAD_DEFAULTS:
        return LoadHardwareSettings(settings, command == HARDWARE_SETTINGS_LOAD_DEFAULTS);
    case HARDWARE_SETTINGS_SAVE:
    case HARDWARE_SETTINGS_SAVE_DEFAULTS:
        return SaveHardwareSettings(settings, command == HARDWARE_SETTINGS_SAVE_DEFAULTS);
    case HARDWARE_SETTINGS_ENUMERATE_DEVICES:
        return EnumerateDisplayDevices(settings);
    case HARDWARE_SETTINGS_ENUMERATE_MODES:
        return EnumerateDisplayModes(settings);
    default:
        return (ULONG)-1;
    }
}

// Original: COMBATFS.EXE 0x00417ab0
// FUNCTION: COMBATFS 0x00417ab0
HRESULT CALLBACK SelectHardware3DDevice(GUID* guid, LPSTR description, LPSTR name,
    D3DDEVICEDESC* hardware, D3DDEVICEDESC* software, void* context)
{
    if (guid && memcmp(guid, &IID_IDirect3DHALDevice, sizeof(GUID)) == 0 &&
        hardware && hardware->dwFlags &&
        (hardware->dpcTriCaps.dwTextureCaps & D3DPTEXTURECAPS_PERSPECTIVE) &&
        (hardware->dpcTriCaps.dwTextureFilterCaps & D3DPTFILTERCAPS_LINEAR)) {
        HARDWARE_SETTINGS* settings = (HARDWARE_SETTINGS*)context;
        settings->DriverID = &IID_IDirect3DHALDevice;
        settings->Options |= 0x10000000;
        g_hardware3DDescription = *hardware;
        g_hardware3DDescription.dwDeviceRenderBitDepth &= 0x500;
    }
    return D3DENUMRET_OK;
}

// Original: COMBATFS.EXE 0x00417b30
// FUNCTION: COMBATFS 0x00417b30
BOOL CALLBACK SelectHardwareDrawAdapter(GUID* guid, LPSTR description, LPSTR name, void* context)
{
    IDirectDraw* draw = NULL;
    IDirect3D3* direct3D = NULL;
    HARDWARE_SETTINGS* settings = (HARDWARE_SETTINGS*)context;
    if (DirectDrawCreate(guid, &draw, NULL) == DD_OK) {
        if (settings->Options & 4) {
            settings->DriverID = NULL;
            draw->QueryInterface(IID_IDirect3D3, (void**)&direct3D);
            if (direct3D) {
                direct3D->EnumDevices(SelectHardware3DDevice, settings);
                direct3D->Release();
            }
        }
        draw->Release();
        if (!settings->Device[0] || settings->DriverID)
            ComposeDrawAdapterName(settings->Device, description, name);
    }
    if ((settings->Options & 4) && !settings->DriverID)
        return DDENUMRET_OK;
    return DDENUMRET_CANCEL;
}

// Original: COMBATFS.EXE 0x00417c00
// FUNCTION: COMBATFS 0x00417c00
void SelectDefaultDrawAdapter(HARDWARE_SETTINGS* settings)
{
    EnumerateDrawAdapters(SelectHardwareDrawAdapter, settings);
}

// Original: COMBATFS.EXE 0x00417c20
// FUNCTION: COMBATFS 0x00417c20
void SelectDefault3DDevice(HARDWARE_SETTINGS* settings)
{
    IDirectDraw* draw = NULL;
    IDirect3D3* direct3D = NULL;
    settings->Options &= ~0x10000000;
    settings->DriverID = NULL;
    CreateSelectedDrawAdapter(settings->Device, &draw);
    if (!draw) {
        settings->Device[0] = '\0';
        CreateSelectedDrawAdapter(settings->Device, &draw);
    }
    if (draw) {
        draw->QueryInterface(IID_IDirect3D3, (void**)&direct3D);
        if (direct3D) {
            direct3D->EnumDevices(SelectHardware3DDevice, settings);
            direct3D->Release();
        }
        draw->Release();
    }
}
