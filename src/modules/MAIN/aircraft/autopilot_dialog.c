#include <stdio.h>

#include "aircraft/number_formats.h"
#include "module/dialogs.h"
#include "module/functions.h"

typedef enum LateralMode {
    LATERAL_NONE,
    LATERAL_WING_LEVELER,
    LATERAL_ATTITUDE,
    LATERAL_HEADING
} LateralMode;

typedef enum ApproachMode {
    APPROACH_NONE,
    APPROACH_GLIDESLOPE, // Includes the localizer.
    APPROACH_LOCALIZER,
    APPROACH_NAV1,
    APPROACH_BACK_COURSE
} ApproachMode;

typedef struct AutopilotDialog {
    int result;
    int (*validate)(void* dialog);
    int unknown08;
    DialogValue autopilot;
    DialogValue lateralMode; // enum LateralMode
    DialogEdit heading;
    int unknown30[4];
    DialogValue altitudeLock;
    DialogEdit altitude;
    int unknown5c[7];
    DialogEdit airspeed;
    DialogEdit mach;
    int unknowna0[8];
    DialogEdit verticalSpeed;
    DialogValue yawDamper;
    DialogValue approachMode; // enum ApproachMode
} AutopilotDialog;
typedef char CheckAutopilotDialog[sizeof(AutopilotDialog) == 0xe4 ? 1 : -1];

// Lower and upper limit of numbers that NUMERIC.DLL parses.
typedef struct LongLimits {
    unsigned long minimum;
    unsigned long maximum;
} LongLimits;

typedef struct ShortLimits {
    short minimum;
    short maximum;
} ShortLimits;

static int ValidateAutopilotDialog(void* dialog);
static int RoundAutopilotSpeeds(AutopilotDialog* dialog);
static int RoundMach(AutopilotDialog* dialog);
static int RoundAirspeed(AutopilotDialog* dialog);
static int RoundVerticalSpeed(AutopilotDialog* dialog);
static int TransferAltitude(int control, AutopilotDialog* dialog, int action);
static int TransferHeading(int control, AutopilotDialog* dialog, int action);
static int TransferLateralMode(int control, AutopilotDialog* dialog, int action);
static int TransferApproachMode(int control, AutopilotDialog* dialog, int action);

// The limits of the altitude and the vertical speed stay empty.
// GLOBAL: MAIN 0x20951db0
char g_altitudeMinimum[8];
// GLOBAL: MAIN 0x20951db8
char g_altitudeMaximum[8];
// GLOBAL: MAIN 0x20951dc0
char g_verticalSpeedMinimum[8];
// GLOBAL: MAIN 0x20951dc8
char g_verticalSpeedMaximum[8];

// GLOBAL: MAIN 0x20956860
char g_headingText[7];
// GLOBAL: MAIN 0x20956868
char g_machText[7];
// GLOBAL: MAIN 0x20956870
char g_verticalSpeedText[7];
// GLOBAL: MAIN 0x20956878
char g_altitudeText[7];
// GLOBAL: MAIN 0x20956880
char g_airspeedText[7];

// GLOBAL: MAIN 0x2094b878
char g_headingMinimum[] = "001";
// GLOBAL: MAIN 0x2094b87c
char g_headingMaximum[] = "360";
// GLOBAL: MAIN 0x2094b880
char g_airspeedMinimum[8] = "0";
// GLOBAL: MAIN 0x2094b888
char g_airspeedMaximum[8] = "999";
// GLOBAL: MAIN 0x2094b890
char g_machMinimum[8] = "0";
// GLOBAL: MAIN 0x2094b898
char g_machMaximum[8] = "1.50";

// Altitude in meters, airspeed in knots and Mach number, all with 16 fraction bits.
// GLOBAL: MAIN 0x2094b8a0
LongLimits g_altitudeLimits = { 0, 30450 << 16 };
// Vertical speed in feet and in meters per minute.
// GLOBAL: MAIN 0x2094b8a8
ShortLimits g_verticalSpeedLimits = { -6000, 7000 };
// GLOBAL: MAIN 0x2094b8ac
ShortLimits g_metricVerticalSpeedLimits = { -1628, 2134 };
// GLOBAL: MAIN 0x2094b8b0
LongLimits g_airspeedLimits = { 0, 990 << 16 };
// GLOBAL: MAIN 0x2094b8b8
LongLimits g_machLimits = { 0, 0x18000 };

