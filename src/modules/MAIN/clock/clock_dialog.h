#ifndef MAIN_CLOCK_DIALOG_H
#define MAIN_CLOCK_DIALOG_H

#include "module/dialogs.h"
#include "module/functions.h"

#ifdef __cplusplus
extern "C" {
#endif

// Values of GLOBAL::time_of_day_master.
typedef enum TimeOfDay {
    TIME_OF_DAY_DAY = 1,
    TIME_OF_DAY_TWILIGHT = 2,
    TIME_OF_DAY_NIGHT = 4
} TimeOfDay;

// Entries of the time of day list. Dawn and dusk are both twilight.
typedef enum TimeOfDayChoice {
    TIME_CHOICE_DAWN = 0,
    TIME_CHOICE_DAY = 1,
    TIME_CHOICE_DUSK = 2,
    TIME_CHOICE_NIGHT = 3
} TimeOfDayChoice;

typedef enum Season {
    SEASON_WINTER = 0,
    SEASON_SPRING = 1,
    SEASON_SUMMER = 2,
    SEASON_FALL = 3
} Season;

// Control that the user edited before the dialog module calls validate.
typedef enum ClockDialogChange {
    CLOCK_CHANGE_NONE = 0,
    CLOCK_CHANGE_HOUR = 1,
    CLOCK_CHANGE_MINUTE = 2,
    CLOCK_CHANGE_ZULU_HOUR = 3,
    CLOCK_CHANGE_ZULU_MINUTE = 4,
    CLOCK_CHANGE_MONTH = 5,
    CLOCK_CHANGE_DAY = 6,
    CLOCK_CHANGE_YEAR = 7
} ClockDialogChange;

// The two pages of dialog 0x1301, as World.DLL accesses them.
typedef struct ClockDatePage {
    int unknown00;
    DialogValue useDate; // 0: the season sets the date.
    DialogEdit month;
    DialogEdit dayOfMonth;
    DialogEdit year;
    DialogEdit dayOfYear;
    DialogValue season;
} ClockDatePage;

typedef struct ClockTimePage {
    int unknown00;
    char* localTimeText;
    char zuluTimeText[9];
    char timeZoneText[9];
    DialogValue daylightSaving;
    DialogValue useTime; // 0: the time of day sets the time.
    DialogValue timeOfDayChoice;
    DialogValue timeOfDay;
    DialogEdit hour;
    DialogEdit minute;
    DialogEdit zuluHour;
    DialogEdit zuluMinute;
    DialogValue resetSeconds;
    DialogValue second;
} ClockTimePage;

typedef struct ClockDialog ClockDialog;
struct ClockDialog {
    int result;
    int (*validate)(ClockDialog* dialog);
    int unknown08;
    int change; // ClockDialogChange
    ClockDatePage date;
    ClockTimePage time;
    int (*applySeason)(ClockDialog* dialog);
    int (*applyDate)(ClockDialog* dialog);
    int (*applyTimeOfDay)(ClockDialog* dialog);
    int (*applyLocalTime)(ClockDialog* dialog);
    int (*applyZuluTime)(ClockDialog* dialog);
};
typedef char CheckClockDialog[offsetof(ClockDialog, time) == 0x74 &&
    offsetof(ClockDialog, applySeason) == 0x110 && sizeof(ClockDialog) == 0x124 ? 1 : -1];

// Works on an int because retail divides signed values.
#define IS_LEAP_YEAR(year) ((year) % 400 == 0 || ((year) % 100 != 0 && (year) % 4 == 0))

int ConvertDate(unsigned short* dayOfYear, unsigned short* year, unsigned char* month, unsigned short* dayOfMonth);
int UpdateTimeOfDayChoice(ClockTimePage* page);
int UpdateTimeOfDay(ClockTimePage* page);
int FindSeason(unsigned short* season, unsigned short* dayOfYear);
int FindTimeOfDay(unsigned char* hour, unsigned char* minute, unsigned long* zuluHour,
    unsigned long* zuluMinute, unsigned short* choice);
void ConvertLocalToZulu(unsigned char hour, unsigned char minute, unsigned long* zuluHour, unsigned long* zuluMinute);
void ConvertZuluToLocal(unsigned long zuluHour, unsigned long zuluMinute, unsigned char* hour, unsigned char* minute);

void ClockDialogApplied(void);

#ifdef __cplusplus
}
#endif

#endif
