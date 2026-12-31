#include "dialogs/position_dialog.h"

enum {
    EDIT_CONTROL = 4,
    NUMBER_FIELD = 0x1000,
    TRIM_ZEROS = 0x10000,
    FORMAT_UNSIGNED16 = 0,
    FORMAT_LONGITUDE = 0x14,
    FORMAT_LATITUDE = 0x15,
    FORMAT_SEVEN_DIGITS = 0x1b,
    FORMAT_MAGNETIC_COURSE = 0x4d,
    FORMAT_POSITION_WHOLE = 0x50,
    POSITION_EVENT = 0x14,
    POSITION_CHANGED = 0x33
};

// The simulator publishes SetForwardSpeed at +0x3c in its FS6 linkage.
typedef struct PositionSimulation {
    FS6LINK header;
    void* otherServices[9];
    void (*setForwardSpeed)(unsigned speed);
} PositionSimulation;

// GLOBAL: FACILITIES 0x20728570
unsigned long g_positionSpeed = 0;
// GLOBAL: FACILITIES 0x20728574
unsigned short g_positionHeading = 0;
// GLOBAL: FACILITIES 0x20728578
LATLONALTPBH g_aircraftPosition = { 0 };
// GLOBAL: FACILITIES 0x207285a0
LATLONALTPBH g_towerPosition = { 0 };
// GLOBAL: FACILITIES 0x207285c4
int g_copiedPosition = 0;
// Nothing in the module uses these 8 bytes.
// GLOBAL: FACILITIES 0x207285c8
char g_unusedPositionText[8] = { 0 };

// GLOBAL: FACILITIES 0x207285d0
char g_minAltitude[8] = { 0 };
// GLOBAL: FACILITIES 0x207285d8
char g_maxAltitude[8] = { 0 };
// The retail image reserves 64 bytes here with no direct references.
// GLOBAL: FACILITIES 0x207285e0
char g_unusedPositionData[64] = { 0 };
// GLOBAL: FACILITIES 0x20728620
char g_towerLatitude[24] = { 0 };
// GLOBAL: FACILITIES 0x20728638
char g_towerLongitude[24] = { 0 };
// GLOBAL: FACILITIES 0x20728650
char g_towerAltitude[16] = { 0 };
// GLOBAL: FACILITIES 0x20728660
char g_aircraftLatitude[24] = { 0 };
// GLOBAL: FACILITIES 0x20728678
char g_aircraftLongitude[24] = { 0 };
// GLOBAL: FACILITIES 0x20728690
char g_aircraftAltitude[16] = { 0 };
// GLOBAL: FACILITIES 0x207286a0
char g_headingText[16] = { 0 };
// GLOBAL: FACILITIES 0x207286b0
char g_speedText[16] = { 0 };
// GLOBAL: FACILITIES 0x207286c0
char g_maxSpeed[16] = { 0 };
// GLOBAL: FACILITIES 0x207286d0
char g_minSpeed[24] = { 0 };

// GLOBAL: FACILITIES 0x20728120
SIF48 g_altitudeLimits[2] = { { 0, 0, -76 }, { 0, 0x047b, 30480 } };
// GLOBAL: FACILITIES 0x20728130
unsigned long g_speedLimits[2] = { 0, 500 };
// GLOBAL: FACILITIES 0x20728138
unsigned short g_headingLimits[2] = { 1, 360 };
// GLOBAL: FACILITIES 0x20728140
char g_maxHeading[16] = "360";
// GLOBAL: FACILITIES 0x20728150
char g_minHeading[16] = "001";