// GLOBAL: MAIN 0x2094b8c0
AutopilotDialog g_autopilotDialog = {
    0, ValidateAutopilotDialog, 0,
    { 0, 0 },
    { 0, LATERAL_NONE },
    { 0, g_headingText, sizeof(g_headingText), g_headingMinimum, g_headingMaximum },
    { 0 },
    { 0, 0 },
    { 0, g_altitudeText, sizeof(g_altitudeText), g_altitudeMinimum, g_altitudeMaximum },
    { 0 },
    { 0, g_airspeedText, sizeof(g_airspeedText), g_airspeedMinimum, g_airspeedMaximum },
    { 0, g_machText, sizeof(g_machText), g_machMinimum, g_machMaximum },
    { 0 },
    { 0, g_verticalSpeedText, sizeof(g_verticalSpeedText), g_verticalSpeedMinimum, g_verticalSpeedMaximum }
};

// GLOBAL: MAIN 0x2094b9a8
DialogField g_autopilotFields[] = {
    { DIALOG_FLAG, offsetof(AutopilotDialog, autopilot), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, autop_master), 1 },
    { DIALOG_CHOICE, offsetof(AutopilotDialog, lateralMode), DIALOG_CALLBACK, TransferLateralMode },
    { DIALOG_EDIT, offsetof(AutopilotDialog, heading), DIALOG_CALLBACK, TransferHeading },
    { DIALOG_FLAG, offsetof(AutopilotDialog, altitudeLock), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, altit_lock), 1 },
    { DIALOG_EDIT, offsetof(AutopilotDialog, altitude), DIALOG_CALLBACK, TransferAltitude },
    { DIALOG_FLAG, offsetof(AutopilotDialog, yawDamper), DIALOG_FLAG_INT, (void*)offsetof(GLOBAL, yaw_damper), 1 },
    { DIALOG_CHOICE, offsetof(AutopilotDialog, approachMode), DIALOG_CALLBACK, TransferApproachMode }
};

// Fields that the callbacks transfer.
// GLOBAL: MAIN 0x2094ba38
DialogField g_altitudeInputField = {
    DIALOG_EDIT, offsetof(AutopilotDialog, altitude), DIALOG_NUMBER + FORMAT_ALTITUDE, (void*)offsetof(GLOBAL, altit_lock_var), 1
};
// GLOBAL: MAIN 0x2094ba50
DialogField g_headingField = {
    DIALOG_EDIT, offsetof(AutopilotDialog, heading), DIALOG_NUMBER + FORMAT_HEADING, (void*)offsetof(GLOBAL, heading_lock_dir), 1
};
// GLOBAL: MAIN 0x2094ba68
DialogField g_altitudeOutputField = {
    DIALOG_EDIT, offsetof(AutopilotDialog, altitude), DIALOG_TRIMMED_NUMBER + FORMAT_ALTITUDE, (void*)offsetof(GLOBAL, altit_lock_var), 1
};

// Rounds the entered altitude to hundreds of the displayed unit.
// Original: MAIN.DLL 0x209342b0
// FUNCTION: MAIN 0x209342b0
static void RoundAltitude(AutopilotDialog* dialog)
{
    unsigned long value;

    if (!ImportTable.numeric.link->parseValueInRange(dialog->altitude.text, FORMAT_TRIMMED + FORMAT_ALTITUDE, &value, &g_altitudeLimits)) {
        double altitude = value;
        if (ImportTable.global.state->units_of_measure != UNITS_METRIC_METERS)
            altitude *= 3.28084;
        altitude *= 0.01 / 65536.0;
        value = (unsigned long)(altitude + 0.5) * 100;
        ImportTable.numeric.link->formatValue(&value, FORMAT_TRIMMED + FORMAT_LONG, g_autopilotDialog.altitude.text);
    }
}

