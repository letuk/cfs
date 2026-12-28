#include "autopilot.h"
#include "controls/controls.h"
#include "dynamics/airdata.h"
#include "dynamics/units.h"
#include "ground/contact.h"

extern unsigned g_rawPitch, g_rawBank;
extern int g_previousLandMe, g_previousAutopilot;

// GLOBAL: SIM1 0x2202013f
double g_heightCeiling = 32747.0;

// Reconstruction helper for the two manual control channels.
static inline void ReleaseControl(ControlInput* inputs)
{
    inputs[1].weight = 8192;
    inputs[2].mode = -1;
    inputs[2].value = 0;
}

// Original: SIM1.sim 0x22010e27
// FUNCTION: SIM1 0x22010e27
void UpdateAutopilot()
{
    GLOBAL* state = ImportTable.global;
    double height = g_heightAboveGround * g_feetToPosition * g_scale256;
    g_autopilotHeight = RoundControl(min(height, g_heightCeiling));
    ReleaseControl(g_aileronInputs);
    // Private SIM1 calls inherit the shared state through EDI.
    __asm {
        mov edi, state
        call BeginLanding
        call LimitAutopilotRate
    }

    if ((state->landme_vars.landme_autopilot_engaged && state->land_me) ||
        (!state->pp_elect && state->autop_master &&
         (state->heading_lock | state->apr_hold | state->nav1_lock | state->bc_hold |
          state->wing_leveler | state->att_hold | state->altit_lock | state->gs_hold))) {
        __asm {
            mov edi, state
            call UpdateGuidance
        }
    } else {
        if (!state->pp_elect) {
            __asm {
                mov edi, state
                call UpdateYawDamper
                call UpdateAutoThrottle
            }
        }
        g_commandPitch = (short)(g_rawPitch >> 16);
        g_commandBank = (short)(g_rawBank >> 16);
    }

    bool landingEnded = g_previousLandMe && !state->land_me;
    bool disconnected = g_previousAutopilot && !state->autop_master;
    if (landingEnded || disconnected) {
        if (!landingEnded)
            ((WarningNotifications*)ImportTable.remaining[7].linkage)->set(8, 0);
        ReleaseControl(g_aileronInputs);
        ReleaseControl(g_rudderInputs);
        ((TrimLinkage*)ImportTable.remaining[2].linkage)->resetRoll(0);
        ((TrimLinkage*)ImportTable.remaining[2].linkage)->resetYaw(0);
    }
    g_previousAutopilot = state->autop_master;
    g_previousLandMe = state->land_me;
}

// Original: SIM1.sim 0x220110a7
// FUNCTION: SIM1 0x220110a7
__declspec(naked) void UpdateGuidance()
{
    UpdateBeamDistance();
    SelectAutopilotModes();

    // The branch at 0x220110b1 tests the inherited EDI directly. Both
    // routes rejoin with EDI live for the attitude controllers.
    __asm {
        cmp [edi]GLOBAL.landme_vars.landme_autopilot_engaged, 0
        je navigation
    }
    SetLandingEngineControls();
    UpdateBeamCourse();
    UpdateLandingGlide();
    UpdateLandingFlare();
    UpdateLandingRudder();
    UpdateLandingBank();
    RestoreLandingControls();
    UpdateLandingConfiguration();
    __asm jmp attitude

navigation:
    UpdateApproachFlare();
    UpdateCourse();
    UpdateGlideSlope();
    UpdateAutoThrottle();

attitude:
    UpdateAltitudeCommand();
    UpdateHeadingCommand();
    LimitLandingAttitude();
    UpdateBankControl();
    UpdatePitchControl();
    UpdateYawDamper();
    __asm ret
}
