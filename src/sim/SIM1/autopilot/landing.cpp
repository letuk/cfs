#include "autopilot.h"
#include "controls/controls.h"
#include "dynamics/airdata.h"
#include "dynamics/motion.h"
#include "dynamics/conversion.h"
#include "ground/contact.h"

extern int g_flareEnabled, g_flareArmed, g_speedError, g_stepTicks;
extern short g_savedLandingTrim, g_shortStepTicks;
extern double g_forwardGroundSpeed, g_feetToMeters, g_scale65535, g_leftBrake, g_rightBrake;
extern Controller g_speedController;

// GLOBAL: SIM1 0x2201ffde
short g_sinkVelocity;
// GLOBAL: SIM1 0x2201ffe0
short g_targetSinkVelocity;
// GLOBAL: SIM1 0x2202002c
short g_flareIntegral;
// GLOBAL: SIM1 0x2202002e
short g_flareResponse;
// GLOBAL: SIM1 0x2202010f
int g_flareHeight = 2996160;
// GLOBAL: SIM1 0x22020117
int g_flareTouchdown;
// GLOBAL: SIM1 0x2202011b
int g_flareStopped;
// GLOBAL: SIM1 0x2202011f
unsigned g_flareSpeed = 12800;
// GLOBAL: SIM1 0x22020123
unsigned g_rolloutSpeed = 7040;
// GLOBAL: SIM1 0x22020127
unsigned g_stopSpeed = 640;
// GLOBAL: SIM1 0x2202012b
double g_flareGain = 2.0;
// GLOBAL: SIM1 0x22020133
double g_flareStep;
// GLOBAL: SIM1 0x2202013b
int g_flareThrottle;

// Reconstruction helper for the two identical signed fixed-point stop checks.
static inline bool AtRest()
{
    g_conversion.value = RoundControl(g_forwardGroundSpeed * g_feetToMeters * g_scale65535);
    short high = (short)(g_conversion.value >> 16);
    unsigned short low = (unsigned short)g_conversion.low;
    return high == 0 ? low <= 512 : high < 0 && low >= 65024;
}

// Original: SIM1.sim 0x220121e7
// FUNCTION: SIM1 0x220121e7
void UpdateLandingConfiguration()
{
    GLOBAL* state;
    __asm mov state, edi

    if (!state->landme_vars.landme_autopilot_engaged)
        return;

    if (state->landme_vars.airspeed_set != -1 && !g_autopilotInhibit && g_contactState != 2) {
        g_speedError = (unsigned short)state->landme_vars.airspeed_set - (state->airspeed_indicated >> 7);
        __asm {
            mov esi, offset g_speedController
            fild g_speedError
            call EvaluateController
            fistp g_controllerOutput
            fwait
        }
        int throttle = state->eng1.throttle_lvr_pos + g_controllerOutput;
        if (throttle >= 16383 || throttle <= 0) {
            throttle = max(0, min(throttle, 16383));
            g_speedController.sum = g_speedController.fineSum = 0.0;
        }
        state->eng1.throttle_lvr_pos = state->eng2.throttle_lvr_pos =
            state->eng3.throttle_lvr_pos = state->eng4.throttle_lvr_pos = (short)throttle;
    }
    if (state->landme_vars.flaps_set != -1)
        state->flaps_handle_pos = (unsigned short)state->landme_vars.flaps_set;
    if (state->gear_type == 1 && state->landme_vars.gear_set != (long)state->gear_handle_pos &&
        !state->sim_on_ground) {
        state->gear_handle_pos = state->landme_vars.gear_set;
        ((WarningNotifications*)ImportTable.remaining[7].linkage)->set(20, 0);
    }
}

// Reconstruction helper for signed 16-bit saturating arithmetic.
static inline short Saturate(int value)
{
    if (value > 32767)
        return 32767;
    if (value < -32768)
        return -32767;
    return (short)value;
}

