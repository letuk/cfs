#include "graphics_release.h"
#include "display.h"
#include "graphics_clipping.h"
#include "graphics_initialization.h"
#include "ui/window_mode.h"
#include "ui/window_notifications.h"
#include "application/events.h"

// Reconstructed state names; addresses and native/COM ownership are verified
// by corresponding creation, use, and release sites in the retail executable.
// GLOBAL: COMBATFS 0x0041e620
IDirect3D3* g_direct3D = NULL;
// GLOBAL: COMBATFS 0x0041e624
IDirectDrawSurface* g_backSurface = NULL;
// GLOBAL: COMBATFS 0x0041e628
IDirectDraw* g_directDraw = NULL;
// GLOBAL: COMBATFS 0x0041e62c
IDirectDrawPalette* g_surfacePalette = NULL;
// GLOBAL: COMBATFS 0x0041e630
DWORD g_displayCapabilities = 0;
// GLOBAL: COMBATFS 0x0041e634
IDirectDrawClipper* g_attachedClipper = NULL;
// GLOBAL: COMBATFS 0x0041e638
BOOL g_flipChainActive = FALSE;
// GLOBAL: COMBATFS 0x0041e63c
IDirectDrawSurface* g_primarySurface = NULL;
// GLOBAL: COMBATFS 0x0041e640
BOOL g_hardware3DUnavailable = FALSE;
// GLOBAL: COMBATFS 0x0041e644
int g_graphicsInitializationDepth = 0;

// Original: COMBATFS.EXE 0x00417420
// FUNCTION: COMBATFS 0x00417420
void ReleaseFullscreenGraphicsUI()
{
    g_directDraw->FlipToGDISurface();
    DetachGraphicsClipper();
    if (g_overlayDirtyRegion) {
        DeleteObject(g_overlayDirtyRegion);
        g_overlayDirtyRegion = NULL;
        DeleteObject(g_overlayPreviousRegion);
        g_overlayPreviousRegion = NULL;
        DeleteObject(g_overlayWorkRegion);
        g_overlayWorkRegion = NULL;
    }
    if (g_arrowCursorCopy) {
        DestroyIcon(g_arrowCursorCopy);
        g_arrowCursorCopy = NULL;
    }
    if (g_waitCursorCopy) {
        DestroyIcon(g_waitCursorCopy);
        g_waitCursorCopy = NULL;
    }
    if (g_verticalCursorCopy) {
        DestroyIcon(g_verticalCursorCopy);
        g_verticalCursorCopy = NULL;
    }
    if (g_horizontalCursorCopy) {
        DestroyIcon(g_horizontalCursorCopy);
        g_horizontalCursorCopy = NULL;
    }
    if (g_diagonalCursorCopy) {
        DestroyIcon(g_diagonalCursorCopy);
        g_diagonalCursorCopy = NULL;
    }
    if (g_otherDiagonalCursorCopy) {
        DestroyIcon(g_otherDiagonalCursorCopy);
        g_otherDiagonalCursorCopy = NULL;
    }
    if (g_cursorBitmap)
        ReleaseCursorBitmap(&g_cursorBitmap);
}

// Original: COMBATFS.EXE 0x00415650
// FUNCTION: COMBATFS 0x00415650
void ReleaseGraphicsSurfaces()
{
    if (g_primarySurface) {
        VisitApplicationWindows(g_mainWindow, NotifyGraphicsWindow, 0x46d);
        if (g_flipChainActive) {
            ReleaseFullscreenGraphicsUI();
            g_flipChainActive = FALSE;
        }
        g_attachedClipper = NULL;
        if (g_backSurface) {
            g_backSurface->Release();
            g_backSurface = NULL;
        }
        if (g_primarySurface) {
            g_primarySurface->Release();
            g_primarySurface = NULL;
        }
        if (g_surfacePalette) {
            g_surfacePalette->Release();
            g_surfacePalette = NULL;
        }
    }
}

// Original: COMBATFS.EXE 0x004156d0
// FUNCTION: COMBATFS 0x004156d0
void ReleaseGraphicsInterfaces()
{
    if (g_directDraw)
        g_directDraw->FlipToGDISurface();
    ReleaseGraphicsSurfaces();
    if (g_direct3D) {
        g_direct3D->Release();
        g_direct3D = NULL;
    }
    if (g_directDraw) {
        g_directDraw->Release();
        g_directDraw = NULL;
    }
}

// Shows the GDI surface of the full screen flip chain and, when requested,
// restores the desktop mode that was changed through the display settings.
// Original: COMBATFS.EXE 0x00415720
// FUNCTION: COMBATFS 0x00415720
void ReturnToDesktopDisplay(BOOL restoreDesktop)
{
    if (g_flipChainActive && g_directDraw) {
        g_directDraw->FlipToGDISurface();
        if (restoreDesktop && (g_displayCapabilities & 4) && !g_forceCompatibilityDisplay &&
            g_graphicsWindowState == 1)
            ChangeDisplaySettingsA(NULL, CDS_FULLSCREEN);
    }
}
