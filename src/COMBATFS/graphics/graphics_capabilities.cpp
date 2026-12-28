#include "graphics_capabilities.h"
#include "graphics_adapters.h"
#include <stddef.h>
#include <string.h>

// GLOBAL: COMBATFS 0x004194c0
extern "C" const IID IID_IDirect3D3;

typedef char VerifyDeviceDescription[
    sizeof(D3DDEVICEDESC) == 252 && offsetof(D3DDEVICEDESC, dwFlags) == 4 &&
    offsetof(D3DDEVICEDESC, dpcTriCaps) + offsetof(D3DPRIMCAPS, dwTextureCaps) == 0x84 &&
    offsetof(D3DDEVICEDESC, dpcTriCaps) + offsetof(D3DPRIMCAPS, dwTextureFilterCaps) == 0x88 ? 1 : -1];
typedef char VerifyNativeDrawCaps[sizeof(DDCAPS_DX6) == 0x17c ? 1 : -1];

// Original: COMBATFS.EXE 0x00415080
// FUNCTION: COMBATFS 0x00415080
HRESULT CALLBACK Find3DDeviceDescription(GUID* guid, LPSTR description, LPSTR name,
    D3DDEVICEDESC* hardware, D3DDEVICEDESC* software, void* context)
{
    DeviceDescriptionRequest* request = (DeviceDescriptionRequest*)context;
    if (memcmp(guid, request->guid, sizeof(GUID)) != 0)
        return D3DENUMRET_OK;
    if (hardware && hardware->dwFlags)
        *request->description = *hardware;
    else if (software && software->dwFlags)
        *request->description = *software;
    return D3DENUMRET_CANCEL;
}

// Original: COMBATFS.EXE 0x004150d0
// FUNCTION: COMBATFS 0x004150d0
void Get3DDeviceDescription(IDirect3D3* direct3D, const GUID* guid, D3DDEVICEDESC* description)
{
    DeviceDescriptionRequest request = {guid, description};
    description->dwFlags = 0;
    direct3D->EnumDevices(Find3DDeviceDescription, &request);
}

// Original: COMBATFS.EXE 0x00415110
// FUNCTION: COMBATFS 0x00415110
BOOL SupportsSelectedTextureFiltering()
{
    D3DDEVICEDESC description;
    if ((g_hardwareSettings.Options & 4) && g_hardwareSettings.DriverID) {
        Get3DDeviceDescription(g_direct3D, g_hardwareSettings.DriverID, &description);
        if (description.dwFlags &&
            (description.dpcTriCaps.dwTextureCaps & D3DPTEXTURECAPS_PERSPECTIVE) &&
            (description.dpcTriCaps.dwTextureFilterCaps & D3DPTFILTERCAPS_LINEAR))
            return TRUE;
    }
    return FALSE;
}

// Original: COMBATFS.EXE 0x00415170
// FUNCTION: COMBATFS 0x00415170
BOOL HasEnoughTextureMemory()
{
    IDirectDraw4* draw4;
    DWORD free = 0;
    DWORD total = 0;
    DDSCAPS2 caps = {DDSCAPS_TEXTURE};
    g_directDraw->QueryInterface(IID_IDirectDraw4, (void**)&draw4);
    draw4->GetAvailableVidMem(&caps, &total, &free);
    draw4->Release();
    if (free && free < 0xc0000)
        return FALSE;
    return TRUE;
}

// Original: COMBATFS.EXE 0x00415810
// FUNCTION: COMBATFS 0x00415810
void GetGraphicsDisplayMode(int* width, int* height, int* bits)
{
    if (!g_directDraw || !g_primarySurface) {
        HDC screen = GetDC(NULL);
        *width = GetDeviceCaps(screen, HORZRES);
        *height = GetDeviceCaps(screen, VERTRES);
        *bits = GetDeviceCaps(screen, BITSPIXEL) * GetDeviceCaps(screen, PLANES);
        ReleaseDC(NULL, screen);
    } else {
        DDSURFACEDESC description;
        ZeroMemory(&description, sizeof(description));
        description.dwSize = sizeof(description);
        g_primarySurface->GetSurfaceDesc(&description);
        *width = description.dwWidth;
        *height = description.dwHeight;
        *bits = description.ddpfPixelFormat.dwRGBBitCount;
        if (*bits == 16 && description.ddpfPixelFormat.dwRBitMask == 0x7c00 &&
            description.ddpfPixelFormat.dwGBitMask == 0x3e0 &&
            description.ddpfPixelFormat.dwBBitMask == 0x1f)
            *bits = 15;
    }
}

// Original: COMBATFS.EXE 0x00414fc0
// FUNCTION: COMBATFS 0x00414fc0
BOOL CanUseHardwareBlit()
{
    DDCAPS_DX6 caps;
    ZeroMemory(&caps, sizeof(caps));
    caps.dwSize = sizeof(caps);
    // The API accepts versioned capability records through their common prefix.
    g_directDraw->GetCaps((LPDDCAPS)&caps, NULL);
    if ((caps.dwCaps & DDCAPS_3D) && (caps.dwCaps & DDCAPS_BANKSWITCHED)) {
        int width, height, bits;
        GetGraphicsDisplayMode(&width, &height, &bits);
        if (g_direct3D && bits > 8)
            caps.dwCaps &= ~DDCAPS_BANKSWITCHED;
    }
    if (caps.dwCaps & DDCAPS_BANKSWITCHED)
        return FALSE;
    if (caps.dwCaps & DDCAPS_NOHARDWARE)
        return FALSE;
    if (caps.dwVidMemFree > 0 && caps.dwVidMemFree < 0x25800)
        return FALSE;
    if (caps.dwCaps & DDCAPS_BLT)
        return TRUE;
    return FALSE;
}
