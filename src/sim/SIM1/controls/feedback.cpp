#include "module/state.h"
#include "dynamics/airdata.h"
#include "dynamics/aerodynamics.h"
#include "dynamics/coefficients.h"
#include "dynamics/motion.h"
#include "controls.h"
#include "dynamics/conversion.h"

// GLOBAL: SIM1 0x22025b08
double g_elevatorForceFactor;
// GLOBAL: SIM1 0x22026680
double g_trimForceFactor;
// GLOBAL: SIM1 0x22024c50
double g_alphaForceFactor;
// GLOBAL: SIM1 0x22025c38
double g_elevatorForceScale;
// GLOBAL: SIM1 0x220266a8
double g_pitchForceGain;
// GLOBAL: SIM1 0x22021a60
double g_pitchForceBias;
// GLOBAL: SIM1 0x2201d408
double g_pitchBiasScale = 6.0;
// GLOBAL: SIM1 0x22025ac8
double g_aileronForceFactor;
// GLOBAL: SIM1 0x22024aa8
double g_aileronForceScale;
// GLOBAL: SIM1 0x22024328
double g_rollForceGain;
// GLOBAL: SIM1 0x2201d410
double g_rollForce;
// GLOBAL: SIM1 0x2201d418
double g_pitchForce;
// GLOBAL: SIM1 0x2201d420
double g_filteredRollForce;
// GLOBAL: SIM1 0x2201d428
double g_filteredPitchForce;
// GLOBAL: SIM1 0x2201d430
double g_forceResponse = 7.0;

// Reconstruction-only helper. The hand-written x87 sequences at 0x220066e4
// and 0x22006741 use FCHS/FISTP with the current rounding mode. A VC5
// integer cast calls _ftol and truncates instead.
static short ForceInput(double force)
{
    __asm {
        fld force
        fchs
        fistp dword ptr g_conversion
        fwait
    }
    return g_conversion.low;
}

// Original: SIM1.sim 0x22006610
// FUNCTION: SIM1 0x22006610
void UpdateControlForces()
{
    // Event 1 receives a 48-byte stack region. Only the first two
    // words are read as 32-bit flags by this routine.
    int status[12];
    SimulatorOutput* output = (SimulatorOutput*)ImportTable.remaining[2].linkage;
    output->set(1, (LPARAM)status);
    if (!status[0] || !status[1]) {
        g_elevatorInputs[0].mode = -1;
        g_elevatorInputs[0].weight = 0;
        g_aileronInputs[0].mode = -1;
        g_aileronInputs[0].weight = 0;
        return;
    }

    GLOBAL* state = ImportTable.global;
    double forces[2];
    if (state->ac_category == 1) {
        forces[0] = forces[1] = 0.0;
    } else {
        g_elevatorInputs[0].mode = 1;
        g_elevatorInputs[0].weight = 819;
        g_aileronInputs[0].mode = 1;
        g_aileronInputs[0].weight = 819;

        double pitch = g_elevator * g_elevatorForceFactor + g_elevatorTrim * g_trimForceFactor +
                       g_angleOfAttack * g_alphaForceFactor;
        g_pitchForce = pitch * g_pressureArea * g_elevatorForceScale / (int)g_wingArea *
                       g_pitchForceGain + g_pitchForceBias * g_pitchBiasScale;
        g_elevatorInputs[0].value = ForceInput(g_pitchForce);
        state->elev_pos = MixControlInputs(g_elevatorInputs);

        g_rollForce = (g_leftAileron + g_rightAileron) * g_half * g_aileronForceFactor *
                      g_pressureArea * g_aileronForceScale / (int)g_wingArea * g_rollForceGain;
        g_aileronInputs[0].value = ForceInput(g_rollForce);
        state->ailer_pos = MixControlInputs(g_aileronInputs);

        g_filteredRollForce += (g_rollForce - g_filteredRollForce) * g_forceResponse * g_stepSeconds;
        forces[0] = g_filteredRollForce;
        g_filteredPitchForce += (g_pitchForce - g_filteredPitchForce) * g_forceResponse * g_stepSeconds;
        forces[1] = g_filteredPitchForce;
    }
    output = (SimulatorOutput*)ImportTable.remaining[2].linkage;
    output->set(3, (LPARAM)forces);
}
