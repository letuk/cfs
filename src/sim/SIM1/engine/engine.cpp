#include <math.h>
#include "module/state.h"
#include "dynamics/tables.h"
#include "dynamics/units.h"
#include "aircraft/parameters.h"

// GLOBAL: SIM1 0x22025e68
unsigned g_ratedHorsepower;
// GLOBAL: SIM1 0x22026764
unsigned g_ratedThrust;
// GLOBAL: SIM1 0x2201d878
double g_inverse256 = 0.00390625;
// GLOBAL: SIM1 0x2201d988
double g_temperatureRatio = 1.0;
// GLOBAL: SIM1 0x2201d990
double g_pressureRatio = 1.0;
// GLOBAL: SIM1 0x2201d9a0
double g_totalTemperatureRatio = 1.0;
// GLOBAL: SIM1 0x2201d9a8
double g_totalPressureRatio = 1.0;
// GLOBAL: SIM1 0x22021718
double g_mach;

// The generic curve reader expects a count followed by packed (x,y) pairs.
#pragma pack(push, 4)
struct FlowCurve {
    unsigned count;
    CurvePoint points[12];
};
#pragma pack(pop)

// GLOBAL: SIM1 0x2201d1d0
FlowCurve g_flowByN1 = {
    12, {
        { 0, 0 }, { 10, 10.34 }, { 20, 20.68 }, { 30, 41.36 },
        { 40, 72.37 }, { 50, 118.9 }, { 60, 186.1 }, { 70, 289.5 },
        { 80, 519.0 }, { 90, 992.0 }, { 100, 2014.0 }, { 110, 2685.0 }
    }
};

// Original: SIM1.sim 0x22005b10
// FUNCTION: SIM1 0x22005b10
void UpdateFuelFlow(EngineState* engine)
{
    if (ImportTable.state->engineType == 0)
        engine->feed.hourlyFlow = double(engine->fuelFlow) * g_ratedHorsepower
                                * 3.5888510638297874e-05;
    if (ImportTable.state->engineType == 1) {
        double n1 = engine->n1 * g_n1Scale * g_inverse65535;
        engine->feed.hourlyFlow = LookupCurve((const Curve*)&g_flowByN1, n1) * g_ratedThrust
                                * sqrt(g_totalTemperatureRatio * g_temperatureRatio)
                                * g_totalPressureRatio * g_pressureRatio * g_inverse256;
    }
}

// Original: SIM1.sim 0x220156a0
// FUNCTION: SIM1 0x220156a0
void UpdateRamRatios()
{
    g_totalTemperatureRatio = 1.0 - g_mach * g_mach * -0.2;
    g_totalPressureRatio = pow(g_totalTemperatureRatio, 3.5);
}
