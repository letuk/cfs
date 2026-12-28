#include "display/preferences_dialog.h"

// Startup demo as listed by DEMO.DLL.
typedef struct DemoRecord {
    unsigned char unknown000[0x900];
    char filename[0x12c]; // +0x900
} DemoRecord;
typedef char CheckDemoRecord[sizeof(DemoRecord) == 0xa2c ? 1 : -1];

// Parameter block of the demo selection (dialog 0x14090002 of OPTIONS.DLL).
typedef struct DemoDialog {
    DialogCallbacks callbacks;
    int selection;
    int count;
    DemoRecord* demos;
} DemoDialog;

static int ValidatePreferencesDialog(PreferencesDialog* dialog);
static int RestorePreferenceDefaults(PreferencesDialog* dialog);
static int SelectStartupDemo(PreferencesDialog* dialog);
static int SelectStartupSituation(PreferencesDialog* dialog);
static int ApplyDialogPerformanceMode(PreferencesDialog* dialog);
static int ShowDisplayDialog(PreferencesDialog* dialog);

enum { preferenceFieldCount = 25 };

// Block with the default settings. RestorePreferenceDefaults copies it.
// GLOBAL: MAIN 0x2094fbe0
PreferencesDialog g_preferencesDialog = {
    0,
    ValidatePreferencesDialog,
    0,
    RestorePreferenceDefaults,
    0,
    SelectStartupDemo,
    SelectStartupSituation,
    { 0, 0 }, // demo
    { 0, 1 }, // systemClock
    { 0, 1 }, // sound
    { 0, 0 }, // weather
    { 0, 0 }, // logbook
    { 0, 0 }, // noSplashScreen
    { 0, 0 }, // noQuickTips
    { 0, 1 }, // askOnExit
    { 0, 1 }, // pauseOnLostFocus
    { 0, 0 }, // advancedWeather
    0,
    { 0, 0 }, // indicatedAirspeed
    { 0, 0 }, // radios25Khz
    { 0, 0 }, // adf500Hz
    { 0, 0 }, // noPanelStretching
    { 0, 0 }, // noPanelMasking
    0,
    { 0, 0 }, // units
    { 0, 2 }, // northSouthHemisphere
    { 0, 1 }, // eastWestHemisphere
    0,
    { 0, 0 }, // foreignTranslator
    0,
    ShowDisplayDialog,
    0,
    0,
    0,
    ApplyDialogPerformanceMode,
    { 0, 0 }, // imageQuality
    { 0 },
    { 0, 0 }, // lowResolution
    0,
    { 0.8, 0.8, 0.8, 0.8, 0.8 },
    0,
    { 0, 1 }, // loadAircraft
    { 0, 1 }, // loadDynamicScenery
    { 0, 1 }, // loadWeather
    { 0, 1 } // loadWindowPositions
};

// GLOBAL: MAIN 0x2094fe08
DialogField g_preferenceFields[preferenceFieldCount] = {
    { DIALOG_CHOICE, offsetof(PreferencesDialog, demo), DIALOG_CHOICE_INT, (void*)offsetof(GLOBAL, demo_check), 1 },
    { DIALOG_CHOICE, offsetof(PreferencesDialog, systemClock), DIALOG_FLAG_SHORT, (void*)offsetof(GLOBAL, sysclock_check), 1 },
    { DIALOG_CHOICE, offsetof(PreferencesDialog, sound), DIALOG_CHOICE_INT, (void*)offsetof(GLOBAL, sound_check), 1 },
    { DIALOG_FLAG, offsetof(PreferencesDialog, weather), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, weather_check), 1 },
    { DIALOG_FLAG, offsetof(PreferencesDialog, logbook), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, logflag), 1 },
    { DIALOG_FLAG, offsetof(PreferencesDialog, noSplashScreen), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, no_splash_screen), 1 },
    { DIALOG_FLAG, offsetof(PreferencesDialog, noQuickTips), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, no_quicktips), 1 },
    { DIALOG_FLAG, offsetof(PreferencesDialog, askOnExit), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, ask_on_exit), 1 },
    { DIALOG_FLAG, offsetof(PreferencesDialog, pauseOnLostFocus), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, pause_on_lost_focus), 1 },
    { DIALOG_FLAG, offsetof(PreferencesDialog, advancedWeather), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, advanced_weather_flag), 1 },
    { DIALOG_FLAG, offsetof(PreferencesDialog, indicatedAirspeed), DIALOG_CHOICE_SHORT, (void*)offsetof(GLOBAL, indicated_aspd), 1 },
    { DIALOG_FLAG, offsetof(PreferencesDialog, radios25Khz), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, radios_25_khz), 1 },
    { DIALOG_FLAG, offsetof(PreferencesDialog, adf500Hz), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, adf_500_hz), 1 },
    { DIALOG_FLAG, offsetof(PreferencesDialog, noPanelStretching), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, no_panel_stretching), 1 },
    { DIALOG_FLAG, offsetof(PreferencesDialog, noPanelMasking), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, no_panel_masking), 1 },
    { DIALOG_CHOICE, offsetof(PreferencesDialog, units), DIALOG_VALUE_SHORT, (void*)offsetof(GLOBAL, units_of_measure), 1 },
    { DIALOG_CHOICE, offsetof(PreferencesDialog, northSouthHemisphere), DIALOG_CHOICE_INT, (void*)offsetof(GLOBAL, hemisphere_NS), 1 },
    { DIALOG_CHOICE, offsetof(PreferencesDialog, eastWestHemisphere), DIALOG_CHOICE_INT, (void*)offsetof(GLOBAL, hemisphere_EW), 1 },
    { DIALOG_FLAG, offsetof(PreferencesDialog, foreignTranslator), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, foreign_translator), 1 },
    { DIALOG_CHOICE, offsetof(PreferencesDialog, imageQuality), DIALOG_CHOICE_SHORT, (void*)offsetof(GLOBAL, image_quality), 1 },
    { DIALOG_FLAG, offsetof(PreferencesDialog, lowResolution), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, lo_res_render), 1 },
    { DIALOG_FLAG, offsetof(PreferencesDialog, loadAircraft), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, stn_load_aircraft_flag), 1 },
    { DIALOG_FLAG, offsetof(PreferencesDialog, loadDynamicScenery), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, stn_load_dynamic_scenery_flag), 1 },
    { DIALOG_FLAG, offsetof(PreferencesDialog, loadWeather), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, stn_load_weather_flag), 1 },
    { DIALOG_FLAG, offsetof(PreferencesDialog, loadWindowPositions), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, stn_load_window_positions_flag), 1 }
};

