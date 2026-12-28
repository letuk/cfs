#include "aircraft/number_formats.h"
#include "module/dialogs.h"
#include "module/functions.h"

// Tanks of the fuel page from left to right, then the center tank.
typedef enum FuelTank {
    TANK_LEFT_AUX,
    TANK_LEFT_MAIN,
    TANK_RIGHT_MAIN,
    TANK_RIGHT_AUX,
    TANK_CENTER,
    TANK_COUNT
} FuelTank;

// Edit control of the fuel page that the user changed last.
typedef enum FuelChange {
    FUEL_CHANGE_NONE,
    FUEL_CHANGE_PERCENT,
    FUEL_CHANGE_VOLUME,
    FUEL_CHANGE_WEIGHT
} FuelChange;

// Settings of the user aircraft: realism, reliability, crash detection,
// engines, fuel and instrument failures.
typedef struct AircraftSettingsDialog AircraftSettingsDialog;
struct AircraftSettingsDialog {
    int result;
    int (*validate)(AircraftSettingsDialog* dialog);
    int unknown08[5];
    int unknown1c;
    int change; // enum FuelChange
    int changedTank; // enum FuelTank

    int unknown28;
    DialogValue realism;
    DialogValue unknown34;
    DialogValue autoCoordination;
    DialogValue engineStop;
    DialogValue realismSystem02; // Named by its bit in GLOBAL::realism_systems.
    DialogValue unknown54;
    DialogValue realismSystem20;
    char* pressureMillibars;
    char* pressureInches;
    DialogEdit altimeterMillibars;
    DialogEdit altimeterInches;
    int (*convertToMillibars)(AircraftSettingsDialog* dialog);
    int (*convertToInches)(AircraftSettingsDialog* dialog);

    int unknown9c;
    DialogValue reliability;
    DialogValue unknowna8;
    DialogValue realismSystem08;
    DialogValue realismSystem04;

    int unknownc0;
    DialogValue crash;
    DialogValue airframe;
    DialogValue aircraftDamage;
    DialogValue offRunway;
    DialogValue crashWithOther;

    int unknownec;
    DialogValue starters[4];
    int unknown110;
    DialogValue engineSelected[4];
    DialogValue allEnginesSelected;
    DialogValue magnetos;
    int unknown144;
    DialogValue mixture;
    DialogValue flameout;
    int unknown158;
    DialogValue propellerAdvance;

    int unknown164;
    DialogValue tankSelection;
    DialogValue selectedTank;
    char* unknown178;
    DialogEdit percents[TANK_COUNT];
    DialogEdit volumes[TANK_COUNT]; // Gallons or liters.
    DialogEdit weights[TANK_COUNT]; // Pounds or kilograms.
    char* capacities[TANK_COUNT];
    int (*applyPercent)(AircraftSettingsDialog* dialog, int tank);
    int (*applyVolume)(AircraftSettingsDialog* dialog, int tank);
    int (*applyWeight)(AircraftSettingsDialog* dialog, int tank);

    int unknown2c8;
    DialogValue communicationRadio;
    DialogValue navigationRadio;
    DialogValue adf;
    DialogValue transponder;
    DialogValue fuelIndicator;
    DialogValue engine;
    DialogValue vacuum;
    DialogValue electrical;
    DialogValue pitot;
    DialogValue airspeedIndicator;
    DialogValue attitudeIndicator;
    DialogValue altimeter;
    DialogValue headingIndicator;
    DialogValue turnCoordinator;
    DialogValue verticalSpeedIndicator;
    DialogValue compass;
};
typedef char CheckAircraftSettingsDialog[
    offsetof(AircraftSettingsDialog, percents) == 0x17c && sizeof(AircraftSettingsDialog) == 0x34c ? 1 : -1];

static int ValidateAircraftDialog(AircraftSettingsDialog* dialog);
static int ConvertAltimeterToMillibars(AircraftSettingsDialog* dialog);
static int ConvertAltimeterToInches(AircraftSettingsDialog* dialog);
static int ApplyFuelPercent(AircraftSettingsDialog* dialog, int tank);
static int ApplyFuelVolume(AircraftSettingsDialog* dialog, int tank);
static int ApplyFuelWeight(AircraftSettingsDialog* dialog, int tank);

static int TransferAllEngines(int control, AircraftSettingsDialog* dialog, int action);
static int TransferLeftAuxPercent(int control, AircraftSettingsDialog* dialog, int action);
static int TransferLeftMainPercent(int control, AircraftSettingsDialog* dialog, int action);
static int TransferCenterPercent(int control, AircraftSettingsDialog* dialog, int action);
static int TransferRightMainPercent(int control, AircraftSettingsDialog* dialog, int action);
static int TransferRightAuxPercent(int control, AircraftSettingsDialog* dialog, int action);
static int TransferLeftAuxVolume(int control, AircraftSettingsDialog* dialog, int action);
static int TransferLeftMainVolume(int control, AircraftSettingsDialog* dialog, int action);
static int TransferCenterVolume(int control, AircraftSettingsDialog* dialog, int action);
static int TransferRightMainVolume(int control, AircraftSettingsDialog* dialog, int action);
static int TransferRightAuxVolume(int control, AircraftSettingsDialog* dialog, int action);
static int TransferLeftAuxWeight(int control, AircraftSettingsDialog* dialog, int action);
static int TransferLeftMainWeight(int control, AircraftSettingsDialog* dialog, int action);
static int TransferCenterWeight(int control, AircraftSettingsDialog* dialog, int action);
static int TransferRightMainWeight(int control, AircraftSettingsDialog* dialog, int action);
static int TransferRightAuxWeight(int control, AircraftSettingsDialog* dialog, int action);