// GLOBAL: FACILITIES 0x20728160
PositionDialog g_positionDialog = {
    0, CheckPosition, AcceptPosition, CopyAircraftToTower, SelectFlight, ShowDirectoryFromAirport,
    0, 0,
    { 0, g_towerLatitude, 21 },
    { 0, g_towerLongitude, 21 },
    { 0, g_towerAltitude, 8, g_minAltitude, g_maxAltitude },
    { 0, g_aircraftLatitude, 21 },
    { 0, g_aircraftLongitude, 21 },
    { 0, g_aircraftAltitude, 8, g_minAltitude, g_maxAltitude },
    { 0, g_headingText, 10, g_minHeading, g_maxHeading },
    { 0, g_speedText, 8, g_minSpeed, g_maxSpeed }
};

// GLOBAL: FACILITIES 0x20728238
DialogField g_positionFields[] = {
    { EDIT_CONTROL, offsetof(PositionDialog, towerLatitude), NUMBER_FIELD | FORMAT_LATITUDE, &g_towerPosition.lat },
    { EDIT_CONTROL, offsetof(PositionDialog, towerLongitude), NUMBER_FIELD | FORMAT_LONGITUDE, &g_towerPosition.lon },
    { EDIT_CONTROL, offsetof(PositionDialog, towerAltitude), NUMBER_FIELD | TRIM_ZEROS | FORMAT_POSITION_WHOLE, &g_towerPosition.alt },
    { EDIT_CONTROL, offsetof(PositionDialog, heading), NUMBER_FIELD | FORMAT_MAGNETIC_COURSE, &g_positionHeading },
    { EDIT_CONTROL, offsetof(PositionDialog, speed), NUMBER_FIELD | TRIM_ZEROS | FORMAT_SEVEN_DIGITS, &g_positionSpeed },
    { EDIT_CONTROL, offsetof(PositionDialog, aircraftLatitude), NUMBER_FIELD | FORMAT_LATITUDE, &g_aircraftPosition.lat },
    { EDIT_CONTROL, offsetof(PositionDialog, aircraftLongitude), NUMBER_FIELD | FORMAT_LONGITUDE, &g_aircraftPosition.lon },
    { EDIT_CONTROL, offsetof(PositionDialog, aircraftAltitude), NUMBER_FIELD | TRIM_ZEROS | FORMAT_POSITION_WHOLE, &g_aircraftPosition.alt }
};

// Original: FACILITIES.DLL 0x20721e30
// FUNCTION: FACILITIES 0x20721e30
int ShowPositionDialog(void)
{
    if (InitPositionDialog())
        return -1;
    return ImportTable.api.link->dialog_show(DIALOG_POSITION, &g_positionDialog) ? -1 : 0;
}

// Original: FACILITIES.DLL 0x20721e60
// FUNCTION: FACILITIES 0x20721e60
int InitPositionDialog(void)
{
    g_positionDialog.result = 0;
    g_positionDialog.units = ImportTable.global.state->units_of_measure;
    if (LoadPosition())
        return -1;

    ImportTable.numeric.link->formatValue(&g_altitudeLimits[0], TRIM_ZEROS | FORMAT_POSITION_WHOLE, g_minAltitude);
    ImportTable.numeric.link->formatValue(&g_altitudeLimits[1], TRIM_ZEROS | FORMAT_POSITION_WHOLE, g_maxAltitude);
    ImportTable.numeric.link->formatValue(&g_speedLimits[0], TRIM_ZEROS | FORMAT_SEVEN_DIGITS, g_minSpeed);
    ImportTable.numeric.link->formatValue(&g_speedLimits[1], TRIM_ZEROS | FORMAT_SEVEN_DIGITS, g_maxSpeed);

    g_positionDialog.aircraftLatitude.changed = 0;
    g_positionDialog.aircraftLongitude.changed = 0;
    g_positionDialog.aircraftAltitude.changed = 0;
    g_positionDialog.towerLatitude.changed = 0;
    g_positionDialog.towerLongitude.changed = 0;
    g_copiedPosition = 0;
    return 0;
}