// Original: MAIN.DLL 0x20934340
// FUNCTION: MAIN 0x20934340
static int ValidateAutopilotDialog(void* dialog)
{
    int result;

    RoundAltitude((AutopilotDialog*)dialog);
    ImportTable.utilities.link->readDialogFields(g_autopilotFields, 7, dialog, 1);
    result = RoundAutopilotSpeeds((AutopilotDialog*)dialog);
    if (!result)
        result = AcceptDialog(dialog);
    return result;
}

// Original: MAIN.DLL 0x20934380
// FUNCTION: MAIN 0x20934380
static int RoundAutopilotSpeeds(AutopilotDialog* dialog)
{
    int mach = dialog->mach.status = RoundMach(dialog);
    int airspeed = dialog->airspeed.status = RoundAirspeed(dialog);
    int verticalSpeed = dialog->verticalSpeed.status = RoundVerticalSpeed(dialog);
    return mach | airspeed | verticalSpeed;
}

// Original: MAIN.DLL 0x209343c0
// FUNCTION: MAIN 0x209343c0
static int RoundMach(AutopilotDialog* dialog)
{
    unsigned long value;
    int result;

    result = ImportTable.numeric.link->parseValueInRange(dialog->mach.text, FORMAT_MACH, &value, &g_machLimits);
    if (!result) {
        double mach = value * (100.0 / 65536.0);
        unsigned long hundredths = (unsigned long)(mach + 0.5);
        sprintf(dialog->mach.text, "%4.2lf", hundredths * 0.01);
        result = ImportTable.numeric.link->parseValueInRange(dialog->mach.text, FORMAT_MACH, &value, &g_machLimits);
    }
    return result;
}

// Original: MAIN.DLL 0x20934470
// FUNCTION: MAIN 0x20934470
static int RoundAirspeed(AutopilotDialog* dialog)
{
    unsigned long value;
    int result;

    result = ImportTable.numeric.link->parseValueInRange(dialog->airspeed.text, FORMAT_AIRSPEED, &value, &g_airspeedLimits);
    if (!result) {
        double speed = (value >> 16) * 0.1;
        unsigned long tens = (unsigned long)(speed + 0.5);
        value = (unsigned long)(tens * 10.0) << 16;
        if (value > g_airspeedLimits.maximum)
            value = g_airspeedLimits.maximum;
        ImportTable.numeric.link->formatValue(&value, FORMAT_TRIMMED + FORMAT_AIRSPEED, dialog->airspeed.text);
        result = ImportTable.numeric.link->parseValueInRange(dialog->airspeed.text, FORMAT_AIRSPEED, &value, &g_airspeedLimits);
    }
    return result;
}

#define ROUND(value) ((short)((value) >= 0.0 ? (value) + 0.5 : (value) - 0.5))

// Rounds to steps of 50 below 1000 and to steps of 100 above.
// Original: MAIN.DLL 0x20934530
// FUNCTION: MAIN 0x20934530
static int RoundVerticalSpeed(AutopilotDialog* dialog)
{
    short value;
    int result;

    if (ImportTable.global.state->units_of_measure == UNITS_METRIC_METERS)
        result = ImportTable.numeric.link->parseValueInRange(dialog->verticalSpeed.text, FORMAT_VERTICAL_SPEED, &value, &g_metricVerticalSpeedLimits);
    else
        result = ImportTable.numeric.link->parseValueInRange(dialog->verticalSpeed.text, FORMAT_VERTICAL_SPEED, &value, &g_verticalSpeedLimits);
    if (!result) {
        double speed = value;
        if (speed < 1000.0 && speed > -1000.0)
            value = (short)(ROUND(speed * 0.02) * 50.0);
        else
            value = (short)(ROUND(speed * 0.01) * 100.0);
        // The limits are chosen by another condition than above and below, so
        // the metric limits also apply to feet per minute.
        if (ImportTable.global.state->units_of_measure != UNITS_ENGLISH) {
            if (value > g_metricVerticalSpeedLimits.maximum)
                value = g_metricVerticalSpeedLimits.maximum;
            else if (value < g_metricVerticalSpeedLimits.minimum)
                value = g_metricVerticalSpeedLimits.minimum;
        } else {
            if (value > g_verticalSpeedLimits.maximum)
                value = g_verticalSpeedLimits.maximum;
            else if (value < g_verticalSpeedLimits.minimum)
                value = g_verticalSpeedLimits.minimum;
        }
        if (ImportTable.global.state->units_of_measure == UNITS_METRIC_METERS) {
            ImportTable.numeric.link->formatValue(&value, FORMAT_TRIMMED + FORMAT_VERTICAL_SPEED, dialog->verticalSpeed.text);
            result = ImportTable.numeric.link->parseValueInRange(dialog->verticalSpeed.text, FORMAT_VERTICAL_SPEED, &value, &g_metricVerticalSpeedLimits);
        } else {
            ImportTable.numeric.link->formatValue(&value, FORMAT_TRIMMED + FORMAT_VERTICAL_SPEED, dialog->verticalSpeed.text);
            result = ImportTable.numeric.link->parseValueInRange(dialog->verticalSpeed.text, FORMAT_VERTICAL_SPEED, &value, &g_verticalSpeedLimits);
        }
    }
    return result;
}

