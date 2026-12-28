#include "autopilot.h"
#include "dynamics/airdata.h"
#include "dynamics/conversion.h"
#include "aircraft/parameters.h"

extern double g_speedOfSound, g_inverse65535, g_scale65535;
extern double g_knotsToFeetPerSecond;
extern int g_contactState;

// GLOBAL: SIM1 0x22022da0
Controller g_speedController;
// GLOBAL: SIM1 0x22021f00
Controller g_rpmController;
// GLOBAL: SIM1 0x2201fffa
double g_targetRpm;
// GLOBAL: SIM1 0x22020035
unsigned char g_rpmCommandActive;
// GLOBAL: SIM1 0x220200b3
int g_speedError;
// GLOBAL: SIM1 0x220200bf
double g_rpmError;
// GLOBAL: SIM1 0x220200d3
int g_throttleChange;
// GLOBAL: SIM1 0x220200d7
int g_throttleIncreaseLimit = 819;
// GLOBAL: SIM1 0x220200db
unsigned g_minimumRpm = 10;
// GLOBAL: SIM1 0x220200df
unsigned g_maximumRpm = 99;
// GLOBAL: SIM1 0x220200e3
int g_rpmLimited;
// GLOBAL: SIM1 0x220200e7
int g_takeoffMode;
// GLOBAL: SIM1 0x220200eb
int g_previousTakeoffMode;
// GLOBAL: SIM1 0x220200ef
int g_climbMode;
// GLOBAL: SIM1 0x220200f3
int g_previousClimbMode;
// GLOBAL: SIM1 0x220200f7
int g_takeoffHeightLimit = 39948796;
// GLOBAL: SIM1 0x220200fb
int g_previousTakeoffPower;
// GLOBAL: SIM1 0x220200ff
unsigned g_groundRpmThreshold = 40;
// GLOBAL: SIM1 0x2202015f
double g_takeoffRpm = 90.0;

void SelectTargetRpm(GLOBAL* state);
void HoldAirspeed(GLOBAL* state);
void SyncHoldSpeeds(GLOBAL* state);
void HoldEngineRpm(GLOBAL* state);

// Reconstruction helper for the lever updates repeated in both controllers.
// Below the threshold retail writes the scaled speed itself to the lever.
static inline void AdjustLever(ENG& engine)
{
    int lever = (unsigned(engine.n2_rpm) * g_n1Scale) >> 16;
    if (unsigned(lever) >= g_minimumRpm)
        lever = engine.throttle_lvr_pos + g_throttleChange;
    engine.throttle_lvr_pos = (short)max(0, min(lever, 16383));
}

// Reconstruction helper. The first lever is processed even with a zero count.
static inline void ApplyThrottleChange(GLOBAL* state)
{
    AdjustLever(state->eng1);
    if (state->number_of_engines >= 2)
        AdjustLever(state->eng2);
    if (state->number_of_engines >= 3)
        AdjustLever(state->eng3);
    if (state->number_of_engines >= 4)
        AdjustLever(state->eng4);
}

// Original: SIM1.sim 0x22011ab0
// FUNCTION: SIM1 0x22011ab0
void UpdateAutoThrottle()
{
    GLOBAL* state;
    __asm mov state, edi

    if (state->auto_throttle_rpm_available && !state->auto_throttle_arm) {
        g_takeoffMode = 0;
        g_climbMode = 0;
        state->auto_takeoff_power_active = 0;
        state->airspeed_hold = 0;
        state->mach_hold = 0;
    } else if (state->auto_throttle_rpm_available || state->auto_throttle_aspd_available ||
               state->auto_throttle_mach_available) {
        if (state->auto_throttle_rpm_available) {
            if (state->auto_takeoff_power_active && !g_previousTakeoffPower) {
                if (state->sim_on_ground || g_autopilotHeight <= g_takeoffHeightLimit) {
                    if (state->sim_on_ground) {
                        g_takeoffMode |= 1;
                        g_climbMode = 0;
                    } else {
                        g_climbMode |= 1;
                        g_takeoffMode = 0;
                    }
                    state->airspeed_hold = state->mach_hold = 0;
                    g_rpmCommandActive = 0;
                } else {
                    g_takeoffMode = g_climbMode = 0;
                    state->auto_takeoff_power_active = 0;
                }
            } else if (!state->auto_takeoff_power_active && g_previousTakeoffPower) {
                g_takeoffMode = g_climbMode = 0;
            }
        }
        if (state->airspeed_hold || state->mach_hold) {
            g_takeoffMode = g_climbMode = 0;
            state->auto_takeoff_power_active = 0;
            HoldAirspeed(state);
        } else if (state->auto_throttle_rpm_available) {
            bool run = !state->sim_on_ground || g_takeoffMode;
            if (!run) {
                // The original skips the remaining three reads for counts >= 2.
                unsigned rpm = state->eng1.n2_rpm;
                if (state->number_of_engines < 2) {
                    rpm = max(rpm, state->eng2.n2_rpm);
                    rpm = max(rpm, state->eng3.n2_rpm);
                    rpm = max(rpm, state->eng4.n2_rpm);
                }
                run = ((rpm * g_n1Scale) >> 16) >= g_groundRpmThreshold;
            }
            if (run) {
                SelectTargetRpm(state);
                HoldEngineRpm(state);
            }
        }
    }
    g_previousTakeoffPower = state->auto_takeoff_power_active;
    g_previousTakeoffMode = g_takeoffMode;
    g_previousClimbMode = g_climbMode;
}

