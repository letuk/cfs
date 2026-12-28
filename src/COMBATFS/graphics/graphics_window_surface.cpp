#include "graphics_window_surface.h"
#include "graphics_capabilities.h"
#include "graphics_initialization.h"
#include "graphics_surfaces.h"
#include <string.h>

// Original: COMBATFS.EXE 0x00415900
// FUNCTION: COMBATFS 0x00415900
DWORD GetRenderDepthFlag(int bits)
{
    switch (bits) {
    case 15: return DDBD_16;
    case 16: return DDBD_16;
    case 24: return DDBD_24;
    case 32: return DDBD_32;
    default: return 0;
    }
}

// Original: COMBATFS.EXE 0x00415970
// FUNCTION: COMBATFS 0x00415970
IDirectDrawSurface* CreateAppWindowSurface(int width, int height)
{
    IDirectDrawSurface* surface = NULL;
    if (!g_directDraw || !g_primarySurface)
        return NULL;
    int displayWidth, displayHeight, bits;
    GetGraphicsDisplayMode(&displayWidth, &displayHeight, &bits);
    if ((bits == 8 && !(g_hardwareSettings.Options & 2)) || !g_direct3D)
        return NULL;
    D3DDEVICEDESC device;
    Get3DDeviceDescription(g_direct3D, g_hardwareSettings.DriverID, &device);
    device.dwDeviceRenderBitDepth &= DDBD_16 | DDBD_32;
    if (!(device.dwDeviceRenderBitDepth & GetRenderDepthFlag(bits)) || !CanUseHardwareBlit())
        return NULL;
    if (g_fullscreenMode && g_flipChainActive) {
        DDSCAPS caps;
        caps.dwCaps = DDSCAPS_BACKBUFFER;
        g_primarySurface->GetAttachedSurface(&caps, &surface);
    } else {
        DDSURFACEDESC description;
        memset(&description, 0, sizeof(description));
        description.dwSize = sizeof(description);
        description.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
        description.ddsCaps.dwCaps = g_hardware3DUnavailable ?
            DDSCAPS_OFFSCREENPLAIN | DDSCAPS_SYSTEMMEMORY :
            DDSCAPS_OFFSCREENPLAIN | DDSCAPS_VIDEOMEMORY;
        if (g_direct3D)
            description.ddsCaps.dwCaps |= DDSCAPS_3DDEVICE;
        description.dwWidth = width;
        description.dwHeight = height;
        if (g_directDraw->CreateSurface(&description, &surface, NULL) == DD_OK && g_direct3D) {
            if (!HasEnoughTextureMemory()) {
                surface->Release();
                surface = NULL;
            }
        }
    }
    if (surface)
        FillClippedGraphicsRectangle(surface, 0, 0, width, height, 0);
    return surface;
}
