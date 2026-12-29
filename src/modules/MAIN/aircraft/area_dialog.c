#include "aircraft/number_formats.h"
#include "module/dialogs.h"
#include "module/functions.h"

// Weather areas in the order of WEATHER_AREA_ENUM: global, local 1, local 2.
enum { AREA_COUNT = 3 };

// Controls of one weather area.
typedef struct AreaControls {
    int active;
    DialogEdit name;
    DialogEdit beginLatitude;
    DialogEdit beginLongitude;
    DialogEdit endLatitude;
    DialogEdit endLongitude;
    DialogEdit width;
    DialogEdit transition;
    DialogEdit course;
    DialogEdit speed;
    DialogValue autoClouds;
    DialogValue autoWinds;
} AreaControls;
typedef char CheckAreaControls[sizeof(AreaControls) == 0xc8 ? 1 : -1];

// Dialog 0x1305 of WORLD.DLL, which calls add, remove and copy for its buttons.
typedef struct AreaDialog AreaDialog;
struct AreaDialog {
    int result;
    int (*validate)(AreaDialog* dialog);
    int unknown08;
    unsigned selected;
    unsigned count;
    AreaControls* areas;
    int canAdd;
    int canRemove;
    int (*add)(AreaDialog* dialog);
    int (*remove)(AreaDialog* dialog);
    int (*copy)(AreaDialog* dialog);
};
typedef char CheckAreaDialog[sizeof(AreaDialog) == 0x2c ? 1 : -1];

// Dialog 0x13050001 of WORLD.DLL. It selects what to copy between two areas.
typedef struct AreaCopyDialog {
    int result;
    int (*validate)(void* dialog);
    unsigned selected;
    unsigned count;
    AreaControls* areas;
    int unknown14[2];
    int source;
    int destination;
    DialogValue everything;
    DialogValue clouds;
    DialogValue winds;
    DialogValue temperature;
    DialogValue pressure;
    DialogValue visibility;
} AreaCopyDialog;
typedef char CheckAreaCopyDialog[sizeof(AreaCopyDialog) == 0x54 ? 1 : -1];

// Edited position and movement of an area, with the types of LOCAL_AREA_DESCRIPT.
typedef struct AreaPosition {
    SIF48 beginLatitude;
    ANGL48 beginLongitude;
    SIF48 endLatitude;
    ANGL48 endLongitude;
    unsigned long width;
    unsigned long transition;
    unsigned short speed;
} AreaPosition;
typedef char CheckAreaPosition[sizeof(AreaPosition) == 0x2c ? 1 : -1];

// Weather of an area, copied together with its controls.
typedef struct AreaWeather {
    CLOUDS_DEF clouds;
    CLOUDS51_DEF cloudDetails;
    TEMP_PRES_DEF temperature;
    VISIBDEF visibility;
    WINDS_DEF winds;
} AreaWeather;
typedef char CheckAreaWeather[sizeof(AreaWeather) == 0x72 ? 1 : -1];

// Lower and upper limit of numbers that NUMERIC.DLL parses.
typedef struct WordLimits {
    unsigned short minimum;
    unsigned short maximum;
} WordLimits;

static int ValidateAreaDialog(AreaDialog* dialog);
static int AddArea(AreaDialog* dialog);
static int RemoveArea(AreaDialog* dialog);
static int CopyArea(AreaDialog* dialog);

// GLOBAL: MAIN 0x20951fa8
AreaPosition g_areaPositions[AREA_COUNT];
// GLOBAL: MAIN 0x20952030
static int g_areaActive[AREA_COUNT] = { 0 };
// GLOBAL: MAIN 0x20952040
static AreaWeather g_areaWeather[AREA_COUNT] = { 0 };
// GLOBAL: MAIN 0x20952198
static char g_areaNames[AREA_COUNT][30] = { 0 };
// GLOBAL: MAIN 0x209521f4
static unsigned short g_globalAreaCourse = 0;

// GLOBAL: MAIN 0x20956600
char g_areaNameTexts[AREA_COUNT][30];
// GLOBAL: MAIN 0x20956660
char g_areaBeginLongitudeTexts[AREA_COUNT][21];
// GLOBAL: MAIN 0x209566a0
char g_areaTransitionTexts[AREA_COUNT][21];
// GLOBAL: MAIN 0x209566e0
char g_areaEndLongitudeTexts[AREA_COUNT][21];
// GLOBAL: MAIN 0x20956720
char g_areaWidthTexts[AREA_COUNT][21];
// GLOBAL: MAIN 0x20956760
char g_areaEndLatitudeTexts[AREA_COUNT][21];
// GLOBAL: MAIN 0x209567a0
char g_areaSpeedTexts[AREA_COUNT][21];
// GLOBAL: MAIN 0x209567e0
char g_areaCourseTexts[AREA_COUNT][21];
// GLOBAL: MAIN 0x20956820
char g_areaBeginLatitudeTexts[AREA_COUNT][21];

