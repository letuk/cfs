#ifndef COMBATFS_GRAPHICS_WINDOW_SURFACE_H
#define COMBATFS_GRAPHICS_WINDOW_SURFACE_H

#include <windows.h>
#include <ddraw.h>

#ifdef __cplusplus
extern "C" {
#endif

DWORD GetRenderDepthFlag(int bits);
IDirectDrawSurface* CreateAppWindowSurface(int width, int height);

#ifdef __cplusplus
}
#endif

#endif
