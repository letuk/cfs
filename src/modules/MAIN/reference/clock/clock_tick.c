#include "module/functions.h"
#include "module/frame_timing.h"

// The 18 Hz tick adds sim_speed times this step to a clock fraction in
// 1/65536 seconds. At the normal rate (0x100) the step is 1/18 second.
unsigned short g_clockFraction = 0;
unsigned short g_clockFractionStep = 0xe39;

DATETIME g_systemTime = { 0 };

unsigned short g_daysInMonth[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
unsigned short g_daysInLeapMonth[12] = { 31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

// First day of the year of spring, summer, fall and winter.
unsigned short g_seasonStart[] = { 80, 172, 264, 355, 0xffff };

static void WriteClockDigits(int position, unsigned char value);

// Starts the simulator clock from the system time.
// Retail is hand-written assembly.
// Original: MAIN.DLL 0x20942ff0
void InitializeClock(void)
{
    GLOBAL* state;
    const unsigned short* daysInMonth;
    unsigned short day;
    unsigned short months;
    int season;

    if (!ImportTable.global.state->sysclock_check)
        return;

    ImportTable.api.link->application_date_time_get(&g_systemTime);
    state = ImportTable.global.state;
    state->zulu_year = g_systemTime.year;
    daysInMonth = g_systemTime.year & 3 ? g_daysInMonth : g_daysInLeapMonth;
    day = 0;
    for (months = (unsigned char)g_systemTime.month - 1; months; --months)
        day += *daysInMonth++;
    day += (unsigned char)g_systemTime.day;
    state->zulu_day = day;

    season = 0;
    while (day >= g_seasonStart[season])
        ++season;
    state->season_cycl = season & 3;

    state->clock_hour = (unsigned char)g_systemTime.hour;
    WriteClockDigits(0, state->clock_hour);
    state->clock_minute = (unsigned char)g_systemTime.minute;
    WriteClockDigits(3, state->clock_minute);
    state->clock_second = (unsigned char)g_systemTime.second;
    WriteClockDigits(6, state->clock_second);
}

// Writes two decimal digits into the "HH:MM:SS" readout.
// Retail is hand-written assembly. It expects the value in AL, the divisor 10
// in CH and the position in EBX.
// Original: MAIN.DLL 0x209430ec
static void WriteClockDigits(int position, unsigned char value)
{
    char* digits = ImportTable.global.state->clock_readout + position;
    digits[0] = value / 10 + '0';
    digits[1] = value % 10 + '0';
}

// Handler of the 18 Hz event chain: advances the clock by the simulation rate.
// Retail is hand-written assembly.
// Original: MAIN.DLL 0x20943103
void HandleClockTick(unsigned event, unsigned data)
{
    GLOBAL* state = ImportTable.global.state;
    unsigned step;
    unsigned fraction;
    unsigned char seconds;
    ++state->tick18;
    if (state->pause_flag || state->fs_clamp)
        return;

    step = state->sim_speed * g_clockFractionStep;
    fraction = g_clockFraction + ((step >> 8) & 0xffff);
    g_clockFraction = fraction;
    seconds = (step >> 24) + (fraction >> 16);
    if (seconds) {
        state->clock_second += seconds;
        NormalizeClock();
    }
}

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x2094315e
void UpdateClockReadout(void)
{
    GLOBAL* state = ImportTable.global.state;
    state->clock_readout[6] = state->clock_second / 10 + '0';
    state->clock_readout[7] = state->clock_second % 10 + '0';
    state->clock_readout[3] = state->clock_minute / 10 + '0';
    state->clock_readout[4] = state->clock_minute % 10 + '0';
    state->clock_readout[0] = state->clock_hour / 10 + '0';
    state->clock_readout[1] = state->clock_hour % 10 + '0';
}