// Fuel levels in percent as last shown. Nothing reads them.
// GLOBAL: MAIN 0x20951dd0
double g_fuelPercents[TANK_COUNT];
// GLOBAL: MAIN 0x20951df8
char g_pressureMillibarsText[9];
// GLOBAL: MAIN 0x20951e08
char g_pressureInchesText[9];
// GLOBAL: MAIN 0x20951e18
char g_fuelVolumeTexts[TANK_COUNT][9];
// GLOBAL: MAIN 0x20951e48
char g_altimeterMillibarsText[9];
// GLOBAL: MAIN 0x20951e58
char g_fuelWeightTexts[TANK_COUNT][9];
// GLOBAL: MAIN 0x20951e88
char g_fuelCapacityTexts[TANK_COUNT][9];
// GLOBAL: MAIN 0x20951eb8
char g_altimeterInchesText[9];
// GLOBAL: MAIN 0x20951ec8
char g_altimeterMillibarsMinimum[9];
// GLOBAL: MAIN 0x20951ed8
char g_altimeterMillibarsMaximum[9];
// GLOBAL: MAIN 0x20951ee8
char g_fuelVolumeMaximums[TANK_COUNT][9];
// GLOBAL: MAIN 0x20951f18
char g_altimeterInchesMinimum[9];
// GLOBAL: MAIN 0x20951f28
char g_fuelPercentTexts[TANK_COUNT][9];
// GLOBAL: MAIN 0x20951f58
char g_fuelWeightMaximums[TANK_COUNT][9];
// GLOBAL: MAIN 0x20951f88
char g_fuelPageText[9];
// GLOBAL: MAIN 0x20951f98
char g_altimeterInchesMaximum[9];

// GLOBAL: MAIN 0x2094ba90
char g_fuelPercentMinimums[TANK_COUNT][9] = { "0", "0", "0", "0", "0" };
// GLOBAL: MAIN 0x2094bac0
char g_fuelPercentMaximums[TANK_COUNT][9] = { "100", "100", "100", "100", "100" };
// GLOBAL: MAIN 0x2094baf0
char g_fuelVolumeMinimums[TANK_COUNT][9] = { "0", "0", "0", "0", "0" };
// GLOBAL: MAIN 0x2094bb20
char g_fuelWeightMinimums[TANK_COUNT][9] = { "0", "0", "0", "0", "0" };

// The texts of the tanks are assigned by position, which exchanges the rows
// compared to enum FuelTank.
#define FUEL_EDIT(texts, minimums, maximums, row) \
    { 0, texts[row], sizeof(texts[row]) - 1, minimums[row], maximums[row] }
#define FUEL_EDITS(texts, minimums, maximums) { \
        FUEL_EDIT(texts, minimums, maximums, 0), \
        FUEL_EDIT(texts, minimums, maximums, 1), \
        FUEL_EDIT(texts, minimums, maximums, 4), \
        FUEL_EDIT(texts, minimums, maximums, 2), \
        FUEL_EDIT(texts, minimums, maximums, 3) \
    }

