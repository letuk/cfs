#include <math.h>
#include "engine/runtime.h"
#include "dynamics/motion.h"

extern double g_inverse16384;

// GLOBAL: SIM1 0x22021c08
double g_longitudinalStick;
// GLOBAL: SIM1 0x22021c10
double g_lateralStick;
// GLOBAL: SIM1 0x22021d18
double g_rotorForward;
// GLOBAL: SIM1 0x22021e58
double g_rotorThrottle;
// GLOBAL: SIM1 0x22021ea0
double g_lateralCyclic;
// GLOBAL: SIM1 0x22021eb0
double g_longitudinalCyclic;
// GLOBAL: SIM1 0x22021ed0
double g_collectivePitch;
// GLOBAL: SIM1 0x22021e98
double g_tailRotorPitch;
// GLOBAL: SIM1 0x22021098
int g_rotorEngineRunning = 1;

// Original: SIM1.sim 0x22019400
// FUNCTION: SIM1 0x22019400
void UpdateRotorControls()
{
    GLOBAL* state = ImportTable.global;
    double longitudinal = state->yoke_pos_y * g_inverse16384;
    double lateral = state->yoke_pos_x * g_inverse16384;
    double pedals = state->rudped_pos * g_inverse16384;
    double collective = state->eng1.throttle_lvr_pos * g_inverse16384;
    g_rotorThrottle = state->eng1.propeller_lvr_pos * g_inverse16384;
    if (!state->eng1.fuel_vars.fuel_available && state->real_eng_stop)
        g_rotorThrottle = 0.0;

    g_lateralStick = lateral - (lateral - g_lateralStick) * g_stepSeconds * 12.5;
    g_longitudinalStick = longitudinal - (longitudinal - g_longitudinalStick) * g_stepSeconds * 12.5;
    double realism = state->realism_sense * 0.01;
    double speed = fabs(g_rotorForward) * 0.00789421748569173;
    double gain = (0.4 - min(speed, 0.4)) * realism + min(speed, 0.4) + 0.6;
    g_lateralCyclic = g_lateralStick * 0.15708;
    g_tailRotorPitch = pedals * 0.08727 + realism * 0.003491;
    g_collectivePitch = collective * 0.13963;
    g_longitudinalCyclic = gain * g_longitudinalStick * 0.2618;
}

// Original: SIM1.sim 0x2201aa20
// FUNCTION: SIM1 0x2201aa20
void SyncRotorEngines()
{
    g_engine1.running = g_rotorEngineRunning;
    g_engine2.running = 0;
    g_engine3.running = 0;
    g_engine4.running = 0;
    ImportTable.global->eng1.combustion = (unsigned short)g_engine1.running;
    ImportTable.global->eng2.combustion = (unsigned short)g_engine2.running;
    ImportTable.global->eng3.combustion = (unsigned short)g_engine3.running;
    ImportTable.global->eng4.combustion = (unsigned short)g_engine4.running;
    g_engine1.throttle = ImportTable.global->eng1.throttle_lvr_pos * g_inverse16384;
    g_engine2.throttle = ImportTable.global->eng2.throttle_lvr_pos * g_inverse16384;
    g_engine3.throttle = ImportTable.global->eng3.throttle_lvr_pos * g_inverse16384;
    g_engine4.throttle = ImportTable.global->eng4.throttle_lvr_pos * g_inverse16384;
}
