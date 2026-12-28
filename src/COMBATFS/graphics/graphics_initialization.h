#ifndef COMBATFS_GRAPHICS_INITIALIZATION_H
#define COMBATFS_GRAPHICS_INITIALIZATION_H

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

// Inferred names. Window state also takes value 2 in overlay suspension code.
extern int g_graphicsWindowState;
extern int g_graphicsInitializationDepth;
extern BOOL g_hardware3DUnavailable;

BOOL InitializeGraphics();

#ifdef __cplusplus
}
#endif

#endif
