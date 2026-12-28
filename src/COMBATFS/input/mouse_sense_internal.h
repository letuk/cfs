#ifndef COMBATFS_MOUSE_SENSE_INTERNAL_H
#define COMBATFS_MOUSE_SENSE_INTERNAL_H
#include "mouse_sense.h"

#ifdef __cplusplus
extern "C" {
#endif

// Reconstructed private C ABI allocated as 28 bytes at 0x0040f730.
typedef struct MouseRectangleState MouseRectangleState;
struct MouseRectangleState
{
    RECT rectangle;
    int depth;
    LONG originX;
    LONG originY;
};
typedef struct MouseSenseRecord MouseSenseRecord;
struct MouseSenseRecord
{
    RECT rectangle;
    MOUSERECT* mouse;
};
typedef char VerifyMouseRectangleState[sizeof(MouseRectangleState) == 28 &&
    offsetof(MouseRectangleState, depth) == 16 && offsetof(MouseRectangleState, originX) == 20 &&
    offsetof(MouseRectangleState, originY) == 24 ? 1 : -1];
typedef char VerifyMouseSenseRecord[sizeof(MouseSenseRecord) == 20 &&
    offsetof(MouseSenseRecord, mouse) == 16 ? 1 : -1];

int CreateMouseRectangleStates(AWIND* window, MOUSERECT* rectangles, LONG x, LONG y, int depth,
                               RECT* bounds);
int ReleaseMouseRectangleStates(AWIND* window, MOUSERECT* rectangles);
int LayoutMouseRectangles(AWIND* window, MOUSERECT* rectangles, LONG x, LONG y, int depth);
ULONG ValidateMouseRectangles(MOUSERECT* rectangles);
int ValidateMouseRectangleChildren(MOUSERECT* parent);

#ifdef __cplusplus
}
#endif

#endif