#define AREA_CONTROLS(active, area) { \
        active, \
        { 0, g_areaNameTexts[area], 29 }, \
        { 0, g_areaBeginLatitudeTexts[area], 20 }, \
        { 0, g_areaBeginLongitudeTexts[area], 20 }, \
        { 0, g_areaEndLatitudeTexts[area], 20 }, \
        { 0, g_areaEndLongitudeTexts[area], 20 }, \
        { 0, g_areaWidthTexts[area], 20, "0", "2000" }, \
        { 0, g_areaTransitionTexts[area], 20, "0", "99" }, \
        { 0, g_areaCourseTexts[area], 20 }, \
        { 0, g_areaSpeedTexts[area], 20, "0", "99" } \
    }

// GLOBAL: MAIN 0x2094c408
AreaControls g_areaControls[AREA_COUNT] = {
    AREA_CONTROLS(0, GLOBAL_WEATHER),
    AREA_CONTROLS(1, LOCAL1_WEATHER),
    AREA_CONTROLS(1, LOCAL2_WEATHER)
};

// No code or data outside of this file refers to this block.
// GLOBAL: MAIN 0x2094c660
AreaDialog g_areaDialog = {
    0, ValidateAreaDialog, 0, 0, 0, g_areaControls, 1, 1, AddArea, RemoveArea, CopyArea
};

// GLOBAL: MAIN 0x2094c690
AreaCopyDialog g_areaCopyDialog = {
    0, AcceptDialog, 0, 1, g_areaControls, { 0, 0 }, GLOBAL_WEATHER, LOCAL1_WEATHER
};

// GLOBAL: MAIN 0x2094c6e8
DialogField g_selectedAreaField = {
    DIALOG_INT, offsetof(AreaDialog, selected), DIALOG_CHOICE_INT, (void*)offsetof(GLOBAL, wea_indx), 1
};

#define AREA_POSITION_FIELDS(area) \
    { DIALOG_EDIT, offsetof(AreaControls, beginLatitude), DIALOG_NUMBER + FORMAT_LATITUDE, &g_areaPositions[area].beginLatitude }, \
    { DIALOG_EDIT, offsetof(AreaControls, beginLongitude), DIALOG_NUMBER + FORMAT_LONGITUDE, &g_areaPositions[area].beginLongitude }, \
    { DIALOG_EDIT, offsetof(AreaControls, endLatitude), DIALOG_NUMBER + FORMAT_LATITUDE, &g_areaPositions[area].endLatitude }, \
    { DIALOG_EDIT, offsetof(AreaControls, endLongitude), DIALOG_NUMBER + FORMAT_LONGITUDE, &g_areaPositions[area].endLongitude }, \
    { DIALOG_EDIT, offsetof(AreaControls, width), DIALOG_NUMBER + FORMAT_DISTANCE, &g_areaPositions[area].width }, \
    { DIALOG_EDIT, offsetof(AreaControls, transition), DIALOG_NUMBER + FORMAT_SPEED, &g_areaPositions[area].transition }, \
    { DIALOG_EDIT, offsetof(AreaControls, speed), DIALOG_NUMBER + FORMAT_SPEED, &g_areaPositions[area].speed }

// The two tables of the global area are not used.
// GLOBAL: MAIN 0x2094c700
DialogField g_globalAreaFields[] = {
    { DIALOG_EDIT, offsetof(AreaControls, name), DIALOG_EDIT_TEXT, g_areaNames[GLOBAL_WEATHER] },
    { DIALOG_EDIT, offsetof(AreaControls, course), DIALOG_NUMBER + FORMAT_ANGLE, &g_globalAreaCourse },
    { DIALOG_FLAG, offsetof(AreaControls, autoClouds), DIALOG_FLAG_CHAR, (void*)offsetof(GLOBAL, global_auto_clouds), 1 },
    { DIALOG_FLAG, offsetof(AreaControls, autoWinds), DIALOG_FLAG_CHAR, (void*)offsetof(GLOBAL, global_auto_winds), 1 }
};
// GLOBAL: MAIN 0x2094c750
DialogField g_globalPositionFields[] = { AREA_POSITION_FIELDS(GLOBAL_WEATHER) };

