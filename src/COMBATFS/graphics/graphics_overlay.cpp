#include "graphics_overlay.h"
#include "graphics_clipping.h"
#include "graphics_release.h"
#include "graphics_surfaces.h"
#include "input/mouse_yoke.h"

// GLOBAL: COMBATFS 0x0041e670
unsigned g_overlayRedrawCount = 0;
// GLOBAL: COMBATFS 0x0041e674
HRGN g_overlayDirtyRegion = NULL;
// GLOBAL: COMBATFS 0x0041e678
unsigned g_lastWindowOverlayGeneration = 0;
// GLOBAL: COMBATFS 0x0041e680
RECT g_overlayFrameRect = {0};
// GLOBAL: COMBATFS 0x0041e690
HWND g_requestedGraphicsWindow = NULL;
// GLOBAL: COMBATFS 0x0041e694
HWND g_activeGraphicsWindow = NULL;
// GLOBAL: COMBATFS 0x0041e698
IDirectDrawClipper* g_graphicsClipper = NULL;
// GLOBAL: COMBATFS 0x0041e69c
HRGN g_overlayWorkRegion = NULL;
// GLOBAL: COMBATFS 0x0041e6a0
HRGN g_overlayPreviousRegion = NULL;

// Original: COMBATFS.EXE 0x004167b0
// FUNCTION: COMBATFS 0x004167b0
void CompositeCursorOnSurface(HRGN region)
{
    if ((g_displayCapabilities & 4) && !g_mouseYokeActive && g_cursorBitmap &&
        RectInRegion(region, &g_cursorBitmap->currentRect)) {
        IMAGE image;
        if (LockGraphicsSurface(g_backSurface, &image)) {
            CompositeCursorBitmap(g_cursorBitmap, &image);
            UnlockGraphicsSurface(g_backSurface);
        }
    }
}

// Original: COMBATFS.EXE 0x00416820
// FUNCTION: COMBATFS 0x00416820
void DrawOverlayFrame(HRGN)
{
    if (g_overlayFrameRect.right > g_overlayFrameRect.left) {
        HDC dc;
        g_backSurface->GetDC(&dc);
        FrameRect(dc, &g_overlayFrameRect, (HBRUSH)GetStockObject(WHITE_BRUSH));
        g_backSurface->ReleaseDC(dc);
    }
}