// Original: SIM1.sim 0x22011c8c
// FUNCTION: SIM1 0x22011c8c
void SelectTargetRpm(GLOBAL* state)
{
    if (g_takeoffMode) {
        if (!g_previousTakeoffMode)
            g_targetRpm = g_takeoffRpm;
    } else if (g_climbMode) {
        if (!g_previousClimbMode)
            g_targetRpm = g_takeoffRpm;
    } else {
        unsigned short setting = (unsigned short)(state->landme_vars.beam_direction + 32767);
        state->rpm_hold_var = setting * 360;
        g_targetRpm = state->rpm_hold_var * g_inverse65535;
    }
}

// Original: SIM1.sim 0x22011cfa
// FUNCTION: SIM1 0x22011cfa
void HoldAirspeed(GLOBAL* state)
{
    if (!g_autopilotInhibit) {
        if (g_contactState == 2)
            return;
        SyncHoldSpeeds(state);
        if (state->mach_hold || state->airspeed_hold) {
            int target;
            if (state->mach_hold) {
                target = RoundControl((long)state->mach_hold_var * g_inverse65535 *
                                      g_speedOfSound * g_feetPerSecondToKnots);
            } else {
                target = state->airspeed_hold_var >> 16;
            }
            if (state->mach_hold || !state->indicated_aspd) {
                g_conversion.speed = target;
                g_conversion.value = RoundControl(TrueToIndicated(g_conversion.speed));
                target = g_conversion.value;
            }
            g_speedError = target - (state->airspeed_indicated >> 7);
            __asm {
                mov esi, offset g_speedController
                fild g_speedError
                call EvaluateController
                fistp g_controllerOutput
                fwait
            }
            g_throttleChange = min(g_controllerOutput, g_throttleIncreaseLimit);
            g_rpmLimited = 0;
            if (g_throttleChange >= 0) {
                unsigned limit = (g_maximumRpm << 16) / g_n1Scale;
                // The fourth comparison includes equality in retail.
                if (state->eng1.n2_rpm > limit || state->eng2.n2_rpm > limit ||
                    state->eng3.n2_rpm > limit || state->eng4.n2_rpm >= limit) {
                    g_rpmLimited = 1;
                    HoldEngineRpm(state);
                }
            }
            if (!g_rpmLimited) {
                ApplyThrottleChange(state);
                return;
            }
        }
    }
    g_speedController.sum = g_speedController.fineSum = 0.0;
}

// Original: SIM1.sim 0x22011f89
// FUNCTION: SIM1 0x22011f89
void SyncHoldSpeeds(GLOBAL* state)
{
    if (state->mach_hold) {
        double speed = (long)state->mach_hold_var * g_inverse65535 * g_speedOfSound * g_feetPerSecondToKnots;
        if (state->indicated_aspd) {
            g_conversion.speed = speed;
            speed = TrueToIndicated(g_conversion.speed);
        }
        state->airspeed_hold_var = RoundControl(speed * g_scale65535);
    } else {
        double speed = (long)state->airspeed_hold_var * g_inverse65535;
        if (state->indicated_aspd) {
            g_conversion.speed = speed;
            speed = IndicatedToTrue(g_conversion.speed);
        }
        state->mach_hold_var = RoundControl(speed * g_knotsToFeetPerSecond / g_speedOfSound * g_scale65535);
    }
}

// Original: SIM1.sim 0x2201201f
// FUNCTION: SIM1 0x2201201f
void HoldEngineRpm(GLOBAL* state)
{
    if (g_rpmLimited)
        g_targetRpm = g_maximumRpm;
    else if (!g_takeoffMode && !g_climbMode && !g_rpmCommandActive) {
        g_rpmController.sum = g_rpmController.fineSum = 0.0;
        return;
    }
    // Both FILD word operands here are signed, unlike the lever scaling.
    __asm {
        mov edi, state
        fld g_targetRpm
        fild word ptr [edi]GLOBAL.eng1.n2_rpm
        fild g_n1Scale
        fmulp st(1), st
        fmul g_inverse65535
        fsubp st(1), st
        fst g_rpmError
        mov esi, offset g_rpmController
        call EvaluateController
        fistp g_controllerOutput
        fwait
    }
    g_throttleChange = min(g_controllerOutput, g_throttleIncreaseLimit);
    ApplyThrottleChange(state);
}
