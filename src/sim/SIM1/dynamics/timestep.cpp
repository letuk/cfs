#include "module/state.h"
#include "units.h"
#include "motion.h"

extern int g_elapsedTicks;

// GLOBAL: SIM1 0x22021308
double g_carriedSeconds;
// GLOBAL: SIM1 0x220219e0
short g_shortStepTicks;
// GLOBAL: SIM1 0x220219e4
int g_stepTicks;
// GLOBAL: SIM1 0x22027948
unsigned g_stepCount;

// Original: SIM1.sim 0x22004f30
// FUNCTION: SIM1 0x22004f30
void PrepareTimeSteps()
{
    GLOBAL* state = ImportTable.global;
    double rate = state->sim_speed * g_inverse256;
    g_stepSeconds = state->frame_fract * g_inverse32767;
    g_stepSeconds = g_carriedSeconds + (rate <= 4.0 ? rate * g_stepSeconds : g_stepSeconds * 4.0);

    if (g_stepSeconds >= 1.0 / 31.0 && g_stepSeconds <= 1.0 / 16.0) {
        g_stepCount = 1;
        g_carriedSeconds = 0.0;
    } else if (g_stepSeconds > 1.0 / 16.0) {
        // Retail truncates a negative product, then subtracts it from one.
        g_stepCount = 1 - int(g_stepSeconds * -16.0);
        g_stepSeconds /= g_stepCount;
        g_carriedSeconds = 0.0;
    } else {
        g_carriedSeconds = g_stepSeconds;
        g_stepCount = 0;
    }

    g_stepTicks = int(g_stepSeconds * g_scale32767);
    g_shortStepTicks = (short)g_stepTicks;
    g_elapsedTicks = int(g_stepCount * g_stepSeconds * g_scale32767);
    state->sim_frame_fract = g_elapsedTicks;
}
