#ifndef ANALYSIS_DIALOG_FIELDS_H
#define ANALYSIS_DIALOG_FIELDS_H

#include "module/services.h"

// Types of the dialog services in UTIL.DLL. src/modules/MAIN/module/dialogs.h lists all codes.

// Element of the tables passed to UTIL.DLL +0x7c and +0x80, which copy between
// the controls of a dialog block and variables.
struct DialogField {
    int control; // Selects the kind of control at the offset.
    int offset; // Position of the control in the dialog block.
    int format; // Type of the variable.
    void* variable;
    int global; // 1: variable is an offset in GLOBAL. UTIL relocates it and clears this member.
};
typedef char CheckDialogField[sizeof(DialogField) == 0x14 ? 1 : -1];

// Control embedded in a dialog block. The status is zero or the error that the
// dialog module reports for the control.
typedef struct DialogValue {
    int status;
    int value;
} DialogValue;

typedef enum DialogError {
    DIALOG_ERROR_MAXIMUM = 11
} DialogError;

// DialogField::control
typedef enum DialogControl {
    DIALOG_FLAG = 0,
    DIALOG_CHOICE = 1
} DialogControl;

// DialogField::format
typedef enum DialogFormat {
    DIALOG_CALLBACK = 0x2001, // The variable is a function (control, dialog, action).
    DIALOG_CHOICE_INT = 0x2005
} DialogFormat;

// Third argument of field callbacks.
typedef enum DialogFieldAction {
    DIALOG_FIELD_SHOW = 0, // Variables to dialog.
    DIALOG_FIELD_STORE = 1, // Dialog to variables.
    DIALOG_FIELD_CHECK = 2 // Validation only.
} DialogFieldAction;

#endif
