#include <math.h>
#include "piston.h"
#include "dynamics/motion.h"
#include "dynamics/payload.h"
#include "dynamics/tables.h"
#include "module/services.h"

extern int g_useLocalEngines, g_engineControlOverride, g_systemFlag;

// GLOBAL: SIM1 0x220214a0
unsigned g_runningAtStart;
// GLOBAL: SIM1 0x220214a8
int g_propellerReady;
// GLOBAL: SIM1 0x220214ac
int g_mixtureReady;
// GLOBAL: SIM1 0x220214b0
double g_runningSeconds;
// GLOBAL: SIM1 0x220214b8
unsigned g_startIndex;
// GLOBAL: SIM1 0x220214c0
double g_propellerSeconds;
// GLOBAL: SIM1 0x220214c8
double g_mixtureSeconds;
// GLOBAL: SIM1 0x220214d0
double g_crankingSeconds;
// GLOBAL: SIM1 0x220214d8
double g_conditionTimer;

// Original: SIM1.sim 0x2200b190
// FUNCTION: SIM1 0x2200b190
void ToggleAutoStart(int reason)
{
    if (!g_engineControlOverride) {
        g_runningAtStart = 0;
        for (unsigned i = 0; i < ImportTable.global->number_of_engines; ++i)
            if (g_engines[i]->running)
                ++g_runningAtStart;
        g_engineControlOverride = 1;
        ((EngineMessages*)ImportTable.remaining[1].linkage)->notify(20, 0x84, 0);
        return;
    }

    g_engineControlOverride = 0;
    switch (reason) {
    case 1: {
        unsigned running = 0;
        for (unsigned i = 0; i < ImportTable.global->number_of_engines; ++i)
            if (g_engines[i]->running)
                ++running;
        if (running > g_runningAtStart)
            ((EngineMessages*)ImportTable.remaining[1].linkage)->notify(20, 0x85, 0);
        else if (running == g_runningAtStart)
            ((EngineMessages*)ImportTable.remaining[1].linkage)->notify(20, 0x87, 0);
        break;
    }
    case 2:
        ((EngineMessages*)ImportTable.remaining[1].linkage)->notify(20, 0x86, 0);
        break;
    case 3:
        ((EngineMessages*)ImportTable.remaining[1].linkage)->notify(20, 0x88, 0);
        break;
    case 4:
        ((EngineMessages*)ImportTable.remaining[1].linkage)->notify(20, 0x89, 0);
        break;
    case 5:
        ((EngineMessages*)ImportTable.remaining[1].linkage)->notify(20, 0x8a, 0);
        break;
    }
}

// Original: SIM1.sim 0x2200d8e0
// FUNCTION: SIM1 0x2200d8e0
double MoveEngineLever(double position, double target, double rate)
{
    if (position < target) {
        position += rate * g_stepSeconds;
        if (position >= target)
            position = target;
    } else if (position > target) {
        position -= rate * g_stepSeconds;
        if (position <= target)
            position = target;
    }
    return position;
}

