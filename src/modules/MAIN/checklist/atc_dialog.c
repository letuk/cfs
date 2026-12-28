#include "module/dialogs.h"
#include "module/functions.h"

// Controls of the dialog block. UTIL.DLL stores a field error in the status.
typedef struct EditControl {
    int status;
    char* text;
    int size;
    char* minimum;
    char* maximum;
} EditControl;

typedef struct ValueControl {
    int status;
    int value;
} ValueControl;

typedef struct AtcDialog AtcDialog;
struct AtcDialog {
    int result;
    int (*apply)(AtcDialog* dialog);
    int (*cancel)(AtcDialog* dialog);
    EditControl frequency;
    ValueControl enabled;
    ValueControl tuneCom;
    ValueControl unknown30;
    ValueControl textRate;
};
typedef char CheckAtcDialog[sizeof(AtcDialog) == 0x40 ? 1 : -1];

// GLOBAL: MAIN 0x20951bf0
char g_atcFrequencyText[8];

// GLOBAL: MAIN 0x20951bfc
int g_unknown20951bfc;

// GLOBAL: MAIN 0x20951c00
unsigned short g_atcFrequency;

static int ApplyAtcDialog(AtcDialog* dialog);

// The retail image contains no reference to this dialog block.
// GLOBAL: MAIN 0x2094b1c0
AtcDialog g_atcDialog = {
    0, ApplyAtcDialog, 0,
    { 0, g_atcFrequencyText, sizeof(g_atcFrequencyText), "118.000", "136.975" }
};

// GLOBAL: MAIN 0x2094b200
DialogField g_atcFrequencyField[] = {
    { 4, offsetof(AtcDialog, frequency), 0x1012, &g_atcFrequency, 0 }
};

// GLOBAL: MAIN 0x2094b218
DialogField g_atcFields[] = {
    { 4, offsetof(AtcDialog, frequency), 0x1012, (void*)offsetof(GLOBAL, com_freq), 1 },
    { 0, offsetof(AtcDialog, enabled), 0x2002, (void*)offsetof(GLOBAL, atc_enabled), 1 },
    { 0, offsetof(AtcDialog, tuneCom), 0x2002, (void*)offsetof(GLOBAL, get_com), 1 },
    { 1, offsetof(AtcDialog, unknown30), 0x2005, &g_unknown20951bfc, 0 },
    { 2, offsetof(AtcDialog, textRate), 0x2009, (void*)offsetof(GLOBAL, com_text_rate), 1 }
};

// Original: MAIN.DLL 0x20931540
// FUNCTION: MAIN 0x20931540
static int ApplyAtcDialog(AtcDialog* dialog)
{
    if (ImportTable.utilities.link->readDialogFields(g_atcFields, 5, dialog, 1))
        return -1;
    if (dialog->result == 1 && dialog->tuneCom.value == 1 && dialog->enabled.value == 1
        && dialog->unknown30.value) {
        dialog->unknown30.status = 1;
        dialog->enabled.status = 1;
    }
    ImportTable.utilities.link->readDialogFields(g_atcFrequencyField, 1, dialog, 0);
    // The frequency is packed decimal without its leading 1.
    if (g_atcFrequency < 0x1800) {
        dialog->frequency.status = DIALOG_ERROR_MINIMUM;
        return -1;
    }
    return 0;
}
