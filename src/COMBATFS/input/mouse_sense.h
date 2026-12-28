#ifndef COMBATFS_MOUSE_SENSE_H
#define COMBATFS_MOUSE_SENSE_H
#include <fs6/mouse_rectangles.h>

#ifdef __cplusplus
extern "C" {
#endif

extern BOOL g_mouseSenseHelpEnabled;

ULONG RegisterMouseSense(AWIND* window, MOUSERECT* rectangles, LONG x, LONG y);
ULONG UpdateMouseSense(AWIND* window, MOUSERECT* rectangles);
ULONG UnregisterMouseSense(AWIND* window, MOUSERECT* rectangles);
ULONG SetMouseSenseHelp(int enabled);

#ifdef __cplusplus
}
#endif

#endif
