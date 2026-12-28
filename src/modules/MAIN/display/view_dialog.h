#ifndef MAIN_VIEW_DIALOG_H
#define MAIN_VIEW_DIALOG_H

#include "module/functions.h"
#include "module/dialogs.h"
#include "numeric/numeric_format.h"
#include <fs6/view_block.h>
#include <fs6/mouse_rectangles.h>

// Settings of one view window. The zoom fields follow VIEW_MODE.
typedef struct ViewSettings {
    int unknown00;
    VIEW_TYPE type;
    VIEW_MODE mode;
    DialogEdit zoom[5]; // +0x0c
    int unknown70;
    VIEW_DIR direction; // +0x74
    unsigned short spotHeading; // +0x78, direction from the aircraft to the spot plane.
    DialogEdit spotDistance; // +0x7c
    DialogEdit spotAltitude; // +0x90
    unsigned char spotPreference; // +0xa4
    int spotTransitionOff; // +0xa8
    unsigned short mapZoom; // +0xac, in units of 32
    AWIND* window; // +0xb0, the window the settings belong to
} ViewSettings;
typedef char CheckViewSettings[sizeof(ViewSettings) == 0xb4 ? 1 : -1];

// Messages sent to ViewDialog::updateWindows.
typedef enum ViewDialogMessage {
    VIEW_DIALOG_OPEN = 1,
    VIEW_DIALOG_CLOSE = 2,
    VIEW_DIALOG_UPDATE = 3
} ViewDialogMessage;

// Parameter block of a view settings dialog with a live preview. Nothing in the
// Combat Flight Simulator opens these dialogs. The layout is recovered from the
// callbacks only.
typedef struct ViewDialog ViewDialog;
struct ViewDialog {
    int result;
    int (*readFields)(ViewDialog* dialog);
    int (*updateWindows)(int message, ViewDialog* dialog, HWND* parents);
    int unknown0c[2];
    int selected; // Index into views, -1 for none.
    int count;
    ViewSettings* views;
};
typedef char CheckViewDialog[sizeof(ViewDialog) == 0x20 ? 1 : -1];

// Event passed to a mouse function when a key was pressed. PIXPOINT::x holds
// the virtual key code then.
enum { KEYBOARD_EVENT = 0x100000 };

#endif
