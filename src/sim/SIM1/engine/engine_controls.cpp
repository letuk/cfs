#include "piston.h"
#include "dynamics/motion.h"
#include <fs6/fs6api.h>
#include "aircraft/parameters.h"

extern int g_useLocalEngines, g_gearInhibited[3];
extern double g_scale65535;

// GLOBAL: SIM1 0x220227b0
ENG* g_sharedEngines[4];
// GLOBAL: SIM1 0x2201d9c0
int g_engineCopyDisabled = 1;
// GLOBAL: SIM1 0x220237a0
unsigned short g_rpmScale;
// GLOBAL: SIM1 0x22027698
double g_ratedRpm;
// GLOBAL: SIM1 0x22021a78
int g_systemFlag;

// Original: SIM1.sim 0x2200d940
// FUNCTION: SIM1 0x2200d940
void EngageStarter(RuntimeEngine* engine)
{
    engine->starterSeconds = 0.5;
}

// Original: SIM1.sim 0x2200d960
// FUNCTION: SIM1 0x2200d960
void ToggleFirstMagneto(RuntimeEngine* engine)
{
    engine->magneto1 = !engine->magneto1;
}

// Original: SIM1.sim 0x2200d980
// FUNCTION: SIM1 0x2200d980
void ToggleSecondMagneto(RuntimeEngine* engine)
{
    engine->magneto2 = !engine->magneto2;
}

// Original: SIM1.sim 0x2200d9a0
// FUNCTION: SIM1 0x2200d9a0
void UpdateStarter(RuntimeEngine* engine)
{
    if (engine->starterSeconds > 0.0) {
        engine->starterSeconds -= g_stepSeconds;
        engine->starterSeconds = max(engine->starterSeconds, 0.0);
    }
}

// Original: SIM1.sim 0x220168b0
// FUNCTION: SIM1 0x220168b0
int CopyEngineState(RuntimeEngine* destination, unsigned index)
{
    int result = 0;
    if (g_engineCopyDisabled) {
        result = -1;
    } else {
        switch (index) {
        case 0:
            ((FS6API*)ImportTable.api.linkage)->memory_copy(destination, &g_engine1, sizeof(RuntimeEngine));
            break;
        case 1:
            ((FS6API*)ImportTable.api.linkage)->memory_copy(destination, &g_engine2, sizeof(RuntimeEngine));
            break;
        case 2:
            ((FS6API*)ImportTable.api.linkage)->memory_copy(destination, &g_engine3, sizeof(RuntimeEngine));
            break;
        case 3:
            ((FS6API*)ImportTable.api.linkage)->memory_copy(destination, &g_engine4, sizeof(RuntimeEngine));
            break;
        default:
            result = -1;
        }
    }
    return result;
}

// Original: SIM1.sim 0x22016960
// FUNCTION: SIM1 0x22016960
int ResetSystemFlags()
{
    g_systemFlag = 0;
    g_gearInhibited[0] = 0;
    g_gearInhibited[1] = 0;
    g_gearInhibited[2] = 0;
    g_engine1.systemLoss = 0.0;
    g_engine2.systemLoss = 0.0;
    g_engine3.systemLoss = 0.0;
    g_engine4.systemLoss = 0.0;
    return 0;
}

// Original: SIM1.sim 0x22016a00
// FUNCTION: SIM1 0x22016a00
void SetEnginePreset(unsigned preset, unsigned number)
{
    RuntimeEngine* engine = g_engines[number - 1];
    ENG* shared = g_sharedEngines[number - 1];
    if (!engine || !shared)
        return;

    switch (preset) {
    case 1:
        engine->mixture = 0.0;
        engine->magneto1 = engine->magneto2 = 0;
        engine->rpm = 0.0;
        engine->running = 0;
        break;
    case 2:
        engine->throttle = 0.0;
        engine->mixture = 1.0;
        engine->propeller = 1.0;
        engine->magneto1 = engine->magneto2 = 1;
        engine->rpm = 700.0;
        engine->running = 1;
        engine->boostControl = 0.5;
        break;
    case 3:
    case 4:
        engine->throttle = preset == 3 ? 0.9 : 1.0;
        engine->mixture = 1.0;
        engine->propeller = 1.0;
        engine->magneto1 = engine->magneto2 = 1;
        engine->rpm = g_ratedRpm;
        engine->running = 1;
        engine->boostControl = 1.0;
        break;
    }
    shared->n2_rpm = (unsigned short)(engine->rpm / g_rpmScale * g_scale65535);
}

// Original: SIM1.sim 0x220169a0
// FUNCTION: SIM1 0x220169a0
int ApplyEnginePreset(unsigned preset, int all, unsigned number)
{
    if (all) {
        for (unsigned i = 0; i < ImportTable.global->number_of_engines; ++i)
            SetEnginePreset(preset, i + 1);
    } else {
        SetEnginePreset(preset, number);
    }
    return 0;
}

// Original: SIM1.sim 0x22016b90
// FUNCTION: SIM1 0x22016b90
void StepIgnition(unsigned index, int direction)
{
    RuntimeEngine* engine = g_engines[index];
    if (direction == 0) {
        if (!engine->magneto1 && !engine->magneto2) {
            engine->magneto1 = 0;
            engine->magneto2 = 1;
        } else if (!engine->magneto1 && engine->magneto2 == 1) {
            engine->magneto1 = 1;
            engine->magneto2 = 0;
        } else if (engine->magneto1 == 1 && !engine->magneto2) {
            engine->magneto1 = engine->magneto2 = 1;
        } else if (engine->magneto1 == 1 && engine->magneto2 == 1) {
            EngageStarter(engine);
        }
    } else if (direction == 1) {
        if (engine->magneto1 == 1 && engine->magneto2 == 1) {
            engine->magneto1 = 1;
            engine->magneto2 = 0;
        } else if (engine->magneto1 == 1 && !engine->magneto2) {
            engine->magneto1 = 0;
            engine->magneto2 = 1;
        } else if (!engine->magneto1 && engine->magneto2 == 1) {
            engine->magneto1 = engine->magneto2 = 0;
        }
    }
}

// Original: SIM1.sim 0x22016b40
// FUNCTION: SIM1 0x22016b40
int AdjustSelectedIgnition(int direction)
{
    unsigned mask = 1;
    for (unsigned i = 0; i < ImportTable.global->number_of_engines; mask <<= 1, ++i)
        if (ImportTable.global->engine_control_select & mask)
            StepIgnition(i, direction);
    return 0;
}

// Original: SIM1.sim 0x22016c60
// FUNCTION: SIM1 0x22016c60
double GetRatedRpm()
{
    if (g_useLocalEngines)
        return g_ratedRpm;
    return (g_rpmRange >> 2) + g_baseRpm;
}
