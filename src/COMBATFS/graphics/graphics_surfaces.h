#ifndef COMBATFS_GRAPHICS_SURFACES_H
#define COMBATFS_GRAPHICS_SURFACES_H

#include <windows.h>
#include <ddraw.h>
#include "images.h"

#ifdef __cplusplus
extern "C" {
#endif

void SetGraphicsPalette(PALETTEENTRY* entries);
BOOL FillGraphicsSurface(IDirectDrawSurface* surface, RECT* rectangle, DWORD color);
BOOL BlitGraphicsSurface(IDirectDrawSurface* destination, int x, int y, int width, int height,
    IDirectDrawSurface* source, int sourceX, int sourceY, int sourceWidth, int sourceHeight,
    BOOL colorKey);
BOOL FillClippedGraphicsRectangle(IDirectDrawSurface* surface, int x, int y,
    int width, int height, DWORD color);
BOOL LockGraphicsSurface(IDirectDrawSurface* surface, IMAGE* image);
BOOL UnlockGraphicsSurface(IDirectDrawSurface* surface);

#ifdef __cplusplus
}
#endif

#endif
