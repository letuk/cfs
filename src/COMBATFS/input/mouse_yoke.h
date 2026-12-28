#ifndef COMBATFS_MOUSE_YOKE_H
#define COMBATFS_MOUSE_YOKE_H
#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

// Original shared callback signature: FrontUI.pdb types 0x149e..0x14a0.
typedef void (*MouseYokeHandler)(LONG x, LONG y, ULONG buttons);
extern BOOL g_mouseYokeActive;
extern MouseYokeHandler g_mouseYokeHandler;
extern POINT g_mouseYokeSavedPosition;
extern POINT g_mouseYokeCenter;
ULONG StartMouseYoke(MouseYokeHandler handler);
ULONG StopMouseYoke();

#ifdef __cplusplus
}
#endif

#endif