// GLOBAL: MAIN 0x2094c7e0
DialogField g_local1AreaFields[] = {
    { DIALOG_EDIT, offsetof(AreaControls, name), DIALOG_EDIT_TEXT, (void*)offsetof(GLOBAL, local1_area_def.local_name), 1 },
    { DIALOG_EDIT, offsetof(AreaControls, course), DIALOG_NUMBER + FORMAT_ANGLE, (void*)offsetof(GLOBAL, local1_area_def.local_course), 1 },
    { DIALOG_FLAG, offsetof(AreaControls, autoClouds), DIALOG_FLAG_SHORT, (void*)offsetof(GLOBAL, local1_area_def.local_auto_clouds), 1 },
    { DIALOG_FLAG, offsetof(AreaControls, autoWinds), DIALOG_FLAG_SHORT, (void*)offsetof(GLOBAL, local1_area_def.local_auto_winds), 1 }
};
// GLOBAL: MAIN 0x2094c830
DialogField g_local1PositionFields[] = { AREA_POSITION_FIELDS(LOCAL1_WEATHER) };

// GLOBAL: MAIN 0x2094c8c0
DialogField g_local2AreaFields[] = {
    { DIALOG_EDIT, offsetof(AreaControls, name), DIALOG_EDIT_TEXT, (void*)offsetof(GLOBAL, local2_area_def.local_name), 1 },
    { DIALOG_EDIT, offsetof(AreaControls, course), DIALOG_NUMBER + FORMAT_ANGLE, (void*)offsetof(GLOBAL, local2_area_def.local_course), 1 },
    { DIALOG_FLAG, offsetof(AreaControls, autoClouds), DIALOG_FLAG_SHORT, (void*)offsetof(GLOBAL, local2_area_def.local_auto_clouds), 1 },
    { DIALOG_FLAG, offsetof(AreaControls, autoWinds), DIALOG_FLAG_SHORT, (void*)offsetof(GLOBAL, local2_area_def.local_auto_winds), 1 }
};
// GLOBAL: MAIN 0x2094c910
DialogField g_local2PositionFields[] = { AREA_POSITION_FIELDS(LOCAL2_WEATHER) };

// GLOBAL: MAIN 0x2094c99c
WordLimits g_areaWidthLimits = { 0, 2000 };
// GLOBAL: MAIN 0x2094c9a0
WordLimits g_areaTransitionLimits = { 0, 99 };
// GLOBAL: MAIN 0x2094c9a4
WordLimits g_areaSpeedLimits = { 0, 99 };

static void CopyEdit(DialogEdit* destination, const DialogEdit* source);
static void CopyValue(DialogValue* destination, const DialogValue* source);

// Original: MAIN.DLL 0x20935a40
// FUNCTION: MAIN 0x20935a40
static void CopyAreaControls(AreaControls* destination, const AreaControls* source, int withName)
{
    destination->active = 1;
    if (withName)
        CopyEdit(&destination->name, &source->name);
    CopyEdit(&destination->beginLatitude, &source->beginLatitude);
    CopyEdit(&destination->beginLongitude, &source->beginLongitude);
    CopyEdit(&destination->endLatitude, &source->endLatitude);
    CopyEdit(&destination->endLongitude, &source->endLongitude);
    CopyEdit(&destination->width, &source->width);
    CopyEdit(&destination->transition, &source->transition);
    CopyEdit(&destination->course, &source->course);
    CopyEdit(&destination->speed, &source->speed);
    CopyValue(&destination->autoClouds, &source->autoClouds);
    CopyValue(&destination->autoWinds, &source->autoWinds);
}

// Original: MAIN.DLL 0x20935b10
// FUNCTION: MAIN 0x20935b10
static void CopyEdit(DialogEdit* destination, const DialogEdit* source)
{
    ImportTable.api.link->memory_copy(destination->text, source->text, destination->size);
    destination->status = source->status;
}

// Original: MAIN.DLL 0x20935b40
// FUNCTION: MAIN 0x20935b40
static void CopyValue(DialogValue* destination, const DialogValue* source)
{
    destination->value = source->value;
    destination->status = source->status;
}

static int CheckAreaWidth(DialogEdit* edit);
static int CheckAreaTransition(DialogEdit* edit);
static int CheckAreaSpeed(DialogEdit* edit);

