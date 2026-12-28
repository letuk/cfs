#include "graphics_initialization.h"
#include "graphics_capabilities.h"
#include "graphics_adapters.h"
#include "graphics_surfaces.h"
#include "palette_state.h"
#include "hardware_selection.h"
#include "ui/window_notifications.h"
#include "application/events.h"

// Original: COMBATFS.EXE 0x004151f0
// FUNCTION: COMBATFS 0x004151f0
BOOL InitializeGraphics()
{
    if (g_graphicsInitializationDepth)
        return TRUE;
    GetDisplayMonitorCount();
    if (g_directDraw && g_primarySurface) {
        if (!g_graphicsWindowState)
            return FALSE;
        if (g_primarySurface->IsLost() == DD_OK &&
            (!g_backSurface || g_backSurface->IsLost() == DD_OK))
            return TRUE;
        // Retail branches from a successful restore straight to the shared
        // palette refresh below, skipping the whole reinitialization.
        if (g_primarySurface->Restore() == DD_OK &&
            (!g_backSurface || g_backSurface->Restore() == DD_OK))
            goto refreshPalette;
    }
    {
        LoadHardwareSettings(&g_hardwareSettings, FALSE);
        if (g_hardwareSettings.Options & 1) {
            ReleaseGraphicsInterfaces();
            return FALSE;
        }
        int width = g_displayWidth = g_hardwareSettings.ModeW;
        int height = g_displayHeight = g_hardwareSettings.ModeH;
        int bits = g_displayBits = g_hardwareSettings.ModeC;
        if (g_fullscreenMode == 2) {
            width = 640;
            height = 480;
            bits = 16;
        }
        if (!g_directDraw) {
            if (g_fullscreenMode) {
                g_displayCapabilities = CreateSelectedDrawAdapter(g_hardwareSettings.Device, &g_directDraw);
                if ((g_displayCapabilities & 4) && !(g_hardwareSettings.Options & 4)) {
                    if (g_directDraw) {
                        g_directDraw->Release();
                        g_directDraw = NULL;
                    }
                }
                if (g_directDraw && (g_displayCapabilities & 4))
                    g_hardwareSettings.Options |= 0x40;
            }
            if (!g_directDraw) {
                g_displayCapabilities = CreateSelectedDrawAdapter(NULL, &g_directDraw);
                if (!g_directDraw)
                    return FALSE;
            }
            ++g_graphicsInitializationDepth;
            HRESULT status;
            if (g_fullscreenMode)
                status = g_directDraw->SetCooperativeLevel(g_mainWindow, DDSCL_FULLSCREEN | DDSCL_EXCLUSIVE);
            else
                status = g_directDraw->SetCooperativeLevel(g_mainWindow, DDSCL_NORMAL);
            --g_graphicsInitializationDepth;
            if (status != DD_OK) {
                ReleaseGraphicsInterfaces();
                return FALSE;
            }
            if (!(g_hardwareSettings.Options & 0x40) || !g_fullscreenMode) {
                UINT previous = SetErrorMode(0);
                SetErrorMode(previous & ~SEM_NOGPFAULTERRORBOX);
            }
            g_directDraw->QueryInterface(IID_IDirect3D3, (void**)&g_direct3D);
            if (g_direct3D) {
                if (g_fullscreenMode && g_directDraw->SetDisplayMode(width, height, bits) != DD_OK &&
                    g_directDraw->SetDisplayMode(640, 480, 16) != DD_OK) {
                    ReleaseGraphicsInterfaces();
                    return FALSE;
                }
                if (!SupportsSelectedTextureFiltering() && g_direct3D) {
                    g_direct3D->Release();
                    g_direct3D = NULL;
                }
            } else {
                if (g_directDraw) {
                    g_directDraw->Release();
                    g_directDraw = NULL;
                }
                return FALSE;
            }
        }
        g_hardware3DUnavailable = !g_direct3D || g_hardwareSettings.DriverID != &IID_IDirect3DHALDevice;
        ReleaseGraphicsSurfaces();
        DDSURFACEDESC description;
        ZeroMemory(&description, sizeof(description));
        description.dwSize = sizeof(description);
        description.dwFlags = DDSD_CAPS;
        description.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
        if (g_fullscreenMode && (g_hardwareSettings.Options & 0x40) && !g_hardware3DUnavailable) {
            description.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
            description.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP |
                DDSCAPS_COMPLEX | DDSCAPS_3DDEVICE | DDSCAPS_VIDEOMEMORY;
            description.dwBackBufferCount = (g_hardwareSettings.Options & 0x2000) ? 2 : 1;
            g_flipChainActive = TRUE;
        } else {
            g_flipChainActive = FALSE;
        }
        HRESULT result = g_directDraw->CreateSurface(&description, &g_primarySurface, NULL);
        if (result != DD_OK) {
            // Without a flip chain there is no simpler surface to fall back to.
            if (g_flipChainActive) {
                g_flipChainActive = FALSE;
                description.dwFlags = DDSD_CAPS;
                description.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
                result = g_directDraw->CreateSurface(&description, &g_primarySurface, NULL);
                if (result != DD_OK) {
                    ReleaseGraphicsInterfaces();
                    return FALSE;
                }
            } else {
                ReleaseGraphicsInterfaces();
                return FALSE;
            }
        }
        if (g_fullscreenMode && g_flipChainActive) {
            FillGraphicsSurface(g_primarySurface, NULL, 0);
            g_directDraw->FlipToGDISurface();
        }
    }
refreshPalette:
    SetGraphicsPalette(g_graphicsPalette.colors);
    VisitApplicationWindows(g_mainWindow, NotifyGraphicsWindow, 0x46c);
    return TRUE;
}
