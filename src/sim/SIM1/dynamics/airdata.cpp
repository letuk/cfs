#include <math.h>
#include "module/state.h"
#include "units.h"
#include "motion.h"
#include "airdata.h"

extern double g_speedToFeet;

// GLOBAL: SIM1 0x2201d880
double g_inverse128 = 0.0078125;
// GLOBAL: SIM1 0x2201d8b0
double g_scale256 = 256.0;
// GLOBAL: SIM1 0x2201d8b8
double g_scale128 = 128.0;
// GLOBAL: SIM1 0x2201d900
double g_feetPerSecondToKnots = 0.5923976;
// GLOBAL: SIM1 0x2201d980
double g_airDensity = 0.0023769;
// GLOBAL: SIM1 0x2201d998
double g_densityRatio = 1.0;
// GLOBAL: SIM1 0x22021708
double g_airSpeedSquared;
// GLOBAL: SIM1 0x22021720
unsigned short g_machUnits;
// GLOBAL: SIM1 0x22021728
double g_speedOfSound;
// GLOBAL: SIM1 0x22021750
double g_windNorth;
// GLOBAL: SIM1 0x22021758
double g_windEast;
// GLOBAL: SIM1 0x22021760
double g_windVertical;
// GLOBAL: SIM1 0x22021878
double g_dynamicPressure;
// GLOBAL: SIM1 0x22021880
double g_verticalDynamicPressure;
// GLOBAL: SIM1 0x220219c0
double g_ambientPressure;
// GLOBAL: SIM1 0x220219c8
double g_ambientFahrenheit;
// GLOBAL: SIM1 0x220219d0
double g_ambientRankine;
// GLOBAL: SIM1 0x220219e8
unsigned g_densityUnits;
// GLOBAL: SIM1 0x220219ec
unsigned short g_limitedDensity;
// GLOBAL: SIM1 0x22021ed8
double g_indicatedKnots;
// GLOBAL: SIM1 0x22021ee0
unsigned g_operatingSpeed;
// GLOBAL: SIM1 0x22022e88
unsigned g_overspeedExposure;
// GLOBAL: SIM1 0x220260d4
unsigned g_maxIndicatedSpeed;

// Original: SIM1.sim 0x22002f10
// FUNCTION: SIM1 0x22002f10
void WorldToBody(double east, double vertical, double north,
                 double* x, double* y, double* z)
{
    double forward = east * g_sinHeading + north * g_cosHeading;
    double lateral = east * g_cosHeading - north * g_sinHeading;
    double up = vertical * g_cosPitch + forward * g_sinPitch;
    *x = lateral * g_cosBank + up * g_sinBank;
    *y = up * g_cosBank - lateral * g_sinBank;
    *z = forward * g_cosPitch - vertical * g_sinPitch;
}

// Original: SIM1.sim 0x22018210
// FUNCTION: SIM1 0x22018210
double GetIndicatedKnots()
{
    return g_indicatedKnots;
}

// Original: SIM1.sim 0x22017940
// FUNCTION: SIM1 0x22017940
void UpdateAirData()
{
    GLOBAL* state = ImportTable.global;
    g_ambientFahrenheit = 32.0 - state->ambient_temp_degC * g_inverse256 * -1.8;
    g_ambientRankine = g_ambientFahrenheit - -459.7;
    g_speedOfSound = sqrt(g_ambientRankine * (1.4 * 1716.0));
    state->speed_of_sound = g_speedOfSound;
    g_ambientPressure = state->ambient_pres_mbar * 0.130536;
    g_airDensity = g_ambientPressure / (g_ambientRankine * 1716.0);
    g_densityRatio = g_airDensity / 0.0023769;
    g_densityUnits = (unsigned)(g_densityRatio * g_scale65535);
    g_limitedDensity = (unsigned short)min((double)g_densityUnits, 65535.0);
    g_pressureRatio = g_ambientPressure / 2116.2;
    g_temperatureRatio = g_ambientRankine / 518.69;

    double east = g_windEast - state->ambient_winde * g_speedToFeet * g_inverse256;
    double north = g_windNorth - state->ambient_windn * g_speedToFeet * g_inverse256;
    double vertical = state->sim_on_ground ? 0.0 :
        g_windVertical - state->ambient_winda * g_speedToFeet * g_inverse256;
    double x, y, z;
    WorldToBody(east, vertical, north, &x, &y, &z);
    state = ImportTable.global;
    if (state->sim_on_ground) {
        if (x >= 16.8)
            x -= 16.8;
        else if (x <= -16.8)
            x -= -16.8;
        else
            x *= min(fabs(g_bodyZ) * 0.02, 1.0);
    }

    g_airForward = g_bodyZ + z;
    g_airLateral = g_bodyX + x;
    g_airVertical = g_bodyY + y;
    g_airSpeedSquared = g_airForward * g_airForward + g_airLateral * g_airLateral +
                        g_airVertical * g_airVertical;
    g_airSpeed = sqrt(g_airSpeedSquared);
    g_mach = g_airSpeed / g_speedOfSound;
    state->mach = (unsigned short)min(g_mach * 20480.0, 65535.0);
    g_machUnits = ImportTable.global->mach;
    UpdateRamRatios();

    ImportTable.global->airspeed_true = (unsigned)max(g_airForward * g_feetPerSecondToKnots * g_scale128, 0.0);
    g_indicatedKnots = TrueToIndicated(g_airForward * g_feetPerSecondToKnots);
    ImportTable.global->airspeed_indicated = (unsigned)(UpdatePitot(g_indicatedKnots) * g_scale128);
    state = ImportTable.global;
    double machLimit = state->mach_max_operate * g_speedOfSound * g_feetPerSecondToKnots / 20480.0;
    if (state->indicated_aspd == 1) {
        g_operatingSpeed = state->airspeed_indicated;
        unsigned limit = (unsigned)(TrueToIndicated(machLimit) * g_scale128);
        ImportTable.global->barber_pole_aspd = min(limit, g_maxIndicatedSpeed);
    } else {
        g_operatingSpeed = state->airspeed_true;
        double limit = IndicatedToTrue(g_maxIndicatedSpeed * g_inverse128);
        ImportTable.global->barber_pole_aspd = (unsigned)(min(machLimit, limit) * g_scale128);
    }
    state = ImportTable.global;
    if (g_operatingSpeed >= state->barber_pole_aspd) {
        if (state->real_airframe)
            g_overspeedExposure += (unsigned)(state->realism_sense * g_stepSeconds * g_scale32767);
        state->overspeed_warning = 1;
    } else
        state->overspeed_warning = 0;
    WarningNotifications* audio = (WarningNotifications*)ImportTable.remaining[7].linkage;
    audio->set(2, state->overspeed_warning);

    ImportTable.global->total_air_temp = (long)((g_totalTemperatureRatio * g_ambientRankine *
                                               (5.0 / 9.0) - 273.15) * g_scale256);
    g_dynamicPressure = g_airDensity * g_airSpeedSquared * g_half;
    g_verticalDynamicPressure = g_airVertical * g_airVertical * g_airDensity * g_half;
    state = ImportTable.global;
    short turn = (short)state->delta_heading_rate;
    state->delta_heading_rate = (short)(turn - (g_bodyHeadingRate * g_angleUnitsPerRadian - turn) *
                                        g_stepSeconds * -1.33);
    state = ImportTable.global;
    long climb = (long)state->vertical_speed;
    state->vertical_speed = (long)(climb - (g_worldY * g_feetToMeters * g_scale256 - climb) *
                                   g_stepSeconds * -2.0);
}