// Original: MAIN.DLL 0x20935b60
// FUNCTION: MAIN 0x20935b60
static int ValidateAreaDialog(AreaDialog* dialog)
{
    int errors[5];

    errors[0] = ImportTable.utilities.link->readDialogFields(&g_selectedAreaField, 1, dialog, 1);
    errors[1] = ImportTable.utilities.link->readDialogFields(g_local1AreaFields, 4, &dialog->areas[LOCAL1_WEATHER], 1);
    errors[2] = ImportTable.utilities.link->readDialogFields(g_local1PositionFields, 7, &dialog->areas[LOCAL1_WEATHER], 1);
    errors[3] = ImportTable.utilities.link->readDialogFields(g_local2AreaFields, 4, &dialog->areas[LOCAL2_WEATHER], 1);
    errors[4] = ImportTable.utilities.link->readDialogFields(g_local2PositionFields, 7, &dialog->areas[LOCAL2_WEATHER], 1);
    if (errors[0] || errors[1] || errors[2] || errors[3] || errors[4])
        errors[0] = 1;
    if (CheckAreaWidth(&dialog->areas[GLOBAL_WEATHER].width))
        errors[0] = 1;
    if (CheckAreaWidth(&dialog->areas[LOCAL1_WEATHER].width))
        errors[0] = 1;
    if (CheckAreaWidth(&dialog->areas[LOCAL2_WEATHER].width))
        errors[0] = 1;
    if (CheckAreaTransition(&dialog->areas[GLOBAL_WEATHER].transition))
        errors[0] = 1;
    if (CheckAreaTransition(&dialog->areas[LOCAL1_WEATHER].transition))
        errors[0] = 1;
    if (CheckAreaTransition(&dialog->areas[LOCAL2_WEATHER].transition))
        errors[0] = 1;
    if (CheckAreaSpeed(&dialog->areas[GLOBAL_WEATHER].speed))
        errors[0] = 1;
    if (CheckAreaSpeed(&dialog->areas[LOCAL1_WEATHER].speed))
        errors[0] = 1;
    if (CheckAreaSpeed(&dialog->areas[LOCAL2_WEATHER].speed))
        errors[0] = 1;
    return errors[0];
}

// Original: MAIN.DLL 0x20935cf0
// FUNCTION: MAIN 0x20935cf0
static int CheckAreaWidth(DialogEdit* edit)
{
    unsigned short value;

    return edit->status = ImportTable.numeric.link->parseValueInRange(edit->text, FORMAT_WORD, &value, &g_areaWidthLimits);
}

// Original: MAIN.DLL 0x20935d20
// FUNCTION: MAIN 0x20935d20
static int CheckAreaTransition(DialogEdit* edit)
{
    unsigned short value;

    return edit->status = ImportTable.numeric.link->parseValueInRange(edit->text, FORMAT_WORD, &value, &g_areaTransitionLimits);
}

// Original: MAIN.DLL 0x20935d50
// FUNCTION: MAIN 0x20935d50
static int CheckAreaSpeed(DialogEdit* edit)
{
    unsigned short value;

    return edit->status = ImportTable.numeric.link->parseValueInRange(edit->text, FORMAT_WORD, &value, &g_areaSpeedLimits);
}

// Original: MAIN.DLL 0x20935d80
// FUNCTION: MAIN 0x20935d80
static int AddArea(AreaDialog* dialog)
{
    if (dialog->count >= AREA_COUNT)
        return -1;
    dialog->selected = dialog->count;
    ++dialog->count;
    dialog->canAdd = dialog->count < AREA_COUNT;
    dialog->canRemove = dialog->count > 1;
    g_areaActive[dialog->selected] = 1;
    return 0;
}

// Removes a local area after confirmation. The global area always remains.
// Original: MAIN.DLL 0x20935dd0
// FUNCTION: MAIN 0x20935dd0
static int RemoveArea(AreaDialog* dialog)
{
    if (dialog->selected != GLOBAL_WEATHER) {
        if (dialog->selected >= AREA_COUNT)
            return -1;
        if (ImportTable.utilities.link->message(0xc0, 1, (const char*)0xf511, 0, 0, 0, 0, 0) == 0x40) {
            if (dialog->selected == LOCAL1_WEATHER && dialog->count == AREA_COUNT) {
                CopyAreaControls(&dialog->areas[LOCAL1_WEATHER], &dialog->areas[LOCAL2_WEATHER], 1);
                g_areaActive[LOCAL2_WEATHER] = 0;
                ImportTable.api.link->memory_copy(&g_areaWeather[LOCAL1_WEATHER], &g_areaWeather[LOCAL2_WEATHER], sizeof(AreaWeather));
            } else {
                g_areaActive[dialog->selected] = 0;
                ImportTable.api.link->memory_set(&g_areaWeather[dialog->selected], 0, sizeof(AreaWeather));
            }
            --dialog->count;
            dialog->selected = dialog->count - 1;
            dialog->canAdd = dialog->count < AREA_COUNT;
            dialog->canRemove = dialog->count > 1;
        }
    }
    return 0;
}

