#ifndef MAIN_DIALOGS_H
#define MAIN_DIALOGS_H

#include "module/services.h"

#ifdef __cplusplus
extern "C" {
#endif

// Common head of the parameter blocks passed to FS6API::dialog_show. The API
// forwards the address unchanged to the dialog module, which stores the result
// in the first word and calls back through the function pointers.
typedef struct DialogCallbacks {
    int result;
    int (*initialize)(void* dialog);
    int (*apply)(void* dialog);
    int (*cancel)(void* dialog);
} DialogCallbacks;

int AcceptDialog(void* dialog); // 0x209346e0
int InitializeAircraftDialog(void* dialog); // folded into AcceptDialog
int CancelAircraftDialog(void* dialog); // folded into AcceptDialog
int InitializeDemoDialog(void* dialog); // folded into AcceptDialog
int ApplyDemoDialog(void* dialog); // folded into AcceptDialog
int CancelDemoDialog(void* dialog); // folded into AcceptDialog

// Element of the tables passed to UTIL.DLL +0x7c and +0x80, which copy between
// the controls of a dialog block and variables. Every control in the block
// starts with a status word that receives the error of its field.
struct DialogField {
    int control; // Selects the kind of control at the offset.
    int offset; // Position of the control in the dialog block.
    int format; // Type of the variable, 0x10xx for formatted text.
    void* variable;
    int global; // 1: variable is an offset in GLOBAL. UTIL relocates it and clears this member.
};
typedef char CheckDialogField[sizeof(DialogField) == 0x14 ? 1 : -1];

// Controls embedded in dialog blocks. The status word is zero or the error that
// the dialog module reports for the control.
typedef struct DialogValue {
    int status;
    int value;
} DialogValue;

typedef struct DialogEdit {
    int status;
    char* text;
    int size;
    char* minimum;
    char* maximum;
} DialogEdit;

// Errors of edit controls. The dialog module shows the limit of the control.
typedef enum DialogError {
    DIALOG_ERROR_INVALID = 1,
    DIALOG_ERROR_CHARACTER = 4,
    DIALOG_ERROR_ABOVE_RANGE = 6, // Result of NUMERIC.DLL +0x24.
    DIALOG_ERROR_NOT_A_NUMBER = 9,
    DIALOG_ERROR_MAXIMUM = 11,
    DIALOG_ERROR_MINIMUM = 12,
    DIALOG_ERROR_EMPTY = 0x1003,
    DIALOG_ERROR_FILE_EXISTS = 0x1004,
    DIALOG_ERROR_PATH = 0x1007,
    DIALOG_ERROR_FILENAME = 0x100d,
    DIALOG_ERROR_LOGBOOK_DATE = 0x100f,
    DIALOG_ERROR_INSTRUMENT_TIME = 0x1013
} DialogError;

// DialogField::control, from the dispatch tables of UTIL.DLL. Only the control
// layout differs: values keep an int, edits and texts a character buffer.
typedef enum DialogControl {
    DIALOG_FLAG = 0,
    DIALOG_CHOICE = 1,
    DIALOG_VALUE = 2,
    DIALOG_EDIT = 4,
    DIALOG_INT = 7, // Written only. The control is a bare int.
    DIALOG_TEXT = 8 // Written only. The control is a bare buffer pointer.
} DialogControl;

// DialogField::format. The conversions of one size are identical, UTIL.DLL only
// keeps separate codes for the control kinds.
typedef enum DialogFormat {
    DIALOG_NUMBER = 0x1000, // Plus the format number of NUMERIC.DLL.
    DIALOG_TRIMMED_NUMBER = 0x11000, // The same without leading zeros.
    DIALOG_COPY_TEXT = 0x2000,
    DIALOG_CALLBACK = 0x2001, // The variable is a function (control, dialog, action).
    DIALOG_FLAG_INT = 0x2002,
    DIALOG_FLAG_SHORT = 0x2003,
    DIALOG_FLAG_CHAR = 0x2004,
    DIALOG_CHOICE_INT = 0x2005,
    DIALOG_CHOICE_SHORT = 0x2006,
    DIALOG_CHOICE_CHAR = 0x2007,
    DIALOG_VALUE_INT = 0x2008,
    DIALOG_VALUE_SHORT = 0x2009,
    DIALOG_VALUE_CHAR = 0x200a,
    DIALOG_EDIT_TEXT = 0x200e,
    DIALOG_SHORT_BITS = 0x42200000, // Plus the mask of the flag.
    DIALOG_INT_BITS = 0x44400000
} DialogFormat;

// Third argument of field callbacks.
typedef enum DialogFieldAction {
    DIALOG_FIELD_SHOW = 0, // Variables to dialog.
    DIALOG_FIELD_STORE = 1, // Dialog to variables.
    DIALOG_FIELD_CHECK = 2 // Validation only.
} DialogFieldAction;

#ifdef __cplusplus
}
#endif

#endif
