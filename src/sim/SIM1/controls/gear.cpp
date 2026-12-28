#include "module/state.h"
#include "dynamics/payload.h"
#include "dynamics/airdata.h"
#include "dynamics/coefficients.h"
#include "controls.h"
#include "module/services.h"

extern double g_gearPosition[3], g_gearTarget[3];
extern double g_actuatorSupply, g_speedToFeet, g_inverse65535;
extern int g_contactState;

struct GearNotification {
    int extending, stopped;
};

// GLOBAL: SIM1 0x2201d100
int g_gearAtEndpoint = 1;
// GLOBAL: SIM1 0x2201d1ac
GearNotification g_gearNotifications[3] = {{1, 1}, {1, 1}, {1, 1}};
// GLOBAL: SIM1 0x220212b8
int g_gearFailed[3];
// GLOBAL: SIM1 0x220212c4
int g_gearFailureSelected;
// GLOBAL: SIM1 0x22021990
int g_gearInhibited[3];
// GLOBAL: SIM1 0x22025b88
int g_gearDrive;
// GLOBAL: SIM1 0x220267a8
double g_centerGearSeconds;
// GLOBAL: SIM1 0x22024310
double g_leftGearSeconds;
// GLOBAL: SIM1 0x22025f68
double g_rightGearSeconds;
// GLOBAL: SIM1 0x22024bb4
int g_gearWarningEnabled;
// GLOBAL: SIM1 0x22026480
double g_gearWarningFlap;
// GLOBAL: SIM1 0x220262e8
double g_gearWarningMinFlap;
// GLOBAL: SIM1 0x22026280
int g_gearWarningThrottle;
// GLOBAL: SIM1 0x22021264
int g_gearWarning;
// GLOBAL: SIM1 0x22024d80
int g_autoBrakes;
// GLOBAL: SIM1 0x22021260
int g_brakesArmed;
// GLOBAL: SIM1 0x220219a0
double g_leftBrake;
// GLOBAL: SIM1 0x220219a8
double g_rightBrake;

// Reconstruction-only helper for the three repeated extension paths.
static inline void ExtendLeg(int leg, double pump, double limit)
{
    if (g_gearFailed[leg] == 1) {
        g_gearPosition[leg] += pump;
        if (g_gearPosition[leg] > 1.0)
            g_gearPosition[leg] = 1.0;
        g_gearTarget[leg] = g_gearPosition[leg];
    } else {
        g_gearTarget[leg] = 1.0;
    }
    if (g_gearTarget[leg] > g_gearPosition[leg] + 0.01 && g_gearTarget[leg] >= limit)
        g_gearTarget[leg] = limit;
}

// Reconstruction-only helper for the three identical notification sequences.
static inline void NotifyLeg(int leg)
{
    GearNotification& event = g_gearNotifications[leg];
    SimulatorOutput* output = (SimulatorOutput*)ImportTable.remaining[2].linkage;
    if (g_gearPosition[leg] == g_gearTarget[leg]) {
        event.extending = 0;
        if (!event.stopped) {
            event.stopped = 1;
            output->set(5 + leg, 0);
        }
    } else if (g_gearPosition[leg] > g_gearTarget[leg]) {
        event.stopped = 0;
    } else if (!event.extending) {
        event.extending = 1;
        output->set(5 + leg, 0);
    }
}

