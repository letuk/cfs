#include "module/dialogs.h"
#include "module/functions.h"

typedef struct AboutDialog {
    int result;
    int (*initialize)(void*);
    void* unused[2];
    int (*showDetails)(void*);
} AboutDialog;

// Record of the list allocated by ACONTAIN. Only the leading title is used here.
typedef struct AircraftTitle {
    char title[0xa2c];
} AircraftTitle;

typedef struct AircraftDialog AircraftDialog;
struct AircraftDialog {
    DialogCallbacks callbacks;
    int (*getDescription)(char* text, AircraftDialog* dialog, int size);
    unsigned selection;
    unsigned count;
    AircraftTitle* titles;
};
typedef char CheckAircraftDialog[sizeof(AircraftDialog) == 0x20 ? 1 : -1];

// GLOBAL: MAIN 0x20998a40
AircraftDialog g_aircraftDialog;

// Original: MAIN.DLL 0x20931130
// FUNCTION: MAIN 0x20931130
static int InitializeAboutDialog(void* dialog)
{
    return 0;
}

// Original: MAIN.DLL 0x20931140
// FUNCTION: MAIN 0x20931140
static int ShowAboutDetails(void* dialog)
{
    ImportTable.api.link->dialog_show(0x16070001, dialog);
    return 0;
}

// Original: MAIN.DLL 0x209310f0
// FUNCTION: MAIN 0x209310f0
void ShowAboutDialog(void)
{
    AboutDialog dialog;
    dialog.result = 0;
    dialog.initialize = InitializeAboutDialog;
    dialog.showDetails = ShowAboutDetails;
    ImportTable.api.link->dialog_show(0x1607, &dialog);
}

// Original: MAIN.DLL 0x20931300
// FUNCTION: MAIN 0x20931300
static int ApplyAircraftDialog(void* dialog)
{
    return -1;
}

// SelectAircraft is only exported. The menu opens the aircraft dialog of
// AI_PLAYR.DLL instead, and the function behind this slot in the ACONTAIN.DLL of
// the release takes other arguments and returns 0 for this call.
// Original: MAIN.DLL 0x209312b0
// FUNCTION: MAIN 0x209312b0
static int GetAircraftDescription(char* text, AircraftDialog* dialog, int size)
{
    if (dialog->selection > dialog->count)
        dialog->selection = 0;
    return ImportTable.aircraft.link->getDescription(text, &dialog->titles[dialog->selection], size);
}

// Original: MAIN.DLL 0x20931160
// FUNCTION: MAIN 0x20931160
int SelectAircraft(void)
{
    char title[260];

    g_aircraftDialog.callbacks.result = 0;
    g_aircraftDialog.callbacks.initialize = InitializeAircraftDialog;
    g_aircraftDialog.callbacks.apply = ApplyAircraftDialog;
    g_aircraftDialog.callbacks.cancel = CancelAircraftDialog;
    g_aircraftDialog.getDescription = GetAircraftDescription;
    ImportTable.aircraft.link->listAircraft(&g_aircraftDialog.count, &g_aircraftDialog.titles, 0, 1);
    ImportTable.aircraft.link->getName(&ImportTable.global.state->acc_plane0, 1, title, sizeof(title));
    if (!title[0]) {
        g_aircraftDialog.selection = 0;
    } else {
        int i;

        for (i = 0; i < (int)g_aircraftDialog.count; ++i) {
            if (ImportTable.api.link->string_compare_ignore_case(title, g_aircraftDialog.titles[i].title) == 0) {
                g_aircraftDialog.selection = i;
                break;
            }
        }
    }
    ImportTable.api.link->dialog_show(0x1201, &g_aircraftDialog);
    if (g_aircraftDialog.callbacks.result) {
        ImportTable.global.state->sim_airframe_type = (unsigned char)g_aircraftDialog.selection;
        ImportTable.aircraft.link->loadAircraft(&g_aircraftDialog.titles[g_aircraftDialog.selection]);
        ImportTable.flight.link->saveTemporaryFlight();
    }
    ImportTable.api.link->memory_free((void**)&g_aircraftDialog.titles);
    return g_aircraftDialog.callbacks.result;
}
