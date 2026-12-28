#include "module/state.h"
#include "module/services.h"

extern double g_windNorth, g_windVertical, g_windEast;

// Original: SIM1.sim 0x22018bd0
// FUNCTION: SIM1 0x22018bd0
void UpdateTurbulence()
{
    const double cloudFactor[] = { 0.0, 0.33, 0.66, 1.0 };
    GLOBAL* state = ImportTable.global;
    if (state->landme_vars.landme_autopilot_engaged || state->sim_on_ground) {
        g_windNorth = g_windEast = g_windVertical = 0.0;
        return;
    }

    unsigned layer = (state->inside_a_cloud >> 1) & 3;
    double strength = cloudFactor[layer] * state->in_cloud_turb * (1.0 / 255.0) -
                      state->weather_turb * (-1.0 / 255.0);
    if (strength > 1.0)
        strength = 1.0;

    SampleLinkage* samples = (SampleLinkage*)ImportTable.remaining[8].linkage;
    g_windNorth = g_windNorth * 0.5 - (1.0 - 2.0 * samples->sample()) * strength * -20.0;
    g_windVertical = g_windVertical * 0.5 - (1.0 - 2.0 * samples->sample()) * strength * -30.0;
    g_windEast = g_windEast * 0.5 - (1.0 - 2.0 * samples->sample()) * strength * -20.0;
}