// Original: MAIN.DLL 0x20941a80
// FUNCTION: MAIN 0x20941a80
static int ValidatePreferencesDialog(PreferencesDialog* dialog)
{
    return ImportTable.utilities.link->readDialogFields(g_preferenceFields, preferenceFieldCount, dialog, 1);
}

// Original: MAIN.DLL 0x20941aa0
// FUNCTION: MAIN 0x20941aa0
static int RestorePreferenceDefaults(PreferencesDialog* dialog)
{
    ImportTable.api.link->memory_copy(dialog, &g_preferencesDialog, sizeof(PreferencesDialog));
    dialog->performanceModes = g_performanceModes;
    dialog->performanceModeCount = performanceModeCount;
    ImportTable.api.link->configuration_int_get("PREFS", "DEF_PERF_MODE", (unsigned long*)&dialog->performanceMode);
    ApplyDialogPerformanceMode(dialog);
    return 0;
}

// Original: MAIN.DLL 0x20941b00
// FUNCTION: MAIN 0x20941b00
static int SelectStartupDemo(PreferencesDialog* dialog)
{
    DemoDialog demoDialog;

    ImportTable.demo.link->listDemos(&demoDialog.count, (void**)&demoDialog.demos);
    if (ImportTable.global.state->startup_demo[0]) {
        int i;

        // The position of the current demo is not passed on. The dialog always
        // starts with the first one.
        for (i = 0; i < demoDialog.count; ++i) {
            if (ImportTable.api.link->string_compare(ImportTable.global.state->startup_demo, demoDialog.demos[i].filename) == 0)
                break;
        }
    }
    demoDialog.callbacks.result = 0;
    demoDialog.callbacks.initialize = InitializeDemoDialog;
    demoDialog.callbacks.apply = ApplyDemoDialog;
    demoDialog.callbacks.cancel = CancelDemoDialog;
    demoDialog.selection = 0;
    ImportTable.api.link->dialog_show(0x14090002, &demoDialog);
    if (demoDialog.callbacks.result) {
        if (ImportTable.api.link->file_exist(demoDialog.demos[demoDialog.selection].filename, TYPE_VIDEO))
            ImportTable.utilities.link->message(1, 1, (const char*)0xf419, 0, 0, 0, 0, 0);
        else
            ImportTable.api.link->string_copy(ImportTable.global.state->startup_demo,
                demoDialog.demos[demoDialog.selection].filename);
    }
    ImportTable.api.link->memory_free((void**)&demoDialog.demos);
    return 0;
}

// Original: MAIN.DLL 0x20941c50
// FUNCTION: MAIN 0x20941c50
static int SelectStartupSituation(PreferencesDialog* dialog)
{
    char path[260];

    if (ImportTable.flight.link->selectFlight(path, ImportTable.global.state->startup_mode)) {
        if (ImportTable.api.link->file_exist(path, TYPE_FLIGHT)) {
            ImportTable.utilities.link->message(1, 1, (const char*)0xf460, 0, 0, 0, 0, 0);
            return 0;
        }
        ImportTable.api.link->string_copy(ImportTable.global.state->startup_mode, path);
    }
    return 0;
}

// Shows the settings of the selected performance mode that belong to this
// dialog. The display settings dialog handles the others.
// Original: MAIN.DLL 0x20941ce0
// FUNCTION: MAIN 0x20941ce0
static int ApplyDialogPerformanceMode(PreferencesDialog* dialog)
{
    if (dialog->performanceMode) {
        dialog->imageQuality.value = g_performanceModes[dialog->performanceMode].imageQuality;
        dialog->lowResolution.value = g_performanceModes[dialog->performanceMode].lowResolution;
    }
    return 0;
}

// Original: MAIN.DLL 0x20941d20
// FUNCTION: MAIN 0x20941d20
static int ShowDisplayDialog(PreferencesDialog* dialog)
{
    int result = LoadDisplayDialog();
    LoadHardwarePage(&g_displayDialog.hardware);
    if (result == 0
        && (result = ImportTable.api.link->dialog_show(0x14090001, &g_displayDialog)) == 0
        && g_displayDialog.unknown00 == 1) {
        StoreDisplayDialog();
        CloseHardwarePage(&g_displayDialog.hardware, 1);
    } else {
        CloseHardwarePage(&g_displayDialog.hardware, 0);
    }
    return result;
}
