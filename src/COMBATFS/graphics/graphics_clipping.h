#ifndef COMBATFS_GRAPHICS_CLIPPING_H
#define COMBATFS_GRAPHICS_CLIPPING_H

#include "display.h"
#include <ddraw.h>

#ifdef __cplusplus
extern "C" {
#endif

// Reconstructed names for state shared by clipping and surface management.
extern BOOL g_flipChainActive;
extern HWND g_requestedGraphicsWindow;
extern HWND g_activeGraphicsWindow;
extern IDirectDrawClipper* g_graphicsClipper;
extern unsigned g_overlayRedrawCount;

void AttachGraphicsClipper(HWND window);
void DetachGraphicsClipper();
void SetRequestedGraphicsWindow(HWND window);
void InvalidateAppWindowOverlay(HWND child, BOOL partial);
void* AddDirtyRectangleToOverlay(void* record, void* context);
void PresentAppWindowTracking(HWND child, RECT* rectangle);

#ifdef __cplusplus
}
#endif

#endif
