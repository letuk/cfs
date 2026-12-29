#include "module/functions.h"
#include "module/frame_timing.h"

// Original: MAIN.DLL 0x209431b0
// FUNCTION: MAIN 0x209431b0
static void HandleMinuteElapsed(void)
{
    if (ImportTable.global.state->logflag)
        UpdateFlightTime();
}

// Original: MAIN.DLL 0x209431d0
// FUNCTION: MAIN 0x209431d0
void AdvanceClock(unsigned seconds)
{
    unsigned minutes = 0;
    unsigned second = ImportTable.global.state->clock_second + seconds;
    unsigned hours;
    unsigned minute;
    unsigned hour;
    unsigned days;
    unsigned day;
    int season;
    if (second >= 60) {
        unsigned i;

        minutes = second / 60;
        second -= minutes * 60;
        for (i = minutes; i; --i)
            HandleMinuteElapsed();
    }
    ImportTable.global.state->clock_second = second;

    hours = 0;
    minute = ImportTable.global.state->clock_minute + minutes;
    if (minute >= 60) {
        hours = minute / 60;
        minute -= hours * 60;
    }
    hour = ImportTable.global.state->clock_hour + hours;
    if (hour >= 24)
        hour -= hour / 24 * 24;
    ImportTable.global.state->clock_minute = minute;
    ImportTable.global.state->clock_hour = hour;

    hours = 0;
    minute = ImportTable.global.state->zulu_minute + minutes;
    if (minute >= 60) {
        hours = minute / 60;
        minute -= hours * 60;
    }
    hour = ImportTable.global.state->zulu_hour + hours;
    if (hour < 24) {
        ImportTable.global.state->zulu_minute = minute;
        ImportTable.global.state->zulu_hour = hour;
        UpdateClockReadout();
        return;
    }

    days = hour / 24;
    hour -= days * 24;
    day = ImportTable.global.state->zulu_day + days;
    while (day > 365) {
        unsigned daysInYear = ImportTable.global.state->zulu_year & 3 ? 365 : 366;
        if (day <= daysInYear)
            break;
        day -= daysInYear;
        ++ImportTable.global.state->zulu_year;
    }
    ImportTable.global.state->zulu_minute = minute;
    ImportTable.global.state->zulu_hour = hour;
    ImportTable.global.state->zulu_day = day;
    UpdateTimeZone(0, ImportTable.global.state->zulu_day);

    // Retail compares the other way round than InitializeClock. From day 80 on
    // this always selects season 0. Before it the loop runs past the table and
    // stops at the zero padding behind it, which selects season 1.
    season = 0;
    while (ImportTable.global.state->zulu_day < g_seasonStart[season])
        ++season;
    ImportTable.global.state->season_cycl = season & 3;
    UpdateClockReadout();
}

// Original: MAIN.DLL 0x209433b0
// FUNCTION: MAIN 0x209433b0
void NormalizeClock(void)
{
    AdvanceClock(0);
}