// No code or data outside of this file refers to this block.
// GLOBAL: MAIN 0x2094bb50
AircraftSettingsDialog g_aircraftSettingsDialog = {
    0, ValidateAircraftDialog, { 0 }, 0xffff, FUEL_CHANGE_NONE, 0,

    0, { 0, 0 }, { 0, 100 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },
    g_pressureMillibarsText, g_pressureInchesText,
    { 0, g_altimeterMillibarsText, 8, g_altimeterMillibarsMinimum, g_altimeterMillibarsMaximum },
    { 0, g_altimeterInchesText, 8, g_altimeterInchesMinimum, g_altimeterInchesMaximum },
    ConvertAltimeterToMillibars, ConvertAltimeterToInches,

    0, { 0, 100 }, { 0, 100 }, { 0, 0 }, { 0, 0 },

    0, { 0, 1 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },

    0, { { 0, 3 }, { 0, 3 }, { 0, 3 }, { 0, 3 } },
    1, { { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { 0, 0 }, { 0, 0 },
    1, { 0, 0 }, { 0, 0 },
    1, { 0, 0 },

    0, { 0, 0 }, { 0, 1 }, g_fuelPageText,
    FUEL_EDITS(g_fuelPercentTexts, g_fuelPercentMinimums, g_fuelPercentMaximums),
    FUEL_EDITS(g_fuelVolumeTexts, g_fuelVolumeMinimums, g_fuelVolumeMaximums),
    FUEL_EDITS(g_fuelWeightTexts, g_fuelWeightMinimums, g_fuelWeightMaximums),
    { g_fuelCapacityTexts[0], g_fuelCapacityTexts[1], g_fuelCapacityTexts[4], g_fuelCapacityTexts[2], g_fuelCapacityTexts[3] },
    ApplyFuelPercent, ApplyFuelVolume, ApplyFuelWeight
};

#define AIRCRAFT_FIELD(control, member, format, variable) \
    { control, offsetof(AircraftSettingsDialog, member), format, (void*)offsetof(GLOBAL, variable), 1 }
#define AIRCRAFT_CALLBACK(control, member, callback) \
    { control, offsetof(AircraftSettingsDialog, member), DIALOG_CALLBACK, callback }

// GLOBAL: MAIN 0x2094bea0
DialogField g_aircraftFields[] = {
    AIRCRAFT_FIELD(DIALOG_CHOICE, realism, DIALOG_VALUE_SHORT, realism_sense),
    AIRCRAFT_FIELD(DIALOG_FLAG, autoCoordination, DIALOG_FLAG_INT, auto_coord),
    AIRCRAFT_FIELD(DIALOG_FLAG, engineStop, DIALOG_FLAG_SHORT, real_eng_stop),
    AIRCRAFT_FIELD(DIALOG_FLAG, realismSystem02, DIALOG_SHORT_BITS + 0x02, realism_systems),
    AIRCRAFT_FIELD(DIALOG_FLAG, realismSystem20, DIALOG_SHORT_BITS + 0x20, realism_systems),
    AIRCRAFT_FIELD(DIALOG_TEXT, pressureMillibars, DIALOG_NUMBER + FORMAT_MILLIBARS, average_temp_pres.barom_pressure),
    AIRCRAFT_FIELD(DIALOG_TEXT, pressureInches, DIALOG_NUMBER + FORMAT_INCHES, average_temp_pres.barom_pressure),
    AIRCRAFT_FIELD(DIALOG_EDIT, altimeterMillibars, DIALOG_NUMBER + FORMAT_MILLIBARS, altimeter_barom_pressure),
    AIRCRAFT_FIELD(DIALOG_EDIT, altimeterInches, DIALOG_NUMBER + FORMAT_INCHES, altimeter_barom_pressure),
    AIRCRAFT_FIELD(DIALOG_CHOICE, reliability, DIALOG_VALUE_SHORT, reliability_sense),
    AIRCRAFT_FIELD(DIALOG_FLAG, realismSystem08, DIALOG_SHORT_BITS + 0x08, realism_systems),
    AIRCRAFT_FIELD(DIALOG_FLAG, realismSystem04, DIALOG_SHORT_BITS + 0x04, realism_systems),
    AIRCRAFT_FIELD(DIALOG_CHOICE, crash, DIALOG_CHOICE_SHORT, crash_cycl),
    AIRCRAFT_FIELD(DIALOG_FLAG, airframe, DIALOG_FLAG_SHORT, real_airframe),
    AIRCRAFT_FIELD(DIALOG_FLAG, aircraftDamage, DIALOG_FLAG_SHORT, crash_aircraft_damage),
    AIRCRAFT_FIELD(DIALOG_FLAG, offRunway, DIALOG_FLAG_SHORT, crash_off_runway),
    AIRCRAFT_FIELD(DIALOG_FLAG, crashWithOther, DIALOG_FLAG_SHORT, crash_with_other),
    AIRCRAFT_FIELD(DIALOG_CHOICE, starters[0], DIALOG_CHOICE_SHORT, eng1.starter),
    AIRCRAFT_FIELD(DIALOG_CHOICE, starters[1], DIALOG_CHOICE_SHORT, eng2.starter),
    AIRCRAFT_FIELD(DIALOG_CHOICE, starters[2], DIALOG_CHOICE_SHORT, eng3.starter),
    AIRCRAFT_FIELD(DIALOG_CHOICE, starters[3], DIALOG_CHOICE_SHORT, eng4.starter),
    AIRCRAFT_CALLBACK(DIALOG_FLAG, allEnginesSelected, TransferAllEngines),
    AIRCRAFT_FIELD(DIALOG_FLAG, engineSelected[0], DIALOG_INT_BITS + 0x01, engine_control_select),
    AIRCRAFT_FIELD(DIALOG_FLAG, engineSelected[1], DIALOG_INT_BITS + 0x02, engine_control_select),
    AIRCRAFT_FIELD(DIALOG_FLAG, engineSelected[2], DIALOG_INT_BITS + 0x04, engine_control_select),
    AIRCRAFT_FIELD(DIALOG_FLAG, engineSelected[3], DIALOG_INT_BITS + 0x08, engine_control_select),
    AIRCRAFT_FIELD(DIALOG_FLAG, magnetos, DIALOG_FLAG_SHORT, real_magnetos),
    AIRCRAFT_FIELD(DIALOG_FLAG, mixture, DIALOG_FLAG_SHORT, real_mixture),
    AIRCRAFT_FIELD(DIALOG_FLAG, flameout, DIALOG_FLAG_SHORT, real_flameout),
    AIRCRAFT_FIELD(DIALOG_CHOICE, propellerAdvance, DIALOG_CHOICE_INT, prop_adv_sel),
    AIRCRAFT_FIELD(DIALOG_FLAG, tankSelection, DIALOG_FLAG_SHORT, real_tank_sel),
    AIRCRAFT_FIELD(DIALOG_CHOICE, selectedTank, DIALOG_CHOICE_INT, fuel_tank_selector),
    AIRCRAFT_CALLBACK(DIALOG_EDIT, percents[TANK_LEFT_AUX], TransferLeftAuxPercent),
    AIRCRAFT_CALLBACK(DIALOG_EDIT, percents[TANK_LEFT_MAIN], TransferLeftMainPercent),
    AIRCRAFT_CALLBACK(DIALOG_EDIT, percents[TANK_CENTER], TransferCenterPercent),
    AIRCRAFT_CALLBACK(DIALOG_EDIT, percents[TANK_RIGHT_MAIN], TransferRightMainPercent),
    AIRCRAFT_CALLBACK(DIALOG_EDIT, percents[TANK_RIGHT_AUX], TransferRightAuxPercent),
    AIRCRAFT_CALLBACK(DIALOG_EDIT, volumes[TANK_LEFT_AUX], TransferLeftAuxVolume),
    AIRCRAFT_CALLBACK(DIALOG_EDIT, volumes[TANK_LEFT_MAIN], TransferLeftMainVolume),
    AIRCRAFT_CALLBACK(DIALOG_EDIT, volumes[TANK_CENTER], TransferCenterVolume),
    AIRCRAFT_CALLBACK(DIALOG_EDIT, volumes[TANK_RIGHT_MAIN], TransferRightMainVolume),
    AIRCRAFT_CALLBACK(DIALOG_EDIT, volumes[TANK_RIGHT_AUX], TransferRightAuxVolume),
    AIRCRAFT_CALLBACK(DIALOG_EDIT, weights[TANK_LEFT_AUX], TransferLeftAuxWeight),
    AIRCRAFT_CALLBACK(DIALOG_EDIT, weights[TANK_LEFT_MAIN], TransferLeftMainWeight),
    AIRCRAFT_CALLBACK(DIALOG_EDIT, weights[TANK_CENTER], TransferCenterWeight),
    AIRCRAFT_CALLBACK(DIALOG_EDIT, weights[TANK_RIGHT_MAIN], TransferRightMainWeight),
    AIRCRAFT_CALLBACK(DIALOG_EDIT, weights[TANK_RIGHT_AUX], TransferRightAuxWeight),
    AIRCRAFT_FIELD(DIALOG_FLAG, communicationRadio, DIALOG_FLAG_CHAR, pp_com),
    AIRCRAFT_FIELD(DIALOG_FLAG, navigationRadio, DIALOG_FLAG_CHAR, pp_nav),
    AIRCRAFT_FIELD(DIALOG_FLAG, adf, DIALOG_FLAG_CHAR, pp_adf),
    AIRCRAFT_FIELD(DIALOG_FLAG, transponder, DIALOG_FLAG_CHAR, pp_xpndr),
    AIRCRAFT_FIELD(DIALOG_FLAG, fuelIndicator, DIALOG_FLAG_CHAR, pp_fuel_ind),
    AIRCRAFT_FIELD(DIALOG_FLAG, engine, DIALOG_FLAG_CHAR, pp_engine),
    AIRCRAFT_FIELD(DIALOG_FLAG, vacuum, DIALOG_FLAG_CHAR, pp_vacuum),
    AIRCRAFT_FIELD(DIALOG_FLAG, electrical, DIALOG_FLAG_CHAR, pp_elect),
    AIRCRAFT_FIELD(DIALOG_FLAG, pitot, DIALOG_FLAG_CHAR, pp_pitot),
    AIRCRAFT_FIELD(DIALOG_CHOICE, airspeedIndicator, DIALOG_CHOICE_CHAR, pp_air),
    AIRCRAFT_FIELD(DIALOG_CHOICE, attitudeIndicator, DIALOG_CHOICE_CHAR, pp_attitude),
    AIRCRAFT_FIELD(DIALOG_CHOICE, altimeter, DIALOG_CHOICE_CHAR, pp_altim),
    AIRCRAFT_FIELD(DIALOG_CHOICE, headingIndicator, DIALOG_CHOICE_CHAR, pp_heading),
    AIRCRAFT_FIELD(DIALOG_CHOICE, turnCoordinator, DIALOG_CHOICE_CHAR, pp_turn_coord),
    AIRCRAFT_FIELD(DIALOG_CHOICE, verticalSpeedIndicator, DIALOG_CHOICE_CHAR, pp_vert_vel),
    AIRCRAFT_FIELD(DIALOG_CHOICE, compass, DIALOG_CHOICE_CHAR, pp_compass)
};

#define LITERS_PER_GALLON 3.785
#define KILOGRAMS_PER_LITER 0.11984 // Factor from pounds per gallon.
#define LEVEL_PER_PERCENT 83886.07 // TANK::level of a full tank is 0x7fffff.

// Original: MAIN.DLL 0x20934ae0
// FUNCTION: MAIN 0x20934ae0
static int ValidateAircraftDialog(AircraftSettingsDialog* dialog)
{
    int result;

    switch (dialog->change) {
    case FUEL_CHANGE_PERCENT:
        ApplyFuelPercent(dialog, dialog->changedTank);
        break;
    case FUEL_CHANGE_VOLUME:
        ApplyFuelVolume(dialog, dialog->changedTank);
        break;
    case FUEL_CHANGE_WEIGHT:
        ApplyFuelWeight(dialog, dialog->changedTank);
        break;
    }
    result = ImportTable.utilities.link->readDialogFields(g_aircraftFields, 63, dialog, 1);

    // Move errors of the calculated controls to the control that the user changed.
    switch (dialog->change) {
    case FUEL_CHANGE_PERCENT:
        if (dialog->volumes[dialog->changedTank].status || dialog->weights[dialog->changedTank].status)
            dialog->percents[dialog->changedTank].status = DIALOG_ERROR_INVALID;
        dialog->volumes[dialog->changedTank].status = 0;
        dialog->weights[dialog->changedTank].status = 0;
        break;
    case FUEL_CHANGE_VOLUME:
        if (dialog->percents[dialog->changedTank].status || dialog->weights[dialog->changedTank].status)
            dialog->volumes[dialog->changedTank].status = DIALOG_ERROR_INVALID;
        dialog->percents[dialog->changedTank].status = 0;
        dialog->weights[dialog->changedTank].status = 0;
        break;
    case FUEL_CHANGE_WEIGHT:
        if (dialog->volumes[dialog->changedTank].status || dialog->percents[dialog->changedTank].status)
            dialog->weights[dialog->changedTank].status = DIALOG_ERROR_INVALID;
        dialog->volumes[dialog->changedTank].status = 0;
        dialog->percents[dialog->changedTank].status = 0;
        break;
    }
    return result;
}

// Bits of GLOBAL::engine_control_select for all engines.
// Original: MAIN.DLL 0x20934c10
// FUNCTION: MAIN 0x20934c10
static int GetEngineMask(int engines)
{
    int mask = 0;

    while (engines > 0) {
        mask = mask * 2 | 1;
        --engines;
    }
    return mask;
}

// Original: MAIN.DLL 0x20934c30
// FUNCTION: MAIN 0x20934c30
static int TransferAllEngines(int control, AircraftSettingsDialog* dialog, int action)
{
    switch (action) {
    case DIALOG_FIELD_SHOW:
        if (ImportTable.global.state->engine_control_select == GetEngineMask(ImportTable.global.state->number_of_engines))
            g_aircraftSettingsDialog.allEnginesSelected.value = 1;
        break;
    case DIALOG_FIELD_STORE:
        if (g_aircraftSettingsDialog.allEnginesSelected.value == 1)
            ImportTable.global.state->engine_control_select = GetEngineMask(ImportTable.global.state->number_of_engines);
        break;
    }
    return 0;
}

// Original: MAIN.DLL 0x20934ca0
// FUNCTION: MAIN 0x20934ca0
static TANK* GetFuelTank(int tank)
{
    switch (tank) {
    case TANK_LEFT_AUX:
        return &ImportTable.global.state->fuel_tanks.left_aux;
    case TANK_LEFT_MAIN:
        return &ImportTable.global.state->fuel_tanks.left_main;
    case TANK_CENTER:
        return &ImportTable.global.state->fuel_tanks.center;
    case TANK_RIGHT_MAIN:
        return &ImportTable.global.state->fuel_tanks.right_main;
    case TANK_RIGHT_AUX:
        return &ImportTable.global.state->fuel_tanks.right_aux;
    }
    return 0;
}

static int TransferFuelPercent(int tank, AircraftSettingsDialog* dialog, int action);

// Original: MAIN.DLL 0x20934d10
// FUNCTION: MAIN 0x20934d10
static int TransferLeftAuxPercent(int control, AircraftSettingsDialog* dialog, int action)
{
    return TransferFuelPercent(TANK_LEFT_AUX, dialog, action);
}

// Shows a tank in all units and stores the percentage as its level.
// Original: MAIN.DLL 0x20934d30
// FUNCTION: MAIN 0x20934d30
static int TransferFuelPercent(int tank, AircraftSettingsDialog* dialog, int action)
{
    unsigned char percent;
    unsigned short volume;
    unsigned long weight;
    unsigned short capacity;
    int result = 0;
    TANK* fuel;
    double density;

    fuel = GetFuelTank(tank);
    if (!fuel)
        return 1;
    density = ImportTable.global.state->fuel_wgt_per_gal / 256.0;
    if (ImportTable.global.state->units_of_measure != UNITS_ENGLISH)
        density *= KILOGRAMS_PER_LITER;

    switch (action) {
        double level;
        double total;
        double contents;

    case DIALOG_FIELD_SHOW: {
        total = fuel->capacity;
        if (total == 0.0) {
            percent = 0;
            volume = 0;
            weight = 0;
            capacity = 0;
            ImportTable.numeric.link->formatValue(&percent, FORMAT_TRIMMED + FORMAT_BYTE, g_aircraftSettingsDialog.percents[tank].text);
            ImportTable.numeric.link->formatValue(&volume, FORMAT_TRIMMED + FORMAT_WORD, g_aircraftSettingsDialog.volumes[tank].text);
            ImportTable.numeric.link->formatValue(&weight, FORMAT_TRIMMED + FORMAT_LONG, g_aircraftSettingsDialog.weights[tank].text);
            ImportTable.numeric.link->formatValue(&capacity, FORMAT_TRIMMED + FORMAT_WORD, g_aircraftSettingsDialog.capacities[tank]);
            return 0;
        }
        level = fuel->level / LEVEL_PER_PERCENT;
        level += 0.5;
        if (level > 100.0)
            level = 100.0;
        g_fuelPercents[tank] = level;
        if (ImportTable.global.state->units_of_measure != UNITS_ENGLISH)
            total *= LITERS_PER_GALLON;
        contents = total * level * 0.01;
        percent = (unsigned char)level;
        weight = (unsigned long)(contents * density);
        capacity = (unsigned short)total;
        volume = (unsigned short)contents;
        if (volume > capacity)
            volume = capacity;
        ImportTable.numeric.link->formatValue(&percent, FORMAT_TRIMMED + FORMAT_BYTE, g_aircraftSettingsDialog.percents[tank].text);
        ImportTable.numeric.link->formatValue(&volume, FORMAT_TRIMMED + FORMAT_WORD, g_aircraftSettingsDialog.volumes[tank].text);
        ImportTable.numeric.link->formatValue(&weight, FORMAT_TRIMMED + FORMAT_LONG, g_aircraftSettingsDialog.weights[tank].text);
        ImportTable.numeric.link->formatValue(&capacity, FORMAT_TRIMMED + FORMAT_WORD, g_aircraftSettingsDialog.capacities[tank]);
        break;
    }
    case DIALOG_FIELD_STORE:
        if (fuel->capacity) {
            int error = ImportTable.numeric.link->parseValue(g_aircraftSettingsDialog.percents[tank].text, FORMAT_BYTE, &percent);
            if (percent > 100)
                percent = 100;
            fuel->level = (unsigned long)(percent * LEVEL_PER_PERCENT);
            if (error)
                result = 1;
        }
        break;
    case DIALOG_FIELD_CHECK:
        dialog->percents[tank].status = ImportTable.numeric.link->parseValue(dialog->percents[tank].text, FORMAT_BYTE, &percent);
        if (dialog->percents[tank].status)
            result = dialog->percents[tank].status;
        break;
    }
    return result;
}

// Original: MAIN.DLL 0x20935000
// FUNCTION: MAIN 0x20935000
static int TransferLeftMainPercent(int control, AircraftSettingsDialog* dialog, int action)
{
    return TransferFuelPercent(TANK_LEFT_MAIN, dialog, action);
}

// Original: MAIN.DLL 0x20935020
// FUNCTION: MAIN 0x20935020
static int TransferCenterPercent(int control, AircraftSettingsDialog* dialog, int action)
{
    return TransferFuelPercent(TANK_CENTER, dialog, action);
}

// Original: MAIN.DLL 0x20935040
// FUNCTION: MAIN 0x20935040
static int TransferRightMainPercent(int control, AircraftSettingsDialog* dialog, int action)
{
    return TransferFuelPercent(TANK_RIGHT_MAIN, dialog, action);
}

// Original: MAIN.DLL 0x20935060
// FUNCTION: MAIN 0x20935060
static int TransferRightAuxPercent(int control, AircraftSettingsDialog* dialog, int action)
{
    return TransferFuelPercent(TANK_RIGHT_AUX, dialog, action);
}

// Original: MAIN.DLL 0x20935080
// FUNCTION: MAIN 0x20935080
static void UpdateVolumeMaximum(int tank, AircraftSettingsDialog* dialog, TANK* fuel)
{
    double capacity = fuel->capacity;
    unsigned short volume;

    if (capacity == 0.0) {
        ImportTable.api.link->string_copy(g_fuelVolumeMaximums[tank], "0");
        return;
    }
    if (ImportTable.global.state->units_of_measure != UNITS_ENGLISH)
        capacity *= LITERS_PER_GALLON;
    volume = (unsigned short)capacity;
    ImportTable.numeric.link->formatValue(&volume, FORMAT_TRIMMED + FORMAT_WORD, g_fuelVolumeMaximums[tank]);
}

static int TransferFuelVolume(int tank, AircraftSettingsDialog* dialog, int action);

// Original: MAIN.DLL 0x20935110
// FUNCTION: MAIN 0x20935110
static int TransferLeftAuxVolume(int control, AircraftSettingsDialog* dialog, int action)
{
    return TransferFuelVolume(TANK_LEFT_AUX, dialog, action);
}

// Original: MAIN.DLL 0x20935130
// FUNCTION: MAIN 0x20935130
static int TransferFuelVolume(int tank, AircraftSettingsDialog* dialog, int action)
{
    unsigned short volume;
    int result = 0;
    TANK* fuel;

    fuel = GetFuelTank(tank);
    if (!fuel)
        return 1;

    switch (action) {
    case DIALOG_FIELD_SHOW: // Done by TransferFuelPercent.
        break;
    case DIALOG_FIELD_CHECK:
        result = 0;
        dialog->volumes[tank].status = 0;
        if (fuel->capacity) {
            double capacity = fuel->capacity;
            unsigned short maximum;
            if (ImportTable.global.state->units_of_measure != UNITS_ENGLISH)
                capacity *= LITERS_PER_GALLON;
            maximum = (unsigned short)capacity;
            UpdateVolumeMaximum(tank, dialog, fuel);
            dialog->volumes[tank].status = ImportTable.numeric.link->parseValue(dialog->volumes[tank].text, FORMAT_WORD, &volume);
            if (dialog->volumes[tank].status) {
                result = dialog->volumes[tank].status;
            } else if (volume > maximum) {
                result = DIALOG_ERROR_ABOVE_RANGE;
                dialog->volumes[tank].status = DIALOG_ERROR_ABOVE_RANGE;
            }
        }
        break;
    }
    return result;
}

// Original: MAIN.DLL 0x20935220
// FUNCTION: MAIN 0x20935220
static int TransferLeftMainVolume(int control, AircraftSettingsDialog* dialog, int action)
{
    return TransferFuelVolume(TANK_LEFT_MAIN, dialog, action);
}

// Original: MAIN.DLL 0x20935240
// FUNCTION: MAIN 0x20935240
static int TransferCenterVolume(int control, AircraftSettingsDialog* dialog, int action)
{
    return TransferFuelVolume(TANK_CENTER, dialog, action);
}

// Original: MAIN.DLL 0x20935260
// FUNCTION: MAIN 0x20935260
static int TransferRightMainVolume(int control, AircraftSettingsDialog* dialog, int action)
{
    return TransferFuelVolume(TANK_RIGHT_MAIN, dialog, action);
}

// Original: MAIN.DLL 0x20935280
// FUNCTION: MAIN 0x20935280
static int TransferRightAuxVolume(int control, AircraftSettingsDialog* dialog, int action)
{
    return TransferFuelVolume(TANK_RIGHT_AUX, dialog, action);
}

// Original: MAIN.DLL 0x209352a0
// FUNCTION: MAIN 0x209352a0
static unsigned long UpdateWeightMaximum(int tank, AircraftSettingsDialog* dialog, TANK* fuel)
{
    double capacity = fuel->capacity;
    double density;
    unsigned long weight;

    if (capacity == 0.0) {
        ImportTable.api.link->string_copy(g_fuelWeightMaximums[tank], "0");
        return 0;
    }
    if (ImportTable.global.state->units_of_measure != UNITS_ENGLISH)
        capacity *= LITERS_PER_GALLON;
    density = ImportTable.global.state->fuel_wgt_per_gal / 256.0;
    if (ImportTable.global.state->units_of_measure != UNITS_ENGLISH)
        density *= KILOGRAMS_PER_LITER;
    weight = (unsigned long)(density * capacity);
    ImportTable.numeric.link->formatValue(&weight, FORMAT_TRIMMED + FORMAT_LONG, g_fuelWeightMaximums[tank]);
    return weight;
}

static int TransferFuelWeight(int tank, AircraftSettingsDialog* dialog, int action);

// Original: MAIN.DLL 0x20935360
// FUNCTION: MAIN 0x20935360
static int TransferLeftAuxWeight(int control, AircraftSettingsDialog* dialog, int action)
{
    return TransferFuelWeight(TANK_LEFT_AUX, dialog, action);
}

// Original: MAIN.DLL 0x20935380
// FUNCTION: MAIN 0x20935380
static int TransferFuelWeight(int tank, AircraftSettingsDialog* dialog, int action)
{
    unsigned long weight;
    int result = 0;
    TANK* fuel;

    fuel = GetFuelTank(tank);
    if (!fuel)
        return 1;

    switch (action) {
    case DIALOG_FIELD_SHOW: // Done by TransferFuelPercent.
        break;
    case DIALOG_FIELD_CHECK:
        result = 0;
        dialog->weights[tank].status = 0;
        if (fuel->capacity) {
            double capacity = fuel->capacity;
            double density;
            unsigned long maximum;
            if (ImportTable.global.state->units_of_measure != UNITS_ENGLISH)
                capacity *= LITERS_PER_GALLON;
            density = ImportTable.global.state->fuel_wgt_per_gal / 256.0;
            if (ImportTable.global.state->units_of_measure != UNITS_ENGLISH)
                density *= KILOGRAMS_PER_LITER;
            maximum = UpdateWeightMaximum(tank, dialog, fuel);
            dialog->weights[tank].status = ImportTable.numeric.link->parseValue(dialog->weights[tank].text, FORMAT_LONG, &weight);
            if (dialog->weights[tank].status) {
                result = dialog->weights[tank].status;
            } else {
                double percent = weight / density * 100.0 / capacity;
                if (percent > 101.0)
                    percent = 101.0;
                if ((unsigned char)percent > 100 || weight > maximum) {
                    result = DIALOG_ERROR_ABOVE_RANGE;
                    dialog->weights[tank].status = DIALOG_ERROR_ABOVE_RANGE;
                }
            }
        }
        break;
    }
    return result;
}

// Original: MAIN.DLL 0x209354d0
// FUNCTION: MAIN 0x209354d0
static int TransferLeftMainWeight(int control, AircraftSettingsDialog* dialog, int action)
{
    return TransferFuelWeight(TANK_LEFT_MAIN, dialog, action);
}

// Original: MAIN.DLL 0x209354f0
// FUNCTION: MAIN 0x209354f0
static int TransferCenterWeight(int control, AircraftSettingsDialog* dialog, int action)
{
    return TransferFuelWeight(TANK_CENTER, dialog, action);
}

// Original: MAIN.DLL 0x20935510
// FUNCTION: MAIN 0x20935510
static int TransferRightMainWeight(int control, AircraftSettingsDialog* dialog, int action)
{
    return TransferFuelWeight(TANK_RIGHT_MAIN, dialog, action);
}

// Original: MAIN.DLL 0x20935530
// FUNCTION: MAIN 0x20935530
static int TransferRightAuxWeight(int control, AircraftSettingsDialog* dialog, int action)
{
    return TransferFuelWeight(TANK_RIGHT_AUX, dialog, action);
}

// Original: MAIN.DLL 0x20935550
// FUNCTION: MAIN 0x20935550
static int ConvertAltimeterToMillibars(AircraftSettingsDialog* dialog)
{
    unsigned short pressure;

    ImportTable.numeric.link->parseValue(dialog->altimeterInches.text, FORMAT_INCHES, &pressure);
    ImportTable.numeric.link->formatValue(&pressure, FORMAT_TRIMMED + FORMAT_MILLIBARS, dialog->altimeterMillibars.text);
    return 0;
}

// Original: MAIN.DLL 0x20935590
// FUNCTION: MAIN 0x20935590
static int ConvertAltimeterToInches(AircraftSettingsDialog* dialog)
{
    unsigned short pressure;

    ImportTable.numeric.link->parseValue(dialog->altimeterMillibars.text, FORMAT_MILLIBARS, &pressure);
    ImportTable.numeric.link->formatValue(&pressure, FORMAT_TRIMMED + FORMAT_INCHES, dialog->altimeterInches.text);
    return 0;
}

// Shows a percentage of the tank capacity in all units except for the changed one.
// Original: MAIN.DLL 0x209355d0
// FUNCTION: MAIN 0x209355d0
static int ShowFuel(double percent, int change, AircraftSettingsDialog* dialog, int tank)
{
    unsigned short capacity;
    unsigned char level;
    unsigned short volume;
    unsigned long weight;
    double density;
    double total;
    double contents;

    if (ImportTable.numeric.link->parseValue(dialog->capacities[tank], FORMAT_WORD, &capacity))
        return 1;
    density = ImportTable.global.state->fuel_wgt_per_gal / 256.0;
    if (ImportTable.global.state->units_of_measure != UNITS_ENGLISH)
        density *= KILOGRAMS_PER_LITER;
    total = capacity;
    if (percent > 200.0)
        percent = 200.0;
    if (capacity == 0) {
        percent = 0.0;
        contents = 0.0;
    } else {
        contents = total * percent * 0.01;
    }
    level = (unsigned char)percent;
    volume = (unsigned short)contents;
    weight = (unsigned long)(contents * density);
    ImportTable.numeric.link->formatValue(&level, FORMAT_TRIMMED + FORMAT_BYTE, dialog->percents[tank].text);
    if (change != FUEL_CHANGE_VOLUME)
        ImportTable.numeric.link->formatValue(&volume, FORMAT_TRIMMED + FORMAT_WORD, dialog->volumes[tank].text);
    if (change != FUEL_CHANGE_WEIGHT)
        ImportTable.numeric.link->formatValue(&weight, FORMAT_TRIMMED + FORMAT_LONG, dialog->weights[tank].text);
    return 0;
}

// Original: MAIN.DLL 0x20935710
// FUNCTION: MAIN 0x20935710
static int ApplyFuelPercent(AircraftSettingsDialog* dialog, int tank)
{
    unsigned char percent;

    if (ImportTable.numeric.link->parseValue(dialog->percents[tank].text, FORMAT_BYTE, &percent))
        return 1;
    return ShowFuel(percent, FUEL_CHANGE_PERCENT, dialog, tank);
}

// Original: MAIN.DLL 0x20935770
// FUNCTION: MAIN 0x20935770
static int ApplyFuelVolume(AircraftSettingsDialog* dialog, int tank)
{
    unsigned short capacity;
    unsigned short volume;
    unsigned long weight;
    double density;
    double total;
    double contents;
    double percent;
    double contentsWeight;

    if (ImportTable.numeric.link->parseValue(dialog->capacities[tank], FORMAT_WORD, &capacity))
        return 1;
    if (ImportTable.numeric.link->parseValue(dialog->volumes[tank].text, FORMAT_WORD, &volume))
        return 1;
    density = ImportTable.global.state->fuel_wgt_per_gal / 256.0;
    if (ImportTable.global.state->units_of_measure != UNITS_ENGLISH)
        density *= KILOGRAMS_PER_LITER;
    total = capacity;
    if (capacity == 0) {
        contents = 0.0;
        percent = 0.0;
    } else {
        contents = volume;
        percent = contents * 100.0 / total;
    }
    contentsWeight = contents * density;
    if (percent > 200.0)
        percent = 200.0;
    weight = (unsigned long)contentsWeight;
    ImportTable.numeric.link->formatValue(&weight, FORMAT_TRIMMED + FORMAT_LONG, dialog->weights[tank].text);
    return ShowFuel(percent, FUEL_CHANGE_VOLUME, dialog, tank);
}

// Original: MAIN.DLL 0x209358c0
// FUNCTION: MAIN 0x209358c0
static int ApplyFuelWeight(AircraftSettingsDialog* dialog, int tank)
{
    unsigned short capacity;
    unsigned long weight;
    unsigned short volume;
    double density;
    double total;
    double contents;
    double percent;

    if (ImportTable.numeric.link->parseValue(dialog->capacities[tank], FORMAT_WORD, &capacity))
        return 1;
    if (ImportTable.numeric.link->parseValue(dialog->weights[tank].text, FORMAT_LONG, &weight))
        return 1;
    density = ImportTable.global.state->fuel_wgt_per_gal / 256.0;
    if (ImportTable.global.state->units_of_measure != UNITS_ENGLISH)
        density *= KILOGRAMS_PER_LITER;
    total = capacity;
    if (capacity == 0) {
        contents = 0.0;
        percent = 0.0;
    } else {
        contents = (weight + 0.5) / density;
        percent = contents * 100.0 / total;
    }
    if (percent > 200.0)
        percent = 200.0;
    volume = (unsigned short)contents;
    ImportTable.numeric.link->formatValue(&volume, FORMAT_TRIMMED + FORMAT_WORD, dialog->volumes[tank].text);
    return ShowFuel(percent, FUEL_CHANGE_WEIGHT, dialog, tank);
}
