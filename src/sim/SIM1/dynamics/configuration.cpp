#include <math.h>
#include "module/state.h"
#include "aircraft/parameters.h"

// GLOBAL: SIM1 0x2201d8a0
double g_scale16383 = 16383.0;
// GLOBAL: SIM1 0x22021940
double g_leftFlap;
// GLOBAL: SIM1 0x22021948
double g_rightFlap;
// GLOBAL: SIM1 0x22026678
double g_fullFlap;
// GLOBAL: SIM1 0x22021960
double g_gearPosition[3];
// GLOBAL: SIM1 0x22021978
double g_gearTarget[3];
// GLOBAL: SIM1 0x22024ab0
int g_initialPitchUnits;

// Reconstruction-only helper for the shared extended-gear path.
static inline void ExtendGear()
{
    ImportTable.global->gear_handle_pos = 16383;
    g_gearPosition[2] = g_gearPosition[1] = g_gearPosition[0] = 1.0;
    g_gearTarget[2] = g_gearTarget[1] = g_gearTarget[0] = 1.0;
    ImportTable.global->gear_pos1 = 16383;
    ImportTable.global->gear_pos2 = 16383;
    ImportTable.global->gear_pos3 = 16383;
}

// Original: SIM1.sim 0x22016ca0
// FUNCTION: SIM1 0x22016ca0
int SetGearPosition(int command)
{
    switch (command) {
    case 1:
        if (ImportTable.global->retractable_gear) {
            ImportTable.global->gear_handle_pos = 0;
            g_gearPosition[2] = g_gearPosition[1] = g_gearPosition[0] = 0.0;
            g_gearTarget[2] = g_gearTarget[1] = g_gearTarget[0] = 0.0;
            ImportTable.global->gear_pos1 = 0;
            ImportTable.global->gear_pos2 = 0;
            ImportTable.global->gear_pos3 = 0;
        } else
            ExtendGear();
        break;
    case 2:
        ExtendGear();
        break;
    }
    return 0;
}

// Original: SIM1.sim 0x22016df0
// FUNCTION: SIM1 0x22016df0
int SetFlapPosition(int command)
{
    switch (command) {
    case 1:
        g_rightFlap = g_leftFlap = 0.0;
        ImportTable.global->flaps_handle_pos = 0;
        break;
    case 2:
        g_rightFlap = g_leftFlap = g_fullFlap;
        ImportTable.global->flaps_handle_pos = 16383;
        break;
    }
    ImportTable.global->flaps_left_pos = (unsigned)(g_leftFlap * g_scale16383 / g_fullFlap);
    ImportTable.global->flaps_right_pos = (unsigned)(g_rightFlap * g_scale16383 / g_fullFlap);
    return 0;
}

// Original: SIM1.sim 0x220171b0
// FUNCTION: SIM1 0x220171b0
int GetInitialPitch()
{
    return g_initialPitchUnits;
}

// Original: SIM1.sim 0x220174d0
// FUNCTION: SIM1 0x220174d0
double GetReferenceSpeed()
{
    return g_referenceSpeedKnots * 1.5;
}

// Original: SIM1.sim 0x22017370
// FUNCTION: SIM1 0x22017370
double EstimateMaximumSpeed()
{
    extern unsigned short g_rawBaseDrag;
    extern unsigned g_wingArea, g_ratedHorsepower, g_ratedThrust;
    extern double g_inverse2047, g_powerReference;
    extern int g_useLocalEngines;

    GLOBAL* state = ImportTable.global;
    if (state->ac_category == 1 || state->ac_category == 3)
        return 169.0;
    if (state->ac_category == 0 || state->ac_category == 2) {
        double drag = g_rawBaseDrag * g_inverse2047;
        if (state->engine_type == 0) {
            double power = g_useLocalEngines ? g_powerReference * 550.0 : g_ratedHorsepower * 550;
            double area = drag * g_wingArea;
            if (area == 0.0)
                return 0.0;
            return pow(power * 1.19 / (area * 0.001756), 0.333333);
        }
        if (state->engine_type == 1) {
            double area = drag * g_wingArea;
            double thrust = g_ratedThrust * 9.5703125;
            if (area == 0.0)
                return 0.0;
            return sqrt((thrust + thrust) / (area * 0.001756));
        }
        if (state->engine_type == 2)
            return 120.0;
    }
    // The retail fallthrough reads an uninitialized local at 0x220174c7.
    // Use a deterministic value for unsupported combinations.
    return 0.0;
}
