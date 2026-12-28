#ifndef COMBATFS_GRAPHICS_OVERLAY_H
#define COMBATFS_GRAPHICS_OVERLAY_H
#include <windows.h>
#include <fs6/app_window.h>

#ifdef __cplusplus
extern "C" {
#endif

extern RECT g_overlayFrameRect;
void CompositeCursorOnSurface(HRGN region);
void DrawOverlayFrame(HRGN region);
void CompositeAppWindowImage(AWIND* window, IMAGE* destination, const POINT* position,
    IMAGE* source, const RECT* sourceRectangle);
void TransferWindowOverlays(HRGN region);
extern unsigned g_windowOverlayGeneration;
extern unsigned g_lastWindowOverlayGeneration;
void PrepareGraphicsFrame();
void PresentGraphicsFrame();

#ifdef __cplusplus
}
#endif

#endif
