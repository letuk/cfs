#ifndef COMBATFS_GRAPHICS_RELEASE_H
#define COMBATFS_GRAPHICS_RELEASE_H

#include "graphics_clipping.h"
#include "cursor_bitmap.h"
#include "direct3d_compat.h"

#ifdef __cplusplus
extern "C" {
#endif

// IID and enumeration calls identify the queried interface as IDirect3D3.
extern IDirect3D3* g_direct3D;
extern IDirectDrawSurface* g_backSurface;
extern IDirectDrawSurface* g_primarySurface;
extern IDirectDrawPalette* g_surfacePalette;
// App window clipper currently attached to the primary surface.
extern IDirectDrawClipper* g_attachedClipper;
void ReturnToDesktopDisplay(BOOL restoreDesktop);
extern HRGN g_overlayDirtyRegion;
extern HRGN g_overlayPreviousRegion;
extern HRGN g_overlayWorkRegion;
extern CursorBitmap* g_cursorBitmap;
extern HICON g_arrowCursorCopy;
extern HICON g_waitCursorCopy;
extern HICON g_verticalCursorCopy;
extern HICON g_horizontalCursorCopy;
extern HICON g_diagonalCursorCopy;
extern HICON g_otherDiagonalCursorCopy;

void ReleaseFullscreenGraphicsUI();
void ReleaseGraphicsSurfaces();
void ReleaseGraphicsInterfaces();

#ifdef __cplusplus
}
#endif

#endif
