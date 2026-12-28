#ifndef MAIN_PREFERENCES_DIALOG_H
#define MAIN_PREFERENCES_DIALOG_H

#include "display/hardware_dialog.h"
#include "display/performance_modes.h"

// Parameter block of the general preferences (dialog 0x1409 of OPTIONS.DLL).
// Only restoreDefaults is an original name, it appears in the string "Bad
// m_pliveInfo->reset_defaults" of OPTIONS.DLL. The block is not used by the
// Combat Flight Simulator, which shows AI_PLAYR.DLL's settings instead.
#pragma pack(push, 4)
typedef struct PreferencesDialog PreferencesDialog;
struct PreferencesDialog {
    int unknown00;
    int (*validate)(PreferencesDialog* dialog);
    int page; // +0x08, visible page
    int (*restoreDefaults)(PreferencesDialog* dialog);
    int unknown10;
    int (*selectDemo)(PreferencesDialog* dialog);
    int (*selectSituation)(PreferencesDialog* dialog);
    DialogValue demo; // +0x1c
    DialogValue systemClock; // +0x24
    DialogValue sound; // +0x2c
    DialogValue weather; // +0x34
    DialogValue logbook; // +0x3c
    DialogValue noSplashScreen; // +0x44
    DialogValue noQuickTips; // +0x4c
    DialogValue askOnExit; // +0x54
    DialogValue pauseOnLostFocus; // +0x5c
    DialogValue advancedWeather; // +0x64
    int unknown6c;
    DialogValue indicatedAirspeed; // +0x70
    DialogValue radios25Khz; // +0x78
    DialogValue adf500Hz; // +0x80
    DialogValue noPanelStretching; // +0x88
    DialogValue noPanelMasking; // +0x90
    int unknown98;
    DialogValue units; // +0x9c
    DialogValue northSouthHemisphere; // +0xa4
    DialogValue eastWestHemisphere; // +0xac
    int unknownb4;
    DialogValue foreignTranslator; // +0xb8
    int unknownc0;
    int (*showDisplayDialog)(PreferencesDialog* dialog); // +0xc4
    PerformanceMode* performanceModes; // +0xc8
    int performanceModeCount;
    int performanceMode; // +0xd0
    int (*applyPerformanceMode)(PreferencesDialog* dialog);
    DialogValue imageQuality; // +0xd8
    int unknowne0[4];
    DialogValue lowResolution; // +0xf0
    int unknownf8;
    double unknownfc[5]; // 0.8 each
    int unknown124;
    DialogValue loadAircraft; // +0x128, parts of a situation file to load
    DialogValue loadDynamicScenery; // +0x130
    DialogValue loadWeather; // +0x138
    DialogValue loadWindowPositions; // +0x140
};
#pragma pack(pop)
typedef char CheckPreferencesDialog[sizeof(PreferencesDialog) == 0x148 ? 1 : -1];

#endif
