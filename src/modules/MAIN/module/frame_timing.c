#include "module/functions.h"
#include "module/frame_timing.h"

// GLOBAL: MAIN 0x20950a24
int g_ticksToChain6 = 3;
// GLOBAL: MAIN 0x20950a28
int g_ticksToBeacon = 6;
// GLOBAL: MAIN 0x20950a2c
int g_ticksToChain1 = 18;

// The 18 Hz tick adds sim_speed times this step to a clock fraction in
// 1/65536 seconds. At the normal rate (0x100) the step is 1/18 second.
// GLOBAL: MAIN 0x20950a30
unsigned short g_clockFraction = 0;
// GLOBAL: MAIN 0x20950a32
unsigned short g_clockFractionStep = 0xe39;

// GLOBAL: MAIN 0x20950a34
DATETIME g_systemTime = { 0 };

// GLOBAL: MAIN 0x20950a40
unsigned short g_daysInMonth[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
// GLOBAL: MAIN 0x20950a58
unsigned short g_daysInLeapMonth[12] = { 31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

// First day of the year of spring, summer, fall and winter.
// GLOBAL: MAIN 0x20950a70
unsigned short g_seasonStart[] = { 80, 172, 264, 355, 0xffff };

// Runs once per 18 Hz timer tick. It requests the 18, 6 and 1 Hz event chains
// and advances the light beacons three times per second.
// Original: MAIN.DLL 0x20942ee0
// FUNCTION: MAIN 0x20942ee0
void UpdateFrameTiming(void)
{
    InterlockedIncrement((long*)&ImportTable.global.state->do_chain_18);
    ImportTable.global.state->elapsed_seconds.f += 0xe38e38e;
    if (ImportTable.global.state->elapsed_seconds.f < 0xe38e38e)
        ++ImportTable.global.state->elapsed_seconds.i;
    if (--g_ticksToChain6 == 0) {
        g_ticksToChain6 = 3;
        InterlockedIncrement((long*)&ImportTable.global.state->do_chain_6);
    }
    if (--g_ticksToBeacon == 0) {
        g_ticksToBeacon = 6;
        ImportTable.global.state->beacon_counter1 =
            (ImportTable.global.state->beacon_counter1 << 1) | (ImportTable.global.state->beacon_counter1 >> 15);
        ImportTable.global.state->beacon_counter2 += 0x506;
        ImportTable.global.state->beacon_counter3 += 0x708;
        ImportTable.global.state->beacon_counter4 += 0x90a;
        ImportTable.global.state->beacon_counter5 += 0xb0c;
    }
    if (--g_ticksToChain1 == 0) {
        g_ticksToChain1 = 18;
        InterlockedExchange((long*)&ImportTable.global.state->do_chain_1, 1);
    }
}

static void WriteClockDigits(int position, unsigned char value);

// Starts the simulator clock from the system time.
// Retail is hand-written assembly.
// Original: MAIN.DLL 0x20942ff0
// FUNCTION: MAIN 0x20942ff0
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
// FUNCTION: MAIN 0x209430ec
static void WriteClockDigits(int position, unsigned char value)
{
    char* digits = ImportTable.global.state->clock_readout + position;
    digits[0] = value / 10 + '0';
    digits[1] = value % 10 + '0';
}

static void NormalizeClock(void);

// Handler of the 18 Hz event chain: advances the clock by the simulation rate.
// Retail is hand-written assembly.
// Original: MAIN.DLL 0x20943103
// FUNCTION: MAIN 0x20943103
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
// FUNCTION: MAIN 0x2094315e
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
static void NormalizeClock(void)
{
    AdvanceClock(0);
}
