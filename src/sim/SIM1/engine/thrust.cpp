#include "aircraft/parameters.h"
#include "module/state.h"
#include "runtime.h"
#include "dynamics/units.h"
#include "dynamics/motion.h"

// Engine order follows the shared ENG records, not ascending private addresses.
// GLOBAL: SIM1 0x22022300
RuntimeEngine g_engine1;
// GLOBAL: SIM1 0x220221c0
RuntimeEngine g_engine2;
// GLOBAL: SIM1 0x22022580
RuntimeEngine g_engine3;
// GLOBAL: SIM1 0x22022440
RuntimeEngine g_engine4;
// GLOBAL: SIM1 0x220228e0
RuntimeEngine* g_engines[4];
// GLOBAL: SIM1 0x22027650
ThrustParameters g_thrustParameters;

// Original: SIM1.sim 0x22017070
// FUNCTION: SIM1 0x22017070
void UpdateType4Thrust()
{
    GLOBAL* state = ImportTable.global;
    double levelScale = state->fuel_tanks.center.capacity * g_inverse128 * g_inverse65535;
    double remaining = levelScale * state->fuel_tanks.center.level;
    double thrust;
    if (remaining > 0.0) {
        double flow = state->eng1.throttle_lvr_pos * g_thrustParameters.fullThrottleFlow / 16384.0;
        thrust = flow * g_thrustParameters.thrustPerFlow;
        remaining -= flow * g_stepSeconds;
        state->fuel_tanks.center.level = (unsigned)((remaining <= 0.0 ? 0.0 : remaining) / levelScale);
    } else
        thrust = 0.0;

    ImportTable.global->eng1.thrust_lbs = (long)thrust;
    ImportTable.global->eng2.thrust_lbs = 0;
    ImportTable.global->eng3.thrust_lbs = 0;
    ImportTable.global->eng4.thrust_lbs = 0;
    g_engine1.thrust = thrust;
    g_engine2.thrust = 0.0;
    g_engine3.thrust = 0.0;
    g_engine4.thrust = 0.0;
}