// Original: FACILITIES.DLL 0x20721f20
// FUNCTION: FACILITIES 0x20721f20
int AcceptPosition(PositionDialog* dialog)
{
    if (ImportTable.utility.link->readDialogFields(&g_positionFields[2], 3, &g_positionDialog, 0))
        return -1;

    if (dialog->towerLatitude.changed) {
        if (ImportTable.utility.link->readDialogFields(&g_positionFields[0], 1, &g_positionDialog, 0))
            return -1;
        if (ImportTable.api.link->memory_copy(&ImportTable.global.state->tower_position.lat,
                                              &g_towerPosition.lat, sizeof(g_towerPosition.lat)))
            return -1;
    }

    if (dialog->towerLongitude.changed) {
        if (ImportTable.utility.link->readDialogFields(&g_positionFields[1], 1, &g_positionDialog, 0))
            return -1;
        if (ImportTable.api.link->memory_copy(&ImportTable.global.state->tower_position.lon,
                                              &g_towerPosition.lon, sizeof(g_towerPosition.lon)))
            return -1;
    }

    // CopyAircraftToTower can change the texts without setting the edit flags.
    if (g_copiedPosition == 1) {
        if (ImportTable.utility.link->readDialogFields(&g_positionFields[0], 1, &g_positionDialog, 0))
            return -1;
        if (ImportTable.utility.link->readDialogFields(&g_positionFields[1], 1, &g_positionDialog, 0))
            return -1;
        if (ImportTable.api.link->memory_copy(&ImportTable.global.state->tower_position.lat,
                                              &g_towerPosition.lat, sizeof(g_towerPosition.lat)))
            return -1;
        if (ImportTable.api.link->memory_copy(&ImportTable.global.state->tower_position.lon,
                                              &g_towerPosition.lon, sizeof(g_towerPosition.lon)))
            return -1;
    }

    if (ImportTable.api.link->memory_copy(&ImportTable.global.state->tower_position.alt,
                                              &g_towerPosition.alt, sizeof(g_towerPosition.alt)))
        return -1;

    if (dialog->aircraftLatitude.changed) {
        if (ImportTable.utility.link->readDialogFields(&g_positionFields[5], 1, &g_positionDialog, 0))
            return -1;
        if (ImportTable.api.link->memory_copy(&ImportTable.global.state->plane0time.lat,
                                              &g_aircraftPosition.lat, sizeof(g_aircraftPosition.lat)))
            return -1;
    }

    if (dialog->aircraftLongitude.changed) {
        if (ImportTable.utility.link->readDialogFields(&g_positionFields[6], 1, &g_positionDialog, 0))
            return -1;
        if (ImportTable.api.link->memory_copy(&ImportTable.global.state->plane0time.lon,
                                              &g_aircraftPosition.lon, sizeof(g_aircraftPosition.lon)))
            return -1;
    }

    if (dialog->aircraftAltitude.changed) {
        if (ImportTable.utility.link->readDialogFields(&g_positionFields[7], 1, &g_positionDialog, 0))
            return -1;
        if (ImportTable.api.link->memory_copy(&ImportTable.global.state->plane0time.alt,
                                              &g_aircraftPosition.alt, sizeof(g_aircraftPosition.alt)))
            return -1;

        if (ImportTable.global.state->plane0time.alt.i || ImportTable.global.state->plane0time.alt.f) {
            ImportTable.global.state->sim_on_ground = 0;
            if (!dialog->aircraftLatitude.changed && !dialog->aircraftLongitude.changed &&
                ImportTable.global.state->plane0time.alt.i < (ImportTable.global.state->ground_alt >> 8))
                ImportTable.global.state->sim_on_ground = 1;
        } else {
            ImportTable.global.state->sim_on_ground = 1;
        }
    }

    ImportTable.global.state->plane0time.heading = g_positionHeading;
    ImportTable.global.state->plane0time.heading <<= 16;
    UpdateHemispheres();
    ((PositionSimulation*)ImportTable.global.state->sim_module_ptr)->setForwardSpeed(g_positionSpeed);
    ImportTable.global.state->load_all_textures = 8;
    ImportTable.events.link->post(POSITION_EVENT, POSITION_CHANGED, 0);
    ImportTable.global.state->fs_clamp = 7;
    ImportTable.global.state->desired_altitude_set = 1;
    ImportTable.global.state->desired_altitude.i = ImportTable.global.state->plane0time.alt.i;
    ImportTable.global.state->desired_altitude.f = ImportTable.global.state->plane0time.alt.f;
    ImportTable.global.state->desired_heading_set = 2;
    ImportTable.global.state->desired_heading = ImportTable.global.state->plane0time.heading;
    ImportTable.main.link->limitLatitude();
    ImportTable.flight.link->saveTemporaryFlight();
    return 0;
}

