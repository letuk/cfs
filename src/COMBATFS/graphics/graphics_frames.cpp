#include "graphics_overlay.h"
#include "graphics_release.h"
#include "graphics_surfaces.h"
#include "graphics_initialization.h"
#include "input/mouse_yoke.h"

// Original: COMBATFS.EXE 0x00417060
// FUNCTION: COMBATFS 0x00417060
void PrepareGraphicsFrame()
{
    if (!g_flipChainActive || g_graphicsWindowState != 1 || !g_backSurface) return;
    if (!g_arrowCursorCopy) {
        g_arrowCursorCopy = (HICON)CopyImage(LoadCursorA(NULL, IDC_ARROW), IMAGE_CURSOR, 0, 0, LR_MONOCHROME);
        g_waitCursorCopy = (HICON)CopyImage(LoadCursorA(NULL, IDC_WAIT), IMAGE_CURSOR, 0, 0, LR_MONOCHROME);
        g_verticalCursorCopy = (HICON)CopyImage(LoadCursorA(NULL, IDC_SIZENS), IMAGE_CURSOR, 0, 0, LR_MONOCHROME);
        g_horizontalCursorCopy = (HICON)CopyImage(LoadCursorA(NULL, IDC_SIZEWE), IMAGE_CURSOR, 0, 0, LR_MONOCHROME);
        g_diagonalCursorCopy = (HICON)CopyImage(LoadCursorA(NULL, IDC_SIZENWSE), IMAGE_CURSOR, 0, 0, LR_MONOCHROME);
        g_otherDiagonalCursorCopy = (HICON)CopyImage(LoadCursorA(NULL, IDC_SIZENESW), IMAGE_CURSOR, 0, 0, LR_MONOCHROME);
    }
    if (!g_cursorBitmap) CreateCursorBitmap(&g_cursorBitmap);
    if (!g_overlayDirtyRegion) {
        g_overlayDirtyRegion = CreateRectRgn(0,0,0,0);
        g_overlayPreviousRegion = CreateRectRgn(0,0,0,0);
        g_overlayWorkRegion = CreateRectRgn(0,0,0,0);
    }
    if (g_lastWindowOverlayGeneration != g_windowOverlayGeneration) {
        g_lastWindowOverlayGeneration = g_windowOverlayGeneration;
        g_overlayRedrawCount = 3;
    }
    if (g_overlayRedrawCount) {
        --g_overlayRedrawCount;
        SetRectRgn(g_overlayDirtyRegion, 0, 0, g_displayWidth, g_displayHeight);
        FillClippedGraphicsRectangle(g_backSurface, 0, 0, g_displayWidth, g_displayHeight, 0);
    }
    if ((g_displayCapabilities & 4) && !g_mouseYokeActive && g_cursorBitmap)
        UpdateCursorBitmapPosition(g_cursorBitmap);
}

// Original: COMBATFS.EXE 0x00417220
// FUNCTION: COMBATFS 0x00417220
void PresentGraphicsFrame()
{
    if (!g_flipChainActive || g_graphicsWindowState != 1 || !g_backSurface) return;
    CombineRgn(g_overlayWorkRegion, g_overlayDirtyRegion, g_overlayPreviousRegion, RGN_OR);
    TransferWindowOverlays(g_overlayWorkRegion);
    DrawOverlayFrame(g_overlayWorkRegion);
    CompositeCursorOnSurface(g_overlayWorkRegion);
    HRGN previous = g_overlayPreviousRegion;
    g_overlayPreviousRegion = g_overlayDirtyRegion;
    g_overlayDirtyRegion = previous;
    SetRectRgn(previous, 0, 0, 0, 0);
    HRESULT result;
    if (!(g_displayCapabilities & 4) && g_activeGraphicsWindow) {
        RECT rectangle = {0, 0, g_displayWidth, g_displayHeight};
        g_primarySurface->SetClipper(g_graphicsClipper);
        g_primarySurface->Blt(&rectangle, g_backSurface, NULL, DDBLT_WAIT, NULL);
        result = g_primarySurface->SetClipper(NULL);
        g_attachedClipper = NULL;
    } else result = g_primarySurface->Flip(NULL, DDFLIP_WAIT);
    if (result == DDERR_SURFACELOST) g_primarySurface->Restore();
}
