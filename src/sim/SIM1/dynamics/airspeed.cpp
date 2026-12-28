#include <math.h>
#include "module/state.h"
#include "motion.h"
#include "airdata.h"
#include "tables.h"
#include "aircraft/parameters.h"

extern double g_scale32767, g_inverse32767;

// GLOBAL: SIM1 0x22023878
short g_airspeedBias;
// GLOBAL: SIM1 0x22021748
double g_pitotSpeed;
// GLOBAL: SIM1 0x22021be8
double g_pitotIce;
// GLOBAL: SIM1 0x22021bf0
int g_pitotBlocked;
// GLOBAL: SIM1 0x22021bf8
double g_pitotFahrenheit;

// Same packed storage as the variable-length Curve records.
#pragma pack(push, 4)
struct AirspeedCurve {
    unsigned count;
    CurvePoint points[10];
};
#pragma pack(pop)

// GLOBAL: SIM1 0x22020b98
AirspeedCurve g_compressibility = {
    10, {
        {0.0, 1.0}, {0.1, .984}, {0.2, .968}, {0.3, .953}, {0.4, .94},
        {0.5, .927}, {0.6, .916}, {0.7, .905}, {0.8, .895}, {0.9, .885}
    }
};

// Original: SIM1.sim 0x220160a0
// FUNCTION: SIM1 0x220160a0
double IndicatedToTrue(double knots)
{
    double calibrated = knots * (g_scale32767 / g_airspeedScale) - g_airspeedBias;
    double positive = LookupCurve((Curve*)&g_compressibility, g_totalPressureRatio - 1.0);
    double negative = LookupCurve((Curve*)&g_compressibility, 1.0 - g_totalPressureRatio);
    return calibrated * positive / negative * sqrt(g_temperatureRatio / g_pressureRatio);
}

// Original: SIM1.sim 0x22016150
// FUNCTION: SIM1 0x22016150
double TrueToIndicated(double knots)
{
    double equivalent = (knots <= 0.0 ? 0.0 : knots) * sqrt(g_pressureRatio / g_temperatureRatio);
    double positive = LookupCurve((Curve*)&g_compressibility, g_totalPressureRatio - 1.0);
    double negative = LookupCurve((Curve*)&g_compressibility, 1.0 - g_totalPressureRatio);
    double indicated = (equivalent * negative / positive + g_airspeedBias) *
                       g_airspeedScale * g_inverse32767;
    return indicated < 0.0 ? 0.0 : indicated;
}

// Original: SIM1.sim 0x22016220
// FUNCTION: SIM1 0x22016220
double UpdatePitot(double knots)
{
    GLOBAL* state = ImportTable.global;
    if (state->realism_sense * 0.01 > 0.0) {
        if (state->aircraft_pitot_heat_available == 1) {
            if (state->pitot_heat == 1)
                g_pitotFahrenheit += g_stepSeconds;
            else
                g_pitotFahrenheit -= g_stepSeconds * 3.0;
        } else
            g_pitotFahrenheit = g_ambientFahrenheit;
        if (g_pitotFahrenheit >= 100.0)
            g_pitotFahrenheit = 100.0;
        if (g_pitotFahrenheit <= g_ambientFahrenheit)
            g_pitotFahrenheit = g_ambientFahrenheit;

        if (g_pitotFahrenheit < 32.0) {
            if (state->inside_a_cloud && state->in_cloud_charact == 1 && g_airSpeed >= 20.0) {
                g_pitotIce -= g_stepSeconds * -0.1;
                if (g_pitotIce >= 1.0) {
                    g_pitotIce = 1.0;
                    g_pitotBlocked = 1;
                }
            }
        } else {
            g_pitotIce -= g_stepSeconds * 0.1;
            if (g_pitotIce <= 0.0) {
                g_pitotIce = 0.0;
                g_pitotBlocked = 0;
            }
        }

        if (g_pitotBlocked == 1) {
            g_pitotSpeed -= (0.0 - g_pitotSpeed) * -0.5;
            if (g_pitotSpeed <= 0.0)
                g_pitotSpeed = 0.0;
        } else {
            g_pitotSpeed -= (knots - g_pitotSpeed) * -0.5;
            if (g_pitotSpeed >= knots)
                g_pitotSpeed = knots;
        }
    } else
        g_pitotSpeed = knots;
    return g_pitotSpeed;
}