// SelectAircraft and SelectStartupDemo store this address several times as an
// immediate. VC5 loads the address of one function only once, so the source had
// separate functions. LINK 5.0 folds identical external functions. The PDB keeps
// the lines of one definition only, which carries the annotation for reccmp.
// Original: MAIN.DLL 0x209346e0
int InitializeAircraftDialog(void* dialog)
{
    return 0;
}

// The linker folds the six functions that do nothing and keeps the lines of this one.
// Original: MAIN.DLL 0x209346e0
// FUNCTION: MAIN 0x209346e0
int CancelAircraftDialog(void* dialog)
{
    return 0;
}

// Original: MAIN.DLL 0x209346e0
int InitializeDemoDialog(void* dialog)
{
    return 0;
}

// Original: MAIN.DLL 0x209346e0
int ApplyDemoDialog(void* dialog)
{
    return 0;
}

// Original: MAIN.DLL 0x209346e0
int CancelDemoDialog(void* dialog)
{
    return 0;
}

// Default callback of dialogs that need no validation.
// Original: MAIN.DLL 0x209346e0
int AcceptDialog(void* dialog)
{
    return 0;
}

// Original: MAIN.DLL 0x209346f0
// FUNCTION: MAIN 0x209346f0
static int TransferAltitude(int control, AutopilotDialog* dialog, int action)
{
    unsigned long value;
    int result = 0;

    switch (action) {
    case DIALOG_FIELD_SHOW:
        ImportTable.utilities.link->writeDialogFields(&g_altitudeOutputField, 1, &g_autopilotDialog);
        break;
    case DIALOG_FIELD_STORE:
        if (dialog->altitudeLock.value)
            result = ImportTable.utilities.link->readDialogFields(&g_altitudeInputField, 1, &g_autopilotDialog, 0);
        break;
    case DIALOG_FIELD_CHECK:
        if (dialog->altitudeLock.value) {
            result = ImportTable.numeric.link->parseValueInRange(dialog->altitude.text, FORMAT_ALTITUDE, &value, &g_altitudeLimits);
            dialog->altitude.status = result;
        }
        break;
    }
    return result;
}

// Original: MAIN.DLL 0x20934780
// FUNCTION: MAIN 0x20934780
static int TransferHeading(int control, AutopilotDialog* dialog, int action)
{
    int result = 0;

    switch (action) {
    case DIALOG_FIELD_SHOW:
        ImportTable.utilities.link->writeDialogFields(&g_headingField, 1, &g_autopilotDialog);
        break;
    case DIALOG_FIELD_STORE:
        if (dialog->lateralMode.value == LATERAL_HEADING)
            result = ImportTable.utilities.link->readDialogFields(&g_headingField, 1, dialog, 0);
        break;
    case DIALOG_FIELD_CHECK:
        result = ImportTable.utilities.link->readDialogFields(&g_headingField, 1, &g_autopilotDialog, 1);
        break;
    }
    return result;
}

