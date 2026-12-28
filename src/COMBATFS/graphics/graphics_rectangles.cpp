#include "graphics_surfaces.h"

// Original: COMBATFS.EXE 0x00415cd0
// FUNCTION: COMBATFS 0x00415cd0
BOOL FillClippedGraphicsRectangle(IDirectDrawSurface* surface, int x, int y,
    int width, int height, DWORD color)
{
    DDSURFACEDESC description;
    description.dwSize = sizeof(description);
    surface->GetSurfaceDesc(&description);
    if (x < 0) { width += x; x = 0; }
    if (y < 0) { height += y; y = 0; }
    if (x + width > (int)description.dwWidth) width = description.dwWidth - x;
    if (y + height > (int)description.dwHeight) height = description.dwHeight - y;
    if (width <= 0 || height <= 0) return FALSE;
    RECT rectangle;
    rectangle.left = x;
    rectangle.top = y;
    rectangle.right = x + width;
    rectangle.bottom = y + height;
    return FillGraphicsSurface(surface, &rectangle, color);
}

// Copies a rectangle between DirectDraw surfaces, optionally with the source
// color key, and restores both surfaces when they were lost.
// Original: COMBATFS.EXE 0x00415d80
// FUNCTION: COMBATFS 0x00415d80
BOOL BlitGraphicsSurface(IDirectDrawSurface* destination, int x, int y, int width, int height,
    IDirectDrawSurface* source, int sourceX, int sourceY, int sourceWidth, int sourceHeight,
    BOOL colorKey)
{
    RECT sourceRectangle;
    RECT destinationRectangle;
    sourceRectangle.left = sourceX;
    sourceRectangle.top = sourceY;
    sourceRectangle.right = sourceX + sourceWidth;
    sourceRectangle.bottom = sourceY + sourceHeight;
    destinationRectangle.left = x;
    destinationRectangle.top = y;
    destinationRectangle.right = x + width;
    destinationRectangle.bottom = y + height;
    HRESULT result = destination->Blt(&destinationRectangle, source, &sourceRectangle,
        (colorKey ? DDBLT_KEYSRC : 0) | DDBLT_WAIT, NULL);
    if (result == DDERR_SURFACELOST) {
        destination->Restore();
        result = source->Restore();
    }
    return result == DD_OK;
}
