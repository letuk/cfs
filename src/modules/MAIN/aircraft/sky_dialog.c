#include "module/dialogs.h"
#include "module/functions.h"

static int ValidateSkyDialog(void* dialog);

typedef struct SkyDialog {
    int result;
    int (*validate)(void* dialog);
    DialogValue moonlight;
    DialogValue stars;
    DialogValue approachLights;
    DialogValue imageComplexity;
} SkyDialog;
typedef char CheckSkyDialog[sizeof(SkyDialog) == 0x28 ? 1 : -1];

// No code or data of MAIN refers to this block.
// GLOBAL: MAIN 0x2094c390
SkyDialog g_skyDialog = { 0, ValidateSkyDialog };

// GLOBAL: MAIN 0x2094c3b8
DialogField g_skyFields[] = {
    { DIALOG_FLAG, offsetof(SkyDialog, moonlight), DIALOG_FLAG_SHORT, (void*)offsetof(GLOBAL, moonlight_sky), 1 },
    { DIALOG_FLAG, offsetof(SkyDialog, stars), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, show_stars), 1 },
    { DIALOG_FLAG, offsetof(SkyDialog, approachLights), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, approach_lights), 1 },
    { DIALOG_CHOICE, offsetof(SkyDialog, imageComplexity), DIALOG_CHOICE_INT, (void*)offsetof(GLOBAL, image_complexity), 1 }
};

// Original: MAIN.DLL 0x20935a20
// FUNCTION: MAIN 0x20935a20
static int ValidateSkyDialog(void* dialog)
{
    return ImportTable.utilities.link->readDialogFields(g_skyFields, 4, dialog, 1);
}
