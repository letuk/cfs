#ifndef MAIN_RADIO_DIALOG_H
#define MAIN_RADIO_DIALOG_H

#include "module/dialogs.h"
#include "navigation/navigation.h"
#include "numeric/numeric_format.h"

// Parameter block of a navigation radio and EFIS dialog. Nothing in the Combat
// Flight Simulator opens it. The member names follow the GLOBAL members and the
// station data the controls are bound to.
typedef struct RadioDialog RadioDialog;
struct RadioDialog {
    int unknown00;
    int (*validate)(RadioDialog* dialog);
    int unknown08;
    int hideSecondGauge; // +0x0c, 1: hide VOR 2 or ADF when both are on, 0: report an error
    int unknown10[6];
    DialogEdit nav1Frequency; // +0x28
    unsigned short nav1Signal; // +0x3c
    DialogEdit nav1Course; // +0x40
    char nav1Ident[6]; // +0x54
    char nav1Name[30];
    DialogEdit nav1Latitude; // +0x78
    DialogEdit nav1Longitude; // +0x8c
    int nav1Localizer; // +0xa0, VOR_LOCALIZER bit of the NAV 1 station
    unsigned short localizerConflict; // +0xa4
    DialogValue localizer; // +0xa8, GLOBAL.loc_select
    DialogEdit nav2Frequency; // +0xb0
    unsigned short nav2Signal; // +0xc4
    DialogEdit nav2Course; // +0xc8
    char nav2Ident[6]; // +0xdc
    char nav2Name[30];
    DialogEdit nav2Latitude; // +0x100
    DialogEdit nav2Longitude; // +0x114
    DialogValue vor2Visible; // +0x128
    int unknown130[3];
    char adfIdent[6]; // +0x13c
    char adfName[30];
    DialogEdit transponder; // +0x160
    DialogEdit adfFrequency; // +0x174
    unsigned short unknown188;
    unsigned short adfSignal; // +0x18a
    DialogEdit adfLatitude; // +0x18c
    DialogEdit adfLongitude; // +0x1a0
    DialogValue adfVisible; // +0x1b4
    int unknown1bc; // The buttons below are only updated while this is 0.
    DialogValue efisActive; // +0x1c0
    DialogValue efisLock; // +0x1c8, GLOBAL.efis_init_flag
    DialogValue efisType; // +0x1d0
    DialogValue efisDensity; // +0x1d8
    DialogValue efisDepth; // +0x1e0
    DialogValue efisMode; // +0x1e8, 2 or 4
    int efisModeEnabled[2]; // +0x1f0
    DialogValue efisNavaid; // +0x1f8, 0 for NAV 1 or 1 for NAV 2
    int efisNavaidEnabled[2]; // +0x200
    DialogEdit efisAltitude; // +0x208
    int unknown21c;
};
typedef char CheckRadioDialog[sizeof(RadioDialog) == 0x220 ? 1 : -1];

// Errors shown by the dialog in addition to those of NUMERIC.DLL.
typedef enum RadioDialogError {
    RADIO_ERROR_INVALID = 4,
    RADIO_ERROR_ABOVE_RANGE = 6,
    RADIO_ERROR_POINT = 8, // Misplaced decimal point
    RADIO_ERROR_MAXIMUM = 0xb,
    RADIO_ERROR_MINIMUM = 0xc,
    RADIO_ERROR_GAUGE = 0x1000, // Exactly one of VOR 2 and ADF must be visible
    RADIO_ERROR_TOO_LONG = 0x1001,
    RADIO_ERROR_EMPTY = 0x1003,
    RADIO_ERROR_CHOICE = 0x1005,
    RADIO_ERROR_TOO_SHORT = 0x1009
} RadioDialogError;

#endif