static int InitializeAreaCopyDialog(void);
static int StoreAreaCopyDialog(void);

// Original: MAIN.DLL 0x20935ec0
// FUNCTION: MAIN 0x20935ec0
static int CopyArea(AreaDialog* dialog)
{
    int result = InitializeAreaCopyDialog();
    if (!result) {
        result = ImportTable.api.link->dialog_show(0x13050001, &g_areaCopyDialog);
        if (!result && g_areaCopyDialog.result == 1)
            result = StoreAreaCopyDialog();
    }
    return result;
}

// Original: MAIN.DLL 0x20935f00
// FUNCTION: MAIN 0x20935f00
static int InitializeAreaCopyDialog(void)
{
    g_areaCopyDialog.result = 0;
    g_areaCopyDialog.selected = g_areaDialog.selected;
    g_areaCopyDialog.count = g_areaDialog.count;
    return 0;
}

// Original: MAIN.DLL 0x20935f30
// FUNCTION: MAIN 0x20935f30
static int StoreAreaCopyDialog(void)
{
    if (g_areaCopyDialog.result == 1) {
        int source = g_areaCopyDialog.source;
        int destination = g_areaCopyDialog.destination;
        if (g_areaCopyDialog.everything.value == 1) {
            if (g_areaCopyDialog.destination != GLOBAL_WEATHER)
                CopyAreaControls(&g_areaControls[destination], &g_areaControls[source], 0);
            ImportTable.api.link->memory_copy(&g_areaWeather[destination], &g_areaWeather[source], sizeof(AreaWeather));
        } else {
            if (g_areaCopyDialog.clouds.value == 1) {
                ImportTable.api.link->memory_copy(&g_areaWeather[destination].clouds, &g_areaWeather[source].clouds, sizeof(CLOUDS_DEF));
                ImportTable.api.link->memory_copy(&g_areaWeather[destination].cloudDetails, &g_areaWeather[source].cloudDetails, sizeof(CLOUDS51_DEF));
            }
            if (g_areaCopyDialog.winds.value == 1)
                ImportTable.api.link->memory_copy(&g_areaWeather[destination].winds, &g_areaWeather[source].winds, sizeof(WINDS_DEF));
            if (g_areaCopyDialog.temperature.value == 1) {
                g_areaWeather[destination].temperature.tmp_up_alt = g_areaWeather[source].temperature.tmp_up_alt;
                g_areaWeather[destination].temperature.tmp_up_temp = g_areaWeather[source].temperature.tmp_up_temp;
                g_areaWeather[destination].temperature.tmp_mid_alt = g_areaWeather[source].temperature.tmp_mid_alt;
                g_areaWeather[destination].temperature.tmp_mid_temp = g_areaWeather[source].temperature.tmp_mid_temp;
                g_areaWeather[destination].temperature.tmp_low_alt = g_areaWeather[source].temperature.tmp_low_alt;
                g_areaWeather[destination].temperature.tmp_low_temp = g_areaWeather[source].temperature.tmp_low_temp;
                g_areaWeather[destination].temperature.tmp_surf_alt = g_areaWeather[source].temperature.tmp_surf_alt;
                g_areaWeather[destination].temperature.tmp_surf_temp = g_areaWeather[source].temperature.tmp_surf_temp;
                g_areaWeather[destination].temperature.tmp_variation = g_areaWeather[source].temperature.tmp_variation;
                g_areaWeather[destination].temperature.tmp_range = g_areaWeather[source].temperature.tmp_range;
            }
            if (g_areaCopyDialog.pressure.value == 1) {
                g_areaWeather[destination].temperature.barom_pressure = g_areaWeather[source].temperature.barom_pressure;
                g_areaWeather[destination].temperature.barom_drift = g_areaWeather[source].temperature.barom_drift;
            }
            if (g_areaCopyDialog.visibility.value == 1)
                ImportTable.api.link->memory_copy(&g_areaWeather[destination].visibility, &g_areaWeather[source].visibility, sizeof(VISIBDEF));
        }
    }
    return 0;
}
