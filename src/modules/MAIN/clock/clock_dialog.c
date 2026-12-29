#include "clock/clock_dialog.h"
#include "module/events.h"

static int ValidateClockDialog(ClockDialog* dialog);
static int ApplySeason(ClockDialog* dialog);
static int ApplyDate(ClockDialog* dialog);
static int ApplyTimeOfDay(ClockDialog* dialog);
static int ApplyLocalTime(ClockDialog* dialog);
static int ApplyZuluTime(ClockDialog* dialog);

// Limits shown by the dialog module. ValidateDate replaces the last day of the
// month according to the entered date.
// GLOBAL: MAIN 0x2094b2c0
static char g_yearMinimum[] = "0";
// GLOBAL: MAIN 0x2094b2c4
static char g_yearMaximum[] = "65535";
// GLOBAL: MAIN 0x2094b2cc
static char g_monthMinimum[] = "1";
// GLOBAL: MAIN 0x2094b2d0
static char g_monthMaximum[] = "12";
// GLOBAL: MAIN 0x2094b2d4
static char g_dayMinimum[] = "1";
// GLOBAL: MAIN 0x2094b2d8
static char g_dayMaximum28[] = "28";
// GLOBAL: MAIN 0x2094b2dc
static char g_dayMaximum29[] = "29";
// GLOBAL: MAIN 0x2094b2e0
static char g_dayMaximum30[] = "30";
// GLOBAL: MAIN 0x2094b2e4
static char g_dayMaximum31[] = "31";
// GLOBAL: MAIN 0x2094b2e8
static char g_hourMinimum[] = "0";
// GLOBAL: MAIN 0x2094b2ec
static char g_hourMaximum[] = "23";
// GLOBAL: MAIN 0x2094b2f0
static char g_minuteMinimum[] = "0";
// GLOBAL: MAIN 0x2094b2f4
static char g_minuteMaximum[] = "59";