// Original: SIM1.sim 0x2200d5f0
// FUNCTION: SIM1 0x2200d5f0
void UpdateAutoStart(RuntimeEngine* engine, unsigned index)
{
    if (index != g_startIndex)
        return;

    if (!engine->running) {
        if (!g_mixtureReady) {
            engine->mixture = MoveEngineLever(engine->mixture, 1.0, 1.0);
            if (fabs(engine->mixture - 1.0) < 0.001 || g_mixtureSeconds > 3.0) {
                g_mixtureReady = 1;
                g_mixtureSeconds = 0.0;
            } else {
                g_mixtureSeconds += g_stepSeconds;
            }
        } else if (!g_propellerReady) {
            engine->propeller = MoveEngineLever(engine->propeller, 1.0, 1.0);
            if (fabs(engine->propeller - 1.0) < 0.001 || g_propellerSeconds > 3.0) {
                g_propellerReady = 1;
                g_propellerSeconds = 0.0;
            } else {
                g_propellerSeconds += g_stepSeconds;
            }
        } else if (ImportTable.global->fuel_tank_selector != 1) {
            ImportTable.global->fuel_tank_selector = 1;
        } else if (!engine->magneto1) {
            engine->magneto1 = 1;
        } else if (!engine->magneto2) {
            engine->magneto2 = 1;
        } else {
            ImportTable.global->fuel_tank_selector = 1;
            engine->magneto1 = engine->magneto2 = 1;
            engine->mixture = engine->propeller = 1.0;
            engine->starterSeconds = 0.5;
            g_crankingSeconds += g_stepSeconds;
        }

        g_runningSeconds = 0.0;
        if (g_crankingSeconds > 5.0) {
            engine->starterSeconds = 0.0;
            g_crankingSeconds = 0.0;
            if (!engine->feed.available && ImportTable.global->real_eng_stop)
                ToggleAutoStart(3);
            else if (g_systemFlag)
                ToggleAutoStart(4);
            else
                ToggleAutoStart(5);
        }
    } else if (g_runningSeconds < 2.0) {
        g_runningSeconds += g_stepSeconds;
    } else {
        engine->starterSeconds = 0.0;
        engine->magneto1 = engine->magneto2 = 1;
        g_crankingSeconds = g_runningSeconds = 0.0;
        g_mixtureReady = g_propellerReady = 0;
        g_propellerSeconds = g_mixtureSeconds = 0.0;
        if (g_startIndex + 1 < ImportTable.global->number_of_engines)
            ++g_startIndex;
        else {
            g_startIndex = 0;
            ToggleAutoStart(1);
        }
    }
}

// Original: SIM1.sim 0x2200d9e0
// FUNCTION: SIM1 0x2200d9e0
void UpdateEngineCondition()
{
    AircraftCurve<7> variation = {7, {
        {0, 0}, {0.1, -0.1}, {0.2, -0.1}, {0.4, -0.3}, {0.6, -0.35}, {0.8, -0.6}, {1, 0}
    }};
    const LoadConfiguration* config = g_aircraft.data->loads;
    const SurfaceState* states = g_aircraft.surfaces;
    if (g_conditionTimer > 0.4) {
        if (states && config) {
            g_engines[0]->systemLoss = states[config->engines[0]].lossPercent * 0.01;
            g_engines[1]->systemLoss = states[config->engines[1]].lossPercent * 0.01;
            g_engines[2]->systemLoss = states[config->engines[2]].lossPercent * 0.01;
            g_engines[3]->systemLoss = states[config->engines[3]].lossPercent * 0.01;
        }
        for (unsigned i = 0; i < ImportTable.global->number_of_engines; ++i) {
            RuntimeEngine* engine = g_engines[i];
            double range = LookupCurve((const Curve*)&variation, engine->systemLoss);
            engine->systemLoss += ((SampleLinkage*)ImportTable.remaining[8].linkage)->sample() * range;
        }
        g_conditionTimer = 0.0;
    } else {
        g_conditionTimer += ((SampleLinkage*)ImportTable.remaining[8].linkage)->sample() * g_stepSeconds;
    }
}

// Original: SIM1.sim 0x2200bec0
// FUNCTION: SIM1 0x2200bec0
void UpdatePistonEngines()
{
    if (g_useLocalEngines) {
        UpdateEngineCondition();
        for (unsigned i = 0; i < ImportTable.global->number_of_engines; ++i) {
            ReadEngineControls(g_sharedEngines[i], g_engines[i]);
            SetStartingMixture(g_engines[i]);
            if (g_engineControlOverride)
                UpdateAutoStart(g_engines[i], i);
            UpdateStarter(g_engines[i]);
            ComputePistonPower(g_engines[i]);
            UpdateExhaustTemperature(g_engines[i]);
            UpdateHeadTemperature(g_engines[i]);
            UpdateOilTemperature(g_engines[i]);
            UpdateOilPressure(g_engines[i]);
            UpdateFuelPressure(g_engines[i]);
            UpdateCoolantTemperature(g_engines[i]);
            UpdatePowerFraction(g_engines[i]);
            PublishEngineInstruments(g_sharedEngines[i], g_engines[i]);
        }
    }
}
