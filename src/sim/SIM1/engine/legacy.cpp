#include <string.h>
#include "runtime.h"

extern double g_inverse65535, g_inverse16384;
extern double g_propellerInertia, g_legacyPropellerInertia;
void ToggleAutoStart(int);

// GLOBAL: SIM1 0x2201d7eb
double g_legacyManifoldScale = 0.070728609;
// GLOBAL: SIM1 0x2201d7f3
double g_legacyStarterTime = 0.5;
// GLOBAL: SIM1 0x2201d7fb
double g_legacyPressureScale = 1.018;
// GLOBAL: SIM1 0x2201d803
double g_legacyOilScale = 0.038;
// GLOBAL: SIM1 0x2201d80b
double g_legacyExhaustScale = 0.1465;
// GLOBAL: SIM1 0x2201d813
double g_legacyRankineOffset = 460.15;

// Original: SIM1.sim 0x2200eece
// FUNCTION: SIM1 0x2200eece
void CopyLegacyEngine(ENG* engine, RuntimeEngine* runtime)
{
    runtime->thrust = engine->thrust_lbs;
    runtime->slipstream = engine->induced_velocity;
    runtime->rpm = (double)(short)engine->n2_rpm * (short)g_rpmScale * g_inverse65535;
    runtime->manifoldPressure = (short)engine->manifold_pressure * g_legacyManifoldScale;
    runtime->torque = (short)engine->torque;
    runtime->running = engine->combustion;
    runtime->magneto1 = engine->lf_mag;
    runtime->magneto2 = engine->rt_mag;
    runtime->starterSeconds = engine->starter == 4 ? g_legacyStarterTime : 0.0;
    runtime->throttle = engine->throttle_lvr_pos * g_inverse16384;
    runtime->propeller = (short)engine->propeller_lvr_pos * g_inverse16384;
    runtime->mixture = (short)engine->mixture_lvr_pos * g_inverse16384;
    runtime->oilPressure = (short)engine->oil_prs * g_legacyPressureScale;
    runtime->oilTemperature = (short)engine->oil_tmp * g_legacyOilScale + g_legacyRankineOffset;
    runtime->headTemperature = engine->cyl_head_temp_degF + g_legacyRankineOffset;
    runtime->exhaustTemperature = (short)engine->egt_degC * g_legacyExhaustScale + g_legacyRankineOffset;

    // Retail 0x2200ef9c copies an unaligned qword at +0x0c in both
    // records, overwriting parts of manifoldPressure and throttle.
    memcpy((char*)runtime + 0x0c, (const char*)engine + 0x0c, sizeof(double));
    runtime->antiIce = engine->anti_ice ? 1.0 : 0.0;
}

// Original: SIM1.sim 0x2200ee5b
// FUNCTION: SIM1 0x2200ee5b
void PublishLegacyEngines()
{
    GLOBAL* state = ImportTable.global;
    g_propellerInertia = g_legacyPropellerInertia;
    CopyLegacyEngine(&state->eng1, &g_engine1);
    if (state->number_of_engines >= 2) CopyLegacyEngine(&state->eng2, &g_engine2);
    if (state->number_of_engines >= 3) CopyLegacyEngine(&state->eng3, &g_engine3);
    if (state->number_of_engines >= 4) CopyLegacyEngine(&state->eng4, &g_engine4);
}

// Original: SIM1.sim 0x2200f014
// FUNCTION: SIM1 0x2200f014
void StartLegacyEngine(ENG* engine)
{
    engine->propeller_lvr_pos = 16383;
    engine->mixture_lvr_pos = 16383;
    engine->starter = 3;
    engine->lf_mag = 1;
    engine->rt_mag = 1;
    engine->combustion = 1;
}

// Original: SIM1.sim 0x2200efb3
// FUNCTION: SIM1 0x2200efb3
void StartLegacyEngines()
{
    GLOBAL* state = ImportTable.global;
    StartLegacyEngine(&state->eng1);
    if (state->number_of_engines >= 2) StartLegacyEngine(&state->eng2);
    if (state->number_of_engines >= 3) StartLegacyEngine(&state->eng3);
    if (state->number_of_engines >= 4) StartLegacyEngine(&state->eng4);
    PublishLegacyEngines();
    ToggleAutoStart(1);
}