// GLOBAL: MAIN 0x2094b2f8
static unsigned short g_monthLengths[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

// GLOBAL: MAIN 0x2094b310
static unsigned short g_leapMonthLengths[12] = { 31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

// First day of spring, summer, fall and winter on the northern hemisphere. The
// last element ends the search.
// GLOBAL: MAIN 0x2094b328
static unsigned short g_seasonStartDays[5] = { 80, 172, 264, 355, 0xffff };

// GLOBAL: MAIN 0x20951c20
static unsigned char g_minute = 0;
// GLOBAL: MAIN 0x20951c24
static unsigned short g_dayOfMonth = 0;
// GLOBAL: MAIN 0x20951c28
static unsigned short g_year = 0;
// GLOBAL: MAIN 0x20951c2c
static unsigned long g_zuluMinute = 0;
// GLOBAL: MAIN 0x20951c30
static unsigned long g_zuluHour = 0;
// GLOBAL: MAIN 0x20951c34
static unsigned char g_second = 0;
// GLOBAL: MAIN 0x20951c38
static unsigned short g_timeOfDay = 0;
// GLOBAL: MAIN 0x20951c3c
static unsigned char g_month = 0;
// GLOBAL: MAIN 0x20951c40
static unsigned short g_timeOfDayChoice = 0;
// GLOBAL: MAIN 0x20951c44
static unsigned char g_useDate = 0;
// GLOBAL: MAIN 0x20951c48
static unsigned char g_useTime = 0;
// GLOBAL: MAIN 0x20951c4c
static unsigned char g_hour = 0;
// GLOBAL: MAIN 0x20951c50
static int g_resetSeconds = 0;
// GLOBAL: MAIN 0x20951c54
static unsigned short g_season = 0;
// GLOBAL: MAIN 0x20951c58
static unsigned short g_dayOfYear = 0;

// GLOBAL: MAIN 0x20951c5c
static char g_monthText[6] = { 0 };
// GLOBAL: MAIN 0x20951c64
static char g_dayOfMonthText[6] = { 0 };
// GLOBAL: MAIN 0x20951c6c
static char g_yearText[6] = { 0 };
// GLOBAL: MAIN 0x20951c74
static char g_dayOfYearText[6] = { 0 };
// GLOBAL: MAIN 0x20951c80
static char g_localTimeText[9] = { 0 };
// GLOBAL: MAIN 0x20951c90
static char g_hourText[6] = { 0 };
// GLOBAL: MAIN 0x20951c98
static char g_minuteText[6] = { 0 };
// GLOBAL: MAIN 0x20951ca0
static char g_zuluHourText[6] = { 0 };
// GLOBAL: MAIN 0x20951ca8
static char g_zuluMinuteText[6] = { 0 };

// GLOBAL: MAIN 0x2094b338
ClockDialog g_clockDialog = {
    0, ValidateClockDialog, 0, CLOCK_CHANGE_NONE,
    {
        0,
        { 0, 0 },
        { 0, g_monthText, sizeof(g_monthText), g_monthMinimum, g_monthMaximum },
        { 0, g_dayOfMonthText, sizeof(g_dayOfMonthText), g_dayMinimum, g_dayMaximum31 },
        { 0, g_yearText, sizeof(g_yearText), g_yearMinimum, g_yearMaximum },
        { 0, g_dayOfYearText, sizeof(g_dayOfYearText) },
        { 0, SEASON_SPRING }
    },
    {
        0, g_localTimeText, "", "",
        { 0, 1 },
        { 0, 0 },
        { 0, TIME_CHOICE_DAY },
        { 0, TIME_OF_DAY_DAY },
        { 0, g_hourText, sizeof(g_hourText), g_hourMinimum, g_hourMaximum },
        { 0, g_minuteText, sizeof(g_minuteText), g_minuteMinimum, g_minuteMaximum },
        { 0, g_zuluHourText, sizeof(g_zuluHourText), g_hourMinimum, g_hourMaximum },
        { 0, g_zuluMinuteText, sizeof(g_zuluMinuteText), g_minuteMinimum, g_minuteMaximum },
        { 0, 0 },
        { 0, 0 }
    },
    ApplySeason, ApplyDate, ApplyTimeOfDay, ApplyLocalTime, ApplyZuluTime
};

// Indexes in g_clockFields.
typedef enum ClockField {
    CLOCK_FIELD_USE_DATE,
    CLOCK_FIELD_YEAR,
    CLOCK_FIELD_DAY_OF_YEAR,
    CLOCK_FIELD_USE_TIME,
    CLOCK_FIELD_TIME_OF_DAY,
    CLOCK_FIELD_HOUR,
    CLOCK_FIELD_MINUTE,
    CLOCK_FIELD_ZULU_HOUR,
    CLOCK_FIELD_ZULU_MINUTE,
    CLOCK_FIELD_SEASON,
    CLOCK_FIELD_RESET_SECONDS,
    CLOCK_FIELD_SECOND,
    CLOCK_FIELD_MONTH,
    CLOCK_FIELD_DAY_OF_MONTH,
    CLOCK_FIELD_TIME_OF_DAY_CHOICE,
    CLOCK_FIELD_COUNT
} ClockField;

// Fields that transfer between the dialog and the variables above.
// GLOBAL: MAIN 0x2094b460
DialogField g_clockFields[CLOCK_FIELD_COUNT] = {
    { DIALOG_CHOICE, offsetof(ClockDialog, date.useDate), DIALOG_CHOICE_CHAR, &g_useDate },
    { DIALOG_EDIT, offsetof(ClockDialog, date.year), DIALOG_TRIMMED_NUMBER, &g_year },
    { DIALOG_EDIT, offsetof(ClockDialog, date.dayOfYear), DIALOG_NUMBER, &g_dayOfYear },
    { DIALOG_CHOICE, offsetof(ClockDialog, time.useTime), DIALOG_CHOICE_CHAR, &g_useTime },
    { DIALOG_CHOICE, offsetof(ClockDialog, time.timeOfDay), DIALOG_VALUE_SHORT, &g_timeOfDay },
    { DIALOG_EDIT, offsetof(ClockDialog, time.hour), DIALOG_TRIMMED_NUMBER + 7, &g_hour },
    { DIALOG_EDIT, offsetof(ClockDialog, time.minute), DIALOG_TRIMMED_NUMBER + 7, &g_minute },
    { DIALOG_EDIT, offsetof(ClockDialog, time.zuluHour), DIALOG_TRIMMED_NUMBER + 7, &g_zuluHour },
    { DIALOG_EDIT, offsetof(ClockDialog, time.zuluMinute), DIALOG_TRIMMED_NUMBER + 7, &g_zuluMinute },
    { DIALOG_CHOICE, offsetof(ClockDialog, date.season), DIALOG_VALUE_SHORT, &g_season },
    { DIALOG_FLAG, offsetof(ClockDialog, time.resetSeconds), DIALOG_FLAG_INT, &g_resetSeconds },
    { DIALOG_VALUE, offsetof(ClockDialog, time.second), DIALOG_VALUE_CHAR, &g_second },
    { DIALOG_EDIT, offsetof(ClockDialog, date.month), DIALOG_TRIMMED_NUMBER + 7, &g_month },
    { DIALOG_EDIT, offsetof(ClockDialog, date.dayOfMonth), DIALOG_TRIMMED_NUMBER, &g_dayOfMonth },
    { DIALOG_CHOICE, offsetof(ClockDialog, time.timeOfDayChoice), DIALOG_VALUE_SHORT, &g_timeOfDayChoice }
};

// Fields that transfer between the dialog and the simulator clock. The first
// two hold the date.
// GLOBAL: MAIN 0x2094b590
DialogField g_clockStateFields[] = {
    { DIALOG_EDIT, offsetof(ClockDialog, date.year), DIALOG_TRIMMED_NUMBER, (void*)offsetof(GLOBAL, zulu_year), 1 },
    { DIALOG_EDIT, offsetof(ClockDialog, date.dayOfYear), DIALOG_NUMBER, (void*)offsetof(GLOBAL, zulu_day), 1 },
    { DIALOG_CHOICE, offsetof(ClockDialog, date.season), DIALOG_CHOICE_SHORT, (void*)offsetof(GLOBAL, season_cycl), 1 },
    { DIALOG_TEXT, offsetof(ClockDialog, time.localTimeText), DIALOG_COPY_TEXT, (void*)offsetof(GLOBAL, clock_readout), 1 },
    { DIALOG_CHOICE, offsetof(ClockDialog, time.timeOfDay), DIALOG_VALUE_SHORT, (void*)offsetof(GLOBAL, time_of_day_master), 1 },
    { DIALOG_EDIT, offsetof(ClockDialog, time.hour), DIALOG_TRIMMED_NUMBER + 7, (void*)offsetof(GLOBAL, clock_hour), 1 },
    { DIALOG_EDIT, offsetof(ClockDialog, time.minute), DIALOG_TRIMMED_NUMBER + 7, (void*)offsetof(GLOBAL, clock_minute), 1 },
    { DIALOG_EDIT, offsetof(ClockDialog, time.zuluHour), DIALOG_TRIMMED_NUMBER + 7, (void*)offsetof(GLOBAL, zulu_hour), 1 },
    { DIALOG_EDIT, offsetof(ClockDialog, time.zuluMinute), DIALOG_TRIMMED_NUMBER + 7, (void*)offsetof(GLOBAL, zulu_minute), 1 },
    { DIALOG_VALUE, offsetof(ClockDialog, time.second), DIALOG_VALUE_CHAR, (void*)offsetof(GLOBAL, clock_second), 1 },
    { DIALOG_VALUE, offsetof(ClockDialog, time.daylightSaving), DIALOG_VALUE_SHORT, (void*)offsetof(GLOBAL, dst_active_flag), 1 }
};

enum {
    CLOCK_STATE_DATE = 0,
    CLOCK_STATE_DAYLIGHT_SAVING = 10,
    CLOCK_STATE_COUNT = 11
};

static int InitializeClockDialog(void);
static void StoreClockDialog(void);

// Original: MAIN.DLL 0x20932f00
// FUNCTION: MAIN 0x20932f00
int ShowClockDialog(void)
{
    if (!InitializeClockDialog() && !ImportTable.api.link->dialog_show(0x1301, &g_clockDialog)
        && g_clockDialog.result == 1) {
        StoreClockDialog();
        ClockDialogApplied();
    }
    return g_clockDialog.result;
}

// Original: MAIN.DLL 0x20932f40
// FUNCTION: MAIN 0x20932f40
static int InitializeClockDialog(void)
{
    char hourText[4];
    int result;

    g_clockDialog.result = 0;
    ImportTable.utilities.link->writeDialogFields(g_clockStateFields, CLOCK_STATE_COUNT, &g_clockDialog);
    g_clockDialog.time.resetSeconds.value = 0;
    result = ImportTable.utilities.link->readDialogFields(g_clockFields, CLOCK_FIELD_MONTH, &g_clockDialog, 0);
    if (result)
        return result;

    if (!g_clockDialog.time.daylightSaving.value)
        ImportTable.api.link->resource_string_get(0xf4c0, g_clockDialog.time.timeZoneText,
            sizeof(g_clockDialog.time.timeZoneText));
    else
        ImportTable.api.link->resource_string_get(0xf4c1, g_clockDialog.time.timeZoneText,
            sizeof(g_clockDialog.time.timeZoneText));

    // The formatted hour has three digits. Minutes and seconds match local time.
    ImportTable.numeric.link->formatValue(&g_zuluHour, 7, hourText);
    ImportTable.api.link->string_copy(g_clockDialog.time.zuluTimeText, hourText + 1);
    ImportTable.api.link->string_concatenate(g_clockDialog.time.zuluTimeText, g_clockDialog.time.localTimeText + 2);

    result = ConvertDayOfYear(&g_dayOfYear, &g_year, &g_month, &g_dayOfMonth);
    if (!result) {
        result = UpdateTimeOfDayChoice(&g_clockDialog.time);
        if (!result)
            ImportTable.utilities.link->writeDialogFields(&g_clockFields[CLOCK_FIELD_MONTH], 3, &g_clockDialog);
    }
    if (ImportTable.global.state->plane0time.lla.lat.i < 0)
        g_clockDialog.date.season.value = (g_clockDialog.date.season.value - 2) & 3;
    return result;
}

// Writes the accepted dialog to the simulator clock.
// Original: MAIN.DLL 0x20933070
// FUNCTION: MAIN 0x20933070
static void StoreClockDialog(void)
{
    if (g_clockDialog.time.resetSeconds.value)
        g_clockDialog.time.second.value = 0;
    if (ImportTable.global.state->plane0time.lla.lat.i < 0)
        g_clockDialog.date.season.value = (g_clockDialog.date.season.value - 2) & 3;
    ImportTable.utilities.link->readDialogFields(g_clockStateFields, CLOCK_STATE_COUNT, &g_clockDialog, 0);
}

// Original: MAIN.DLL 0x209330c0
// FUNCTION: MAIN 0x209330c0
static int ValidateDate(unsigned short dayOfMonth, unsigned char month, unsigned short year, ClockDialog* dialog)
{
    unsigned short* monthLengths = g_monthLengths;

    if (month < 1) {
        dialog->date.month.status = DIALOG_ERROR_MINIMUM;
        return -1;
    }
    if (month > 12) {
        dialog->date.month.status = DIALOG_ERROR_MAXIMUM;
        return -1;
    }
    if (IS_LEAP_YEAR(year))
        monthLengths = g_leapMonthLengths;
    if (dayOfMonth < 1) {
        dialog->date.dayOfMonth.status = DIALOG_ERROR_MINIMUM;
        return -1;
    }
    if (dayOfMonth > monthLengths[month - 1]) {
        dialog->date.dayOfMonth.status = DIALOG_ERROR_MAXIMUM;
        switch (month) {
        case 2:
            if (monthLengths == g_leapMonthLengths)
                dialog->date.dayOfMonth.maximum = g_dayMaximum29;
            else
                dialog->date.dayOfMonth.maximum = g_dayMaximum28;
            break;
        case 4:
        case 6:
        case 9:
        case 11:
            dialog->date.dayOfMonth.maximum = g_dayMaximum30;
            break;
        default:
            dialog->date.dayOfMonth.maximum = g_dayMaximum31;
            break;
        }
        return -1;
    }
    return 0;
}

// Original: MAIN.DLL 0x20933200
// FUNCTION: MAIN 0x20933200
static int ValidateClockDialog(ClockDialog* dialog)
{
    int result = 0;

    switch (dialog->change) {
    case CLOCK_CHANGE_HOUR:
    case CLOCK_CHANGE_MINUTE:
        result = ApplyLocalTime(dialog);
        break;
    case CLOCK_CHANGE_ZULU_HOUR:
    case CLOCK_CHANGE_ZULU_MINUTE:
        result = ApplyZuluTime(dialog);
        break;
    case CLOCK_CHANGE_MONTH:
    case CLOCK_CHANGE_DAY:
    case CLOCK_CHANGE_YEAR:
        result = ApplyDate(dialog);
        if (result)
            ValidateDate(g_dayOfMonth, g_month, g_year, dialog);
        break;
    }
    if (result)
        return result;

    result = ImportTable.utilities.link->readDialogFields(g_clockFields, CLOCK_FIELD_COUNT, dialog, 0);
    if (result)
        return result;
    result = ValidateDate(g_dayOfMonth, g_month, g_year, dialog);
    if (result)
        return result;
    if (dialog->date.season.value < SEASON_WINTER || dialog->date.season.value > SEASON_FALL) {
        dialog->date.season.status = DIALOG_ERROR_INVALID;
        result = -1;
    }
    if (result)
        return result;
    if (dialog->time.timeOfDay.value <= 0
        || (dialog->time.timeOfDay.value > TIME_OF_DAY_TWILIGHT && dialog->time.timeOfDay.value != TIME_OF_DAY_NIGHT)) {
        dialog->time.timeOfDay.status = DIALOG_ERROR_INVALID;
        result = -1;
    }
    if (result)
        return result;
    if (g_hour > 23) {
        dialog->time.hour.status = DIALOG_ERROR_MAXIMUM;
        return -1;
    }
    if (g_minute > 59) {
        dialog->time.minute.status = DIALOG_ERROR_MAXIMUM;
        return -1;
    }
    if (g_zuluHour > 23) {
        dialog->time.zuluHour.status = DIALOG_ERROR_MAXIMUM;
        return -1;
    }
    if (g_zuluMinute > 59) {
        dialog->time.zuluMinute.status = DIALOG_ERROR_MAXIMUM;
        return -1;
    }
    return 0;
}

// Replaces the date by the middle of the selected season.
// Original: MAIN.DLL 0x20933380
// FUNCTION: MAIN 0x20933380
static int ApplySeason(ClockDialog* dialog)
{
    unsigned char hour = g_hour;
    unsigned short timeOfDay = g_timeOfDay;
    unsigned short zuluDay = ImportTable.global.state->zulu_day;
    unsigned char clockHour = ImportTable.global.state->clock_hour;
    unsigned char clockMinute = ImportTable.global.state->clock_minute;
    unsigned long zuluHour = ImportTable.global.state->zulu_hour;
    unsigned long zuluMinute = ImportTable.global.state->zulu_minute;
    int result;

    result = ImportTable.utilities.link->readDialogFields(&g_clockFields[CLOCK_FIELD_SEASON], 1, dialog, 0);
    if (result)
        return result;
    if (ImportTable.global.state->plane0time.lla.lat.i < 0)
        g_season = (g_season - 2) & 3;
    g_dayOfYear = g_seasonStartDays[g_season] - 47;
    result = ConvertDayOfYear(&g_dayOfYear, &g_year, &g_month, &g_dayOfMonth);
    if (result)
        return result;
    ImportTable.utilities.link->writeDialogFields(&g_clockFields[CLOCK_FIELD_DAY_OF_YEAR], 1, dialog);
    ImportTable.utilities.link->writeDialogFields(&g_clockFields[CLOCK_FIELD_MONTH], 2, dialog);

    // Another date can change daylight saving time and thereby the local time.
    ImportTable.global.state->zulu_hour = g_zuluHour;
    ImportTable.global.state->zulu_minute = g_zuluMinute;
    UpdateTimeZone(0, g_dayOfYear);
    ImportTable.utilities.link->writeDialogFields(&g_clockStateFields[CLOCK_STATE_DAYLIGHT_SAVING], 1, dialog);
    if (hour != ImportTable.global.state->clock_hour) {
        g_zuluHour = ImportTable.global.state->zulu_hour;
        g_zuluMinute = ImportTable.global.state->zulu_minute;
        g_hour = ImportTable.global.state->clock_hour;
        g_minute = ImportTable.global.state->clock_minute;
        ImportTable.utilities.link->writeDialogFields(&g_clockFields[CLOCK_FIELD_HOUR], 4, dialog);
    }
    ImportTable.global.state->clock_hour = clockHour;
    ImportTable.global.state->clock_minute = clockMinute;
    ImportTable.global.state->zulu_hour = zuluHour;
    ImportTable.global.state->zulu_minute = zuluMinute;

    ImportTable.global.state->zulu_day = g_dayOfYear;
    UpdateTimeOfDay(&dialog->time);
    ImportTable.global.state->zulu_day = zuluDay;
    if (timeOfDay != g_timeOfDay) {
        ImportTable.utilities.link->writeDialogFields(&g_clockFields[CLOCK_FIELD_TIME_OF_DAY], 1, dialog);
        ImportTable.utilities.link->writeDialogFields(&g_clockFields[CLOCK_FIELD_TIME_OF_DAY_CHOICE], 1, dialog);
    }
    return 0;
}

// Original: MAIN.DLL 0x209335b0
// FUNCTION: MAIN 0x209335b0
static int ApplyDate(ClockDialog* dialog)
{
    unsigned char hour = g_hour;
    unsigned short timeOfDay = g_timeOfDay;
    unsigned short zuluDay = ImportTable.global.state->zulu_day;
    unsigned long zuluHour = ImportTable.global.state->zulu_hour;
    unsigned long zuluMinute = ImportTable.global.state->zulu_minute;
    unsigned char clockHour = ImportTable.global.state->clock_hour;
    unsigned char clockMinute = ImportTable.global.state->clock_minute;
    int result;

    result = ImportTable.utilities.link->readDialogFields(&g_clockFields[CLOCK_FIELD_YEAR], 1, dialog, 0);
    if (result)
        return result;
    result = ImportTable.utilities.link->readDialogFields(&g_clockFields[CLOCK_FIELD_MONTH], 2, dialog, 0);
    if (result)
        return result;
    result = ConvertDate(&g_dayOfYear, &g_year, &g_month, &g_dayOfMonth);
    if (result)
        return result;
    ImportTable.utilities.link->writeDialogFields(&g_clockFields[CLOCK_FIELD_DAY_OF_YEAR], 1, dialog);
    result = FindSeason(&g_season, &g_dayOfYear);
    if (result)
        return result;
    ImportTable.utilities.link->writeDialogFields(&g_clockFields[CLOCK_FIELD_SEASON], 1, dialog);

    // Another date can change daylight saving time and thereby the local time.
    ImportTable.global.state->zulu_hour = g_zuluHour;
    ImportTable.global.state->zulu_minute = g_zuluMinute;
    UpdateTimeZone(0, g_dayOfYear);
    ImportTable.utilities.link->writeDialogFields(&g_clockStateFields[CLOCK_STATE_DAYLIGHT_SAVING], 1, dialog);
    if (hour != ImportTable.global.state->clock_hour) {
        g_zuluHour = ImportTable.global.state->zulu_hour;
        g_zuluMinute = ImportTable.global.state->zulu_minute;
        g_hour = ImportTable.global.state->clock_hour;
        g_minute = ImportTable.global.state->clock_minute;
        ImportTable.utilities.link->writeDialogFields(&g_clockFields[CLOCK_FIELD_HOUR], 4, dialog);
    }
    ImportTable.global.state->zulu_hour = zuluHour;
    ImportTable.global.state->zulu_minute = zuluMinute;
    ImportTable.global.state->clock_hour = clockHour;
    ImportTable.global.state->clock_minute = clockMinute;

    ImportTable.global.state->zulu_day = g_dayOfYear;
    UpdateTimeOfDay(&dialog->time);
    ImportTable.global.state->zulu_day = zuluDay;
    if (timeOfDay != g_timeOfDay) {
        ImportTable.utilities.link->writeDialogFields(&g_clockFields[CLOCK_FIELD_TIME_OF_DAY], 1, dialog);
        ImportTable.utilities.link->writeDialogFields(&g_clockFields[CLOCK_FIELD_TIME_OF_DAY_CHOICE], 1, dialog);
    }
    return 0;
}

// Sets the clock to a time of day (enum TimeOfDayChoice) without user input.
// Original: MAIN.DLL 0x209337d0
// FUNCTION: MAIN 0x209337d0
void SetTimeOfDay(int timeOfDay)
{
    InitializeClockDialog();
    g_clockDialog.time.timeOfDayChoice.value = timeOfDay;
    ApplyTimeOfDay(&g_clockDialog);
    StoreClockDialog();
}

// Original: MAIN.DLL 0x209337f0
// FUNCTION: MAIN 0x209337f0
static int ApplyTimeOfDay(ClockDialog* dialog)
{
    int result = ImportTable.utilities.link->readDialogFields(&g_clockFields[CLOCK_FIELD_TIME_OF_DAY_CHOICE], 1, dialog, 0);
    if (result)
        return result;
    if (g_timeOfDayChoice == TIME_CHOICE_DAY)
        g_timeOfDay = TIME_OF_DAY_DAY;
    else
        g_timeOfDay = g_timeOfDayChoice == TIME_CHOICE_NIGHT ? TIME_OF_DAY_NIGHT : TIME_OF_DAY_TWILIGHT;
    ImportTable.utilities.link->writeDialogFields(&g_clockFields[CLOCK_FIELD_TIME_OF_DAY], 1, dialog);
    result = FindTimeOfDay(&g_hour, &g_minute, &g_zuluHour, &g_zuluMinute, &g_timeOfDayChoice);
    if (result)
        return result;
    ImportTable.utilities.link->writeDialogFields(&g_clockFields[CLOCK_FIELD_HOUR], 4, dialog);
    return 0;
}

static int UpdateClockTimeOfDay(ClockDialog* dialog);

// Original: MAIN.DLL 0x20933890
// FUNCTION: MAIN 0x20933890
static int ApplyLocalTime(ClockDialog* dialog)
{
    int result = ImportTable.utilities.link->readDialogFields(&g_clockFields[CLOCK_FIELD_HOUR], 2, dialog, 0);
    if (result)
        return result;
    ConvertLocalToZulu(g_hour, g_minute, &g_zuluHour, &g_zuluMinute);
    ImportTable.utilities.link->writeDialogFields(&g_clockFields[CLOCK_FIELD_ZULU_HOUR], 2, dialog);
    ImportTable.utilities.link->writeDialogFields(&g_clockFields[CLOCK_FIELD_HOUR], 1, dialog);
    UpdateClockTimeOfDay(dialog);
    return 0;
}

// Shows the time of day of the entered time and date. The simulator clock is
// only changed for the calculation.
// Original: MAIN.DLL 0x20933900
// FUNCTION: MAIN 0x20933900
static int UpdateClockTimeOfDay(ClockDialog* dialog)
{
    unsigned long hour = ImportTable.global.state->zulu_hour;
    unsigned long minute = ImportTable.global.state->zulu_minute;
    unsigned short day = ImportTable.global.state->zulu_day;
    unsigned short year = ImportTable.global.state->zulu_year;
    int result;

    ImportTable.global.state->zulu_hour = g_zuluHour;
    ImportTable.global.state->zulu_minute = g_zuluMinute;
    ImportTable.utilities.link->readDialogFields(&g_clockStateFields[CLOCK_STATE_DATE], 2, &g_clockDialog, 0);
    UpdateDaylight();
    g_timeOfDay = ImportTable.global.state->time_of_day_master;
    result = UpdateTimeOfDayChoice(&dialog->time);
    if (result) {
        ImportTable.global.state->zulu_hour = hour;
        ImportTable.global.state->zulu_minute = minute;
        ImportTable.global.state->zulu_day = day;
        ImportTable.global.state->zulu_year = year;
        return result;
    }
    ImportTable.utilities.link->writeDialogFields(&g_clockFields[CLOCK_FIELD_TIME_OF_DAY], 1, dialog);
    ImportTable.utilities.link->writeDialogFields(&g_clockFields[CLOCK_FIELD_TIME_OF_DAY_CHOICE], 1, dialog);
    ImportTable.global.state->zulu_hour = hour;
    ImportTable.global.state->zulu_minute = minute;
    ImportTable.global.state->zulu_day = day;
    ImportTable.global.state->zulu_year = year;
    return 0;
}

// Original: MAIN.DLL 0x20933a30
// FUNCTION: MAIN 0x20933a30
static int ApplyZuluTime(ClockDialog* dialog)
{
    int result = ImportTable.utilities.link->readDialogFields(&g_clockFields[CLOCK_FIELD_ZULU_HOUR], 2, dialog, 0);
    if (result)
        return result;
    ConvertZuluToLocal(g_zuluHour, g_zuluMinute, &g_hour, &g_minute);
    ImportTable.utilities.link->writeDialogFields(&g_clockFields[CLOCK_FIELD_HOUR], 2, dialog);
    UpdateClockTimeOfDay(dialog);
    return 0;
}

// Original: MAIN.DLL 0x20933a90
// FUNCTION: MAIN 0x20933a90
int ConvertDayOfYear(unsigned short* day, unsigned short* year, unsigned char* month, unsigned short* dayOfMonth)
{
    int result = 0;
    unsigned short* monthLengths = g_monthLengths;
    unsigned short remaining;
    unsigned char index;

    if (IS_LEAP_YEAR(*year)) {
        monthLengths = g_leapMonthLengths;
        if (*day > 366)
            *day -= 366;
    } else {
        if (*day > 365)
            *day -= 365;
    }

    remaining = *day;
    index = 0;
    while (remaining > monthLengths[index]) {
        remaining -= monthLengths[index];
        ++index;
    }
    ++index;
    *month = index;
    *dayOfMonth = remaining;
    if (index > 12 || remaining > 31 || remaining < 1)
        result = -1;
    return result;
}

// Original: MAIN.DLL 0x20933b60
// FUNCTION: MAIN 0x20933b60
int ConvertDate(unsigned short* dayOfYear, unsigned short* year, unsigned char* month, unsigned short* dayOfMonth)
{
    unsigned short days = 0;
    unsigned short* monthLengths = g_monthLengths;
    unsigned index;

    if (IS_LEAP_YEAR(*year))
        monthLengths = g_leapMonthLengths;
    for (index = 1; index < *month; ++index)
        days += monthLengths[index - 1];
    days += *dayOfMonth;
    if (days >= 1 && days <= 366 && (monthLengths != g_monthLengths || days != 366)) {
        *dayOfYear = days;
        return 0;
    }
    return -1;
}

// Selects the list entry of the current time of day. The page is not used.
// Original: MAIN.DLL 0x20933c00
// FUNCTION: MAIN 0x20933c00
int UpdateTimeOfDayChoice(ClockTimePage* page)
{
    int result = 0;

    if (g_timeOfDay == TIME_OF_DAY_DAY)
        g_timeOfDayChoice = TIME_CHOICE_DAY;
    else if (g_timeOfDay == TIME_OF_DAY_NIGHT)
        g_timeOfDayChoice = TIME_CHOICE_NIGHT;
    else if (g_timeOfDay == TIME_OF_DAY_TWILIGHT)
        g_timeOfDayChoice = g_hour < 12 ? TIME_CHOICE_DAWN : TIME_CHOICE_DUSK;
    else
        result = -1;
    return result;
}

// Computes the time of day of the entered zulu time without changing the clock.
// Original: MAIN.DLL 0x20933c50
// FUNCTION: MAIN 0x20933c50
int UpdateTimeOfDay(ClockTimePage* page)
{
    unsigned long hour = ImportTable.global.state->zulu_hour;
    unsigned long minute = ImportTable.global.state->zulu_minute;

    ImportTable.global.state->zulu_hour = g_zuluHour;
    ImportTable.global.state->zulu_minute = g_zuluMinute;
    UpdateDaylight();
    ImportTable.global.state->zulu_hour = hour;
    ImportTable.global.state->zulu_minute = minute;
    g_timeOfDay = ImportTable.global.state->time_of_day_master;
    return UpdateTimeOfDayChoice(page);
}

// Original: MAIN.DLL 0x20933cc0
// FUNCTION: MAIN 0x20933cc0
int FindSeason(unsigned short* season, unsigned short* dayOfYear)
{
    unsigned char index = 0;

    while (*dayOfYear >= g_seasonStartDays[index])
        ++index;
    index &= 3;
    *season = index;
    if (ImportTable.global.state->plane0time.lla.lat.i < 0)
        *season = (index - 2) & 3;
    return 0;
}

// Steps the clock from noon in five minutes until the requested time of day is
// passed, then back in single minutes to its boundary.
// Original: MAIN.DLL 0x20933d20
// FUNCTION: MAIN 0x20933d20
int FindTimeOfDay(unsigned char* hour, unsigned char* minute, unsigned long* zuluHour,
    unsigned long* zuluMinute, unsigned short* choice)
{
    unsigned long savedHour;
    unsigned long savedMinute;
    unsigned short savedDay;
    unsigned short savedYear;
    unsigned step;
    int result;

    signed char currentHour = 12;
    signed char currentMinute = 0;
    savedHour = ImportTable.global.state->zulu_hour;
    savedMinute = ImportTable.global.state->zulu_minute;
    savedDay = ImportTable.global.state->zulu_day;
    savedYear = ImportTable.global.state->zulu_year;

    result = ImportTable.utilities.link->readDialogFields(g_clockStateFields, 2, &g_clockDialog, 0);
    if (*choice == TIME_CHOICE_DAWN) {
        while (currentHour != 1) {
            currentMinute -= 5;
            if (currentMinute < 0) {
                currentMinute = 55;
                --currentHour;
            }
            ConvertLocalToZulu(currentHour, currentMinute, &ImportTable.global.state->zulu_hour,
                &ImportTable.global.state->zulu_minute);
            UpdateDaylight();
            if (ImportTable.global.state->time_of_day_master == TIME_OF_DAY_NIGHT) {
                for (step = 0; step < 5; ++step) {
                    ++currentMinute;
                    if (currentMinute >= 60) {
                        currentMinute = 0;
                        ++currentHour;
                    }
                    ConvertLocalToZulu(currentHour, currentMinute, &ImportTable.global.state->zulu_hour,
                        &ImportTable.global.state->zulu_minute);
                    UpdateDaylight();
                    if (ImportTable.global.state->time_of_day_master == TIME_OF_DAY_TWILIGHT)
                        break;
                }
                break;
            }
        }
    } else if (*choice == TIME_CHOICE_DAY) {
        while (currentHour != 2) {
            currentMinute -= 5;
            if (currentMinute < 0) {
                currentMinute = 55;
                --currentHour;
            }
            ConvertLocalToZulu(currentHour, currentMinute, &ImportTable.global.state->zulu_hour,
                &ImportTable.global.state->zulu_minute);
            UpdateDaylight();
            if (ImportTable.global.state->time_of_day_master == TIME_OF_DAY_TWILIGHT) {
                for (step = 0; step < 5; ++step) {
                    ++currentMinute;
                    if (currentMinute >= 60) {
                        currentMinute = 0;
                        ++currentHour;
                    }
                    ConvertLocalToZulu(currentHour, currentMinute, &ImportTable.global.state->zulu_hour,
                        &ImportTable.global.state->zulu_minute);
                    UpdateDaylight();
                    if (ImportTable.global.state->time_of_day_master == TIME_OF_DAY_DAY)
                        break;
                }
                break;
            }
        }
    } else if (*choice == TIME_CHOICE_DUSK) {
        while (currentHour != 22) {
            currentMinute += 5;
            if (currentMinute >= 60) {
                currentMinute = 0;
                ++currentHour;
            }
            ConvertLocalToZulu(currentHour, currentMinute, &ImportTable.global.state->zulu_hour,
                &ImportTable.global.state->zulu_minute);
            UpdateDaylight();
            if (ImportTable.global.state->time_of_day_master == TIME_OF_DAY_TWILIGHT) {
                for (step = 0; step < 5; ++step) {
                    --currentMinute;
                    if (currentMinute < 0) {
                        currentMinute = 59;
                        --currentHour;
                    }
                    ConvertLocalToZulu(currentHour, currentMinute, &ImportTable.global.state->zulu_hour,
                        &ImportTable.global.state->zulu_minute);
                    UpdateDaylight();
                    if (ImportTable.global.state->time_of_day_master == TIME_OF_DAY_DAY) {
                        ++currentMinute;
                        if (currentMinute >= 60) {
                            currentMinute = 0;
                            ++currentHour;
                        }
                        break;
                    }
                }
                break;
            }
        }
    } else if (*choice == TIME_CHOICE_NIGHT) {
        while (currentHour != 23) {
            currentMinute += 5;
            if (currentMinute >= 60) {
                currentMinute = 0;
                ++currentHour;
            }
            ConvertLocalToZulu(currentHour, currentMinute, &ImportTable.global.state->zulu_hour,
                &ImportTable.global.state->zulu_minute);
            UpdateDaylight();
            if (ImportTable.global.state->time_of_day_master == TIME_OF_DAY_NIGHT) {
                for (step = 0; step < 5; ++step) {
                    --currentMinute;
                    if (currentMinute < 0) {
                        currentMinute = 59;
                        --currentHour;
                    }
                    ConvertLocalToZulu(currentHour, currentMinute, &ImportTable.global.state->zulu_hour,
                        &ImportTable.global.state->zulu_minute);
                    UpdateDaylight();
                    if (ImportTable.global.state->time_of_day_master == TIME_OF_DAY_TWILIGHT) {
                        ++currentMinute;
                        if (currentMinute >= 60) {
                            currentMinute = 0;
                            ++currentHour;
                        }
                        break;
                    }
                }
                break;
            }
        }
    } else {
        result = -1;
    }

    ImportTable.global.state->zulu_hour = savedHour;
    ImportTable.global.state->zulu_minute = savedMinute;
    ImportTable.global.state->zulu_day = savedDay;
    ImportTable.global.state->zulu_year = savedYear;
    *hour = currentHour;
    *minute = currentMinute;
    ConvertLocalToZulu(currentHour, currentMinute, zuluHour, zuluMinute);
    return result;
}

// Original: MAIN.DLL 0x20934120
// FUNCTION: MAIN 0x20934120
void ConvertLocalToZulu(unsigned char hour, unsigned char minute, unsigned long* zuluHour, unsigned long* zuluMinute)
{
    short minutes = ImportTable.global.state->time_zone_ofs + minute;
    signed char hours = minutes / 60;
    signed char rest = minutes % 60;

    if (rest < 0) {
        rest += 60;
        --hours;
    }
    *zuluMinute = rest;
    hours += hour;
    if (hours < 0)
        hours += 24;
    else if (hours >= 24)
        hours -= 24;
    *zuluHour = hours;
}

// Original: MAIN.DLL 0x209341a0
// FUNCTION: MAIN 0x209341a0
void ConvertZuluToLocal(unsigned long zuluHour, unsigned long zuluMinute, unsigned char* hour, unsigned char* minute)
{
    short minutes = (unsigned short)zuluMinute - ImportTable.global.state->time_zone_ofs;
    signed char hours = minutes / 60;
    signed char rest = minutes % 60;

    if (rest < 0) {
        rest += 60;
        --hours;
    }
    *minute = rest;
    hours += (unsigned char)zuluHour;
    if (hours < 0)
        hours += 24;
    else if (hours >= 24)
        hours -= 24;
    *hour = hours;
}

// Registered on CHAIN_NOTIFICATION by ModuleInit. Retail leaves it empty.
// Original: MAIN.DLL 0x20934210
// FUNCTION: MAIN 0x20934210
void HandleClockNotification(unsigned event, unsigned data)
{
}

// Called after the clock dialog changed the time. Retail leaves it empty.
// Original: MAIN.DLL 0x20934220
// FUNCTION: MAIN 0x20934220
void ClockDialogApplied(void)
{
}

// Original: MAIN.DLL 0x20934230
// FUNCTION: MAIN 0x20934230
int SetClock(int hour, int minute, int second)
{
    ImportTable.events.link->post(CHAIN_NOTIFICATION, NOTIFY_CLOCK_SET, 0);
    ImportTable.global.state->clock_hour = hour;
    ImportTable.global.state->clock_minute = minute;
    ImportTable.global.state->clock_second = second;
    UpdateTimeZone(1, ImportTable.global.state->zulu_day);
    UpdateDaylight();
    return 0;
}