// Original: SIM1.sim 0x220126e3
// FUNCTION: SIM1 0x220126e3
void UpdateLandingFlare()
{
    GLOBAL* state;
    __asm mov state, edi

    int clearance = g_autopilotHeight - state->static_cg_to_ground;
    int height = (int)(((unsigned __int64)max(clearance, 0) * 0x68fe) >> 29);
    bool flare = height < 50 && (short)state->landme_vars.beam_incline < 0;
    if (flare && !g_autopilotInhibit) {
        flare = !state->landme_vars.landing_complete && state->landme_vars.landme_autopilot_engaged;
        if (flare) {
            g_conversion.value = RoundControl(g_worldY * g_feetToMeters * g_scale65535);
            int descent = -(int)((__int64)g_conversion.value * 0x5770a >> 32);
            flare = descent > height;
        }
    }
    if (!flare) {
        g_flareIntegral = g_flareResponse = g_autopilotInhibit = 0;
        return;
    }
    int reduction = (Saturate(-state->eng1.throttle_lvr_pos) * 5120) >> 16;
    state->eng1.throttle_lvr_pos = Saturate(state->eng1.throttle_lvr_pos + reduction);
    state->eng2.throttle_lvr_pos = state->eng1.throttle_lvr_pos;
    if (g_contactState == 2) {
        if (AtRest()) {
            state->landme_vars.landing_complete = 1;
            g_leftBrake = g_rightBrake = 0.0;
        } else {
            int change = (int)((unsigned __int64)(unsigned)g_stepTicks * 2000 >> 15);
            g_conversion.value = RoundControl(g_leftBrake * g_scale16383);
            // The comparison with 10000 at 0x2201281f falls through on both paths.
            g_conversion.low = (short)(g_conversion.value + change);
            g_leftBrake = g_rightBrake = g_conversion.low * g_inverse16384;
        }
    }

    g_targetSinkVelocity = (short)(((6 - height) * 0x4ccd) >> 15);
    g_sinkVelocity = (short)RoundControl(g_worldY);
    short error = (short)((g_sinkVelocity - g_targetSinkVelocity) * 3);
    g_flareIntegral = Saturate(g_flareIntegral + ((error * g_shortStepTicks) >> 15));
    g_flareResponse = Saturate((short)(error * 10) + g_flareIntegral);
    g_commandPitch = max((short)(g_flareResponse * 8), -2730);
    g_autopilotInhibit = 1;
}

// Reconstruction helper for the four lever updates at 0x22012a26-0x22012abb.
// FISTP stores a signed word directly. A double temporary before rounding
// would lose the low bits of the interpolated lever position.
static void MoveFlareThrottle(ENG& engine)
{
    __asm {
        mov eax, engine
        fild g_flareThrottle
        fisub [eax]ENG.throttle_lvr_pos
        fmul g_flareStep
        fiadd [eax]ENG.throttle_lvr_pos
        fistp [eax]ENG.throttle_lvr_pos
    }
}

// Original: SIM1.sim 0x22012934
// FUNCTION: SIM1 0x22012934
void UpdateApproachFlare()
{
    GLOBAL* state;
    __asm mov state, edi

    if (!g_flareEnabled || !g_flareArmed || g_autopilotHeight > g_flareHeight)
        return;
    g_autopilotInhibit = 1;
    g_commandPitch = -5460;
    if ((unsigned)g_contactState >= 2) {
        g_flareTouchdown = 1;
        if (state->airspeed_indicated <= g_stopSpeed) {
            g_flareStopped = 1;
            g_flareArmed = 0;
            state->eng1.throttle_lvr_pos = 0;
            state->eng2.throttle_lvr_pos = 0;
            state->eng3.throttle_lvr_pos = 0;
            state->eng4.throttle_lvr_pos = 0;
        }
    }
    if (g_flareTouchdown)
        g_flareThrottle = state->airspeed_indicated <= g_rolloutSpeed ? 0 : state->throttle_lower_limit;
    else if (state->airspeed_indicated >= g_flareSpeed)
        g_flareThrottle = 0;
    else
        return;

    g_flareStep = g_flareGain * g_stepSeconds;
    MoveFlareThrottle(state->eng1);
    if (state->number_of_engines >= 2)
        MoveFlareThrottle(state->eng2);
    if (state->number_of_engines >= 3)
        MoveFlareThrottle(state->eng3);
    if (state->number_of_engines >= 4)
        MoveFlareThrottle(state->eng4);
}

// Original: SIM1.sim 0x22012f85
// FUNCTION: SIM1 0x22012f85
__declspec(naked) void SetLandingEngineControls()
{
    // Private EDI entry called directly by the landing dispatcher.
    __asm {
        mov [edi]GLOBAL.eng1.mixture_lvr_pos, 16383
        mov [edi]GLOBAL.eng1.propeller_lvr_pos, 16383
        mov [edi]GLOBAL.eng1.starter, 3
        ret
    }
}

// Original: SIM1.sim 0x22012fa1
// FUNCTION: SIM1 0x22012fa1
void RestoreLandingControls()
{
    GLOBAL* state;
    __asm mov state, edi

    if (state->landme_vars.landme_autopilot_engaged && (int)g_groundContacts >= 3 && AtRest()) {
        state->elvtrm_pos = state->elvtrm_ind = g_savedLandingTrim;
        ((TrimLinkage*)ImportTable.remaining[2].linkage)->trim(0);
        g_aileronInputs[2].value = 0;
        state->yoke_pos_x = 0;
        g_rudderInputs[2].value = 0;
        state->rudped_pos = 0;
    }
}