// Original: SIM1.sim 0x22002050
// FUNCTION: SIM1 0x22002050
void UpdateLandingGear()
{
    const SurfaceState* surfaces = g_aircraft.surfaces;
    const LoadConfiguration* config = g_aircraft.data->loads;
    double factor = 1.0;
    double centerLimit = 1.0, leftLimit = 1.0, rightLimit = 1.0;
    if (ImportTable.global->gear_failure == 1 && !g_gearFailureSelected) {
        g_gearFailureSelected = 1;
        double sample = ((SampleLinkage*)ImportTable.remaining[8].linkage)->sample();
        if (sample < 0.28) {
            g_gearFailed[0] = g_gearFailed[1] = g_gearFailed[2] = 1;
        } else if (sample < 0.52) {
            g_gearFailed[0] = 1;
            g_gearFailed[1] = g_gearFailed[2] = 0;
        } else if (sample < 0.76) {
            g_gearFailed[0] = 0;
            g_gearFailed[1] = g_gearFailed[2] = 1;
        } else if (sample < 0.88) {
            g_gearFailed[0] = g_gearFailed[2] = 0;
            g_gearFailed[1] = 1;
        } else {
            g_gearFailed[0] = g_gearFailed[1] = 0;
            g_gearFailed[2] = 1;
        }
    } else if (!ImportTable.global->gear_failure) {
        g_gearFailed[0] = g_gearFailed[1] = g_gearFailed[2] = 0;
        g_gearFailureSelected = 0;
    }

    if (surfaces && config) {
        const SurfaceState& center = surfaces[config->centerGear];
        const SurfaceState& left = surfaces[config->leftGear];
        const SurfaceState& right = surfaces[config->rightGear];
        double rightLoss = right.lossPercent * 0.01;
        double leftLoss = left.lossPercent * 0.01;
        double centerLoss = center.lossPercent * 0.01;
        centerLimit = 1.0 - centerLoss;
        leftLimit = 1.0 - leftLoss;
        rightLimit = 1.0 - rightLoss;
        factor = 1.0 - (g_actuatorLimit - 1.0) * (rightLoss + leftLoss + centerLoss) * (-1.0 / 3.0);
        if ((center.flags & 2) || centerLoss == 1.0)
            g_gearFailed[0] = 1;
        if ((left.flags & 2) || leftLoss == 1.0)
            g_gearFailed[1] = 1;
        if ((right.flags & 2) || rightLoss == 1.0)
            g_gearFailed[2] = 1;
    }
    if (g_gearAtEndpoint)
        factor = 1.0;
    else if (g_gearDrive == 1)
        factor = (1.0 - g_actuatorLimit) * g_actuatorSupply + g_actuatorLimit;
    else if (g_gearDrive == 0)
        factor = g_actuatorSupply;

    double pump = ImportTable.global->gear_pump_pos * 5.087e-7;
    ImportTable.global->gear_pump_pos = 0;
    if (!ImportTable.global->gear_handle_pos) {
        if (g_contactState && (g_gearPosition[1] > 0.98 || g_gearPosition[2] > 0.98)) {
            g_gearTarget[0] = g_gearTarget[1] = g_gearTarget[2] = 1.0;
        } else {
            g_gearTarget[0] = g_gearFailed[0] ? g_gearPosition[0] : 0.0;
            g_gearTarget[1] = g_gearFailed[1] ? g_gearPosition[1] : 0.0;
            g_gearTarget[2] = g_gearFailed[2] ? g_gearPosition[2] : 0.0;
        }
    } else {
        ExtendLeg(0, pump, centerLimit);
        ExtendLeg(1, pump, leftLimit);
        ExtendLeg(2, pump, rightLimit);
    }

    if (!g_gearInhibited[0])
        g_gearPosition[0] = MoveActuator(g_gearPosition[0], g_gearTarget[0], g_centerGearSeconds, factor, 1.0);
    if (!g_gearInhibited[1])
        g_gearPosition[1] = MoveActuator(g_gearPosition[1], g_gearTarget[1], g_leftGearSeconds, factor, 1.0);
    if (!g_gearInhibited[2])
        g_gearPosition[2] = MoveActuator(g_gearPosition[2], g_gearTarget[2], g_rightGearSeconds, factor, 1.0);

    double sum = g_gearPosition[2] + g_gearPosition[1] + g_gearPosition[0];
    g_gearAtEndpoint = (!ImportTable.global->gear_handle_pos && sum == 0.0) ||
                       (ImportTable.global->gear_handle_pos == 16383 && sum == 3.0);
    ImportTable.global->gear_pos1 = (unsigned short)(g_gearPosition[0] * g_scale16383);
    ImportTable.global->gear_pos2 = (unsigned short)(g_gearPosition[1] * g_scale16383);
    ImportTable.global->gear_pos3 = (unsigned short)(g_gearPosition[2] * g_scale16383);
    NotifyLeg(0);
    NotifyLeg(1);
    NotifyLeg(2);

    if (g_gearWarningEnabled != 1)
        return;

    int warning = 0;
    GLOBAL* state = ImportTable.global;
    if (g_contactState == 2) {
        warning = state->gear_handle_pos != 16383;
    } else if (g_gearPosition[0] < 1.0 || g_gearPosition[1] < 1.0 || g_gearPosition[2] < 1.0) {
        if (g_leftFlap > g_gearWarningFlap) {
            warning = 1;
        } else if (g_leftFlap >= g_gearWarningMinFlap) {
            // Retail tests engine count in this order, so only the second
            // throttle can be reached after the first one.
            if (state->eng1.throttle_lvr_pos < g_gearWarningThrottle)
                warning = 1;
            else if (state->number_of_engines > 1)
                warning = state->eng2.throttle_lvr_pos < g_gearWarningThrottle;
            else if (state->number_of_engines > 2)
                warning = state->eng3.throttle_lvr_pos < g_gearWarningThrottle;
            else if (state->number_of_engines > 3)
                warning = state->eng4.throttle_lvr_pos < g_gearWarningThrottle;
        }
    }
    WarningNotifications* audio = (WarningNotifications*)ImportTable.remaining[7].linkage;
    if (warning == 1 && !g_gearWarning)
        audio->set(4, 1);
    else if (!warning && g_gearWarning == 1)
        audio->set(4, 0);
    g_gearWarning = warning;
}

// Original: SIM1.sim 0x22002ac0
// FUNCTION: SIM1 0x22002ac0
void UpdateAutoBrakes()
{
    if (g_autoBrakes != 1)
        return;
    if (!ImportTable.global->sim_on_ground) {
        g_brakesArmed = 1;
    } else {
        double speed = ImportTable.global->ground_velocity * g_speedToFeet;
        if (speed * g_inverse65535 < 1.0 && g_brakesArmed == 1) {
            g_brakesArmed = 0;
            ImportTable.global->brake_ind = 0;
        }
    }
    if (g_brakesArmed == 1 && g_contactState == 2 &&
        ImportTable.global->eng1.throttle_lvr_pos <= 0 && ImportTable.global->eng2.throttle_lvr_pos <= 0 &&
        ImportTable.global->eng3.throttle_lvr_pos <= 0 && ImportTable.global->eng4.throttle_lvr_pos <= 0) {
        g_leftBrake = 0.85;
        g_rightBrake = 0.85;
        ImportTable.global->brake_ind = 1;
    }
}
