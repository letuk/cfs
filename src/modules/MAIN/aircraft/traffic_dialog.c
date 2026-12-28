#include "module/dialogs.h"
#include "module/functions.h"

static int ValidateTrafficDialog(void* dialog);

// Dynamic scenery options.
typedef struct TrafficDialog {
    int result;
    int (*validate)(void* dialog);
    DialogValue airTraffic;
    DialogValue groundTraffic;
    DialogValue serviceTraffic;
    DialogValue otherTraffic;
    DialogValue sceneryDensity;
} TrafficDialog;
typedef char CheckTrafficDialog[sizeof(TrafficDialog) == 0x30 ? 1 : -1];

// No code or data of MAIN refers to this block.
// GLOBAL: MAIN 0x2094b7e0
TrafficDialog g_trafficDialog = { 0, ValidateTrafficDialog };

// GLOBAL: MAIN 0x2094b810
DialogField g_trafficFields[] = {
    { DIALOG_FLAG, offsetof(TrafficDialog, airTraffic), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, dyn_air_traffic), 1 },
    { DIALOG_FLAG, offsetof(TrafficDialog, groundTraffic), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, dyn_ground_traffic), 1 },
    { DIALOG_FLAG, offsetof(TrafficDialog, serviceTraffic), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, dyn_service_traffic), 1 },
    { DIALOG_FLAG, offsetof(TrafficDialog, otherTraffic), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, dyn_other_traffic), 1 },
    { DIALOG_CHOICE, offsetof(TrafficDialog, sceneryDensity), DIALOG_CHOICE_INT, (void*)offsetof(GLOBAL, dyn_scenery_density), 1 }
};

// Original: MAIN.DLL 0x20934290
// FUNCTION: MAIN 0x20934290
static int ValidateTrafficDialog(void* dialog)
{
    return ImportTable.utilities.link->readDialogFields(g_trafficFields, 5, dialog, 1);
}
