#include "module/functions.h"

// Tables passed to FLIGHT.DLL to transfer one section of a flight file.
typedef struct VariableName {
    int value;
    const char* name;
} VariableName;

typedef struct FlightVariable {
    const char* name;
    int offset; // In GLOBAL.
    int kind;
    int type; // 3: unsigned char, 4: unsigned short, 16: name from the table.
    const VariableName* names;
    int unknown14;
} FlightVariable;

// GLOBAL: MAIN 0x2094b670
VariableName g_seasonNames[] = {
    { 0, "Winter" },
    { 1, "Spring" },
    { 2, "Summer" },
    { 3, "Fall" },
    { -1, 0 }
};

// GLOBAL: MAIN 0x2094b698
FlightVariable g_clockVariables[] = {
    { "Day", offsetof(GLOBAL, zulu_day), 2, 4 },
    { "Year", offsetof(GLOBAL, zulu_year), 2, 4 },
    { "Hours", offsetof(GLOBAL, clock_hour), 2, 3 },
    { "Minutes", offsetof(GLOBAL, clock_minute), 2, 3 },
    { "Seconds", offsetof(GLOBAL, clock_second), 2, 3 },
    { "Season", offsetof(GLOBAL, season_cycl), 2, 16, g_seasonNames },
    { 0 }
};

// Not used by the retail code. The values fit mean temperatures in degrees
// Celsius for nine latitude bands and the four seasons.
// GLOBAL: MAIN 0x2094b740
signed char g_seasonTemperatures[9][4] = {
    { 26, 34, 40, 36 },
    { 21, 27, 36, 29 },
    { 15, 21, 30, 23 },
    { 8, 16, 27, 18 },
    { 0, 11, 23, 13 },
    { -8, 7, 18, 9 },
    { -15, 2, 12, 4 },
    { -25, -5, 6, -4 },
    { -35, -11, 0, -10 }
};

// GLOBAL: MAIN 0x20951cb0
char g_clockText[256];

// Original: MAIN.DLL 0x20932e10
// FUNCTION: MAIN 0x20932e10
void LoadClockVariables(unsigned file)
{
    if (!ImportTable.flight.link->loadVariables("DateTimeSeason", g_clockVariables, 0, file))
        UpdateTimeZone(1, ImportTable.global.state->zulu_day);
}

// Original: MAIN.DLL 0x20932e50
// FUNCTION: MAIN 0x20932e50
void SaveClockVariables(unsigned file)
{
    ImportTable.flight.link->saveVariables("DateTimeSeason", g_clockVariables, 0, file);
}

// Original: MAIN.DLL 0x20932e70
// FUNCTION: MAIN 0x20932e70
char* FormatClock(void)
{
    unsigned short year = ImportTable.global.state->zulu_year;
    unsigned short day = ImportTable.global.state->zulu_day;
    unsigned char month;
    unsigned short dayOfMonth;

    ConvertDayOfYear(&day, &year, &month, &dayOfMonth);
    wsprintfA(g_clockText, "%2.2d/%2.2d/%2.2d  %2.2d:%2.2d", month, dayOfMonth, year,
        ImportTable.global.state->clock_hour, ImportTable.global.state->clock_minute);
    return g_clockText;
}