// Original: MAIN.DLL 0x209347f0
// FUNCTION: MAIN 0x209347f0
static int TransferLateralMode(int control, AutopilotDialog* dialog, int action)
{
    switch (action) {
    case DIALOG_FIELD_SHOW:
        if (ImportTable.global.state->wing_leveler == 1)
            dialog->lateralMode.value = LATERAL_WING_LEVELER;
        else if (ImportTable.global.state->att_hold == 1)
            dialog->lateralMode.value = LATERAL_ATTITUDE;
        else if (ImportTable.global.state->heading_lock == 1)
            dialog->lateralMode.value = LATERAL_HEADING;
        else
            dialog->lateralMode.value = LATERAL_NONE;
        break;
    case DIALOG_FIELD_STORE:
        switch (dialog->lateralMode.value) {
        case LATERAL_NONE:
            ImportTable.global.state->wing_leveler = 0;
            ImportTable.global.state->att_hold = 0;
            ImportTable.global.state->heading_lock = 0;
            break;
        case LATERAL_WING_LEVELER:
            ImportTable.global.state->wing_leveler = 1;
            ImportTable.global.state->att_hold = 0;
            ImportTable.global.state->heading_lock = 0;
            break;
        case LATERAL_ATTITUDE:
            ImportTable.global.state->wing_leveler = 0;
            ImportTable.global.state->att_hold = 1;
            ImportTable.global.state->heading_lock = 0;
            break;
        case LATERAL_HEADING:
            ImportTable.global.state->wing_leveler = 0;
            ImportTable.global.state->att_hold = 0;
            ImportTable.global.state->heading_lock = 1;
            break;
        }
        break;
    }
    return 0;
}

// Original: MAIN.DLL 0x20934940
// FUNCTION: MAIN 0x20934940
static int TransferApproachMode(int control, AutopilotDialog* dialog, int action)
{
    switch (action) {
    case DIALOG_FIELD_SHOW:
        if (ImportTable.global.state->gs_hold == 1)
            dialog->approachMode.value = APPROACH_GLIDESLOPE;
        else if (ImportTable.global.state->apr_hold == 1)
            dialog->approachMode.value = APPROACH_LOCALIZER;
        else if (ImportTable.global.state->nav1_lock == 1)
            dialog->approachMode.value = APPROACH_NAV1;
        else if (ImportTable.global.state->bc_hold == 1)
            dialog->approachMode.value = APPROACH_BACK_COURSE;
        else
            dialog->approachMode.value = APPROACH_NONE;
        break;
    case DIALOG_FIELD_STORE:
        switch (dialog->approachMode.value) {
        case APPROACH_NONE:
            ImportTable.global.state->gs_hold = 0;
            ImportTable.global.state->apr_hold = 0;
            ImportTable.global.state->nav1_lock = 0;
            ImportTable.global.state->bc_hold = 0;
            break;
        case APPROACH_GLIDESLOPE:
            ImportTable.global.state->gs_hold = 1;
            ImportTable.global.state->apr_hold = 1;
            ImportTable.global.state->nav1_lock = 0;
            ImportTable.global.state->bc_hold = 0;
            break;
        case APPROACH_LOCALIZER:
            ImportTable.global.state->gs_hold = 0;
            ImportTable.global.state->apr_hold = 1;
            ImportTable.global.state->nav1_lock = 0;
            ImportTable.global.state->bc_hold = 0;
            break;
        case APPROACH_NAV1:
            ImportTable.global.state->gs_hold = 0;
            ImportTable.global.state->apr_hold = 0;
            ImportTable.global.state->nav1_lock = 1;
            ImportTable.global.state->bc_hold = 0;
            break;
        case APPROACH_BACK_COURSE:
            ImportTable.global.state->gs_hold = 0;
            ImportTable.global.state->apr_hold = 0;
            ImportTable.global.state->nav1_lock = 0;
            ImportTable.global.state->bc_hold = 1;
            break;
        }
        break;
    }
    return 0;
}
