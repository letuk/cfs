#include "aircraft/parameters.h"
#include "actuators.h"
#include "dynamics/payload.h"
#include "dynamics/motion.h"
#include "dynamics/tables.h"
#include "engine/runtime.h"

// GLOBAL: SIM1 0x220276a0
AircraftCurve<5> g_outputByRpm;

void UpdateSourceOutput(ActuatorSource* source, RuntimeEngine* engine);
void UpdateSourceCondition(ActuatorSource* source, RuntimeEngine* engine);
void SetSourceDrives();

// Original: SIM1.sim 0x2200ad00
// FUNCTION: SIM1 0x2200ad00
void UpdateActuatorSources()
{
    SetSourceDrives();
    if (g_actuatorParameters.enabled == 1) {
        for (unsigned i = 0; i < g_actuatorParameters.sourceCount; ++i) {
            UpdateSourceOutput(g_actuatorSources[i], g_engines[i]);
            UpdateSourceCondition(g_actuatorSources[i], g_engines[i]);
        }
    }
}

// Original: SIM1.sim 0x2200ad50
// FUNCTION: SIM1 0x2200ad50
void UpdateSourceOutput(ActuatorSource* source, RuntimeEngine* engine)
{
    // Retail reads an uninitialized local for an unknown drive or failed
    // electrical supply. Use zero output for those undefined cases.
    double target = 0.0;
    if (source->stopped != 1) {
        if (source->drive == 2)
            target = LookupCurve((const Curve*)&g_outputByRpm, engine->rpm);
        else if (source->drive == 1 && ImportTable.global->pp_elect != 1)
            target = g_actuatorParameters.nominalOutput;
    }
    if (source->leaking == 1) {
        source->loss += g_actuatorParameters.leakRate * g_stepSeconds;
        source->loss = min(source->loss, 1.0);
        target *= 1.0 - source->loss;
    }
    source->output += (target - source->output) * g_actuatorParameters.outputResponse * g_stepSeconds;
}

// Original: SIM1.sim 0x2200ae00
// FUNCTION: SIM1 0x2200ae00
void UpdateSourceCondition(ActuatorSource* source, RuntimeEngine* engine)
{
    LoadConfiguration* config = g_aircraft.data->loads;
    double loss;
    if (g_aircraft.surfaces && config) {
        const SurfaceState& system = g_aircraft.surfaces[config->actuatorSystem];
        loss = system.lossPercent * 0.01;
        source->leaking = (system.flags & 4) != 0;
        if (system.flags & 8)
            source->output = 0.0;
    } else {
        loss = 0.0;
        source->leaking = 0;
    }

    if (source->drive == 2)
        source->output *= (1.0 - engine->systemLoss) * (1.0 - loss);
    if ((source->drive == 2 && engine->rpm < 700.0) || loss == 1.0)
        source->stopped = 1;
    else
        source->stopped = 0;
}

// Original: SIM1.sim 0x2200aee0
// FUNCTION: SIM1 0x2200aee0
void SetSourceDrives()
{
    for (unsigned i = 0; i < g_actuatorParameters.sourceCount; ++i)
        g_actuatorSources[i]->drive = g_actuatorParameters.drive;
}