// Original: FACILITIES.DLL 0x207222f0
// FUNCTION: FACILITIES 0x207222f0
int CheckPosition(PositionDialog* dialog)
{
    SIF48 value;
    int error = 0;

    if (ImportTable.utility.link->readDialogFields(g_positionFields, 8, &g_positionDialog, 1))
        error = -1;

    // Of the four range checks, only the speed check can change the return value.
    dialog->aircraftAltitude.status = ImportTable.numeric.link->parseValueInRange(
        dialog->aircraftAltitude.text, FORMAT_POSITION_WHOLE, &value, g_altitudeLimits);
    dialog->towerAltitude.status = ImportTable.numeric.link->parseValueInRange(
        dialog->towerAltitude.text, FORMAT_POSITION_WHOLE, &value, g_altitudeLimits);
    dialog->heading.status = ImportTable.numeric.link->parseValueInRange(
        dialog->heading.text, FORMAT_UNSIGNED16, &value, g_headingLimits);
    dialog->speed.status = ImportTable.numeric.link->parseValueInRange(
        dialog->speed.text, FORMAT_SEVEN_DIGITS, &value, g_speedLimits);
    if (dialog->speed.status)
        error = -1;
    return error;
}

// Original: FACILITIES.DLL 0x207223b0
// FUNCTION: FACILITIES 0x207223b0
int CopyAircraftToTower(PositionDialog* dialog)
{
    ImportTable.api.link->string_copy(dialog->towerLatitude.text, dialog->aircraftLatitude.text);
    ImportTable.api.link->string_copy(dialog->towerLongitude.text, dialog->aircraftLongitude.text);
    ImportTable.api.link->string_copy(dialog->towerAltitude.text, dialog->aircraftAltitude.text);
    g_copiedPosition = 1;
    return 0;
}

// Original: FACILITIES.DLL 0x20722410
// FUNCTION: FACILITIES 0x20722410
int SelectFlight(PositionDialog* dialog)
{
    ImportTable.flight.link->showSelectFlightDialog();
    return LoadPosition() ? -1 : 0;
}

// Original: FACILITIES.DLL 0x20722430
// FUNCTION: FACILITIES 0x20722430
int LoadPosition(void)
{
    unsigned long speed;

    // Add half a degree in 16-bit turn units before formatting the heading.
    g_positionHeading = (unsigned short)(ImportTable.global.state->plane0time.heading >> 16);
    g_positionHeading += 91;

    if (ImportTable.api.link->memory_copy(&g_aircraftPosition,
                                          &ImportTable.global.state->plane0time.llapbh, sizeof(g_aircraftPosition)))
        return -1;
    if (ImportTable.api.link->memory_copy(&g_towerPosition,
                                          &ImportTable.global.state->tower_position, sizeof(g_towerPosition)))
        return -1;

    if (!ImportTable.global.state->indicated_aspd)
        speed = ImportTable.global.state->airspeed_true;
    else
        speed = ImportTable.global.state->airspeed_indicated;

    g_positionSpeed = speed >> 7;
    ImportTable.utility.link->writeDialogFields(g_positionFields, 8, &g_positionDialog);
    return 0;
}
