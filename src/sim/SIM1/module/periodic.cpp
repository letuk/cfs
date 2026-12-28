#include "state.h"
#include "controls/controls.h"
#include "ground/contact.h"

extern double g_airForward, g_inverse128, g_knotsToFeetPerSecond;
extern int g_stepTicks;

void UpdateTurbulence();
void UpdateAmmeter();
unsigned short UpdateLegacyPistons();
unsigned UpdateTurbines();

// GLOBAL: SIM1 0x2201d9d0
int g_turbulenceCountdown = 6;

// Original: SIM1.sim 0x2200f442
// FUNCTION: SIM1 0x2200f442
void UpdateDisabledGroundState()
{
    // The register-based routine uses incoming BX at 0x2200f464.
    // VC5 cannot express this implicit input as a C++ argument.
    unsigned short fraction;
    __asm mov fraction, bx
    unsigned whole = UpdateGroundAttitude();
    GLOBAL* state = ImportTable.global;
    if (state->sim_disabled) {
        // The original tests the sign after subtracting the signed
        // 16.16 clearance from EDX:BX, including the low-word borrow.
        unsigned clearance = state->static_cg_to_ground;
        unsigned borrow = fraction < (unsigned short)clearance;
        state->sim_on_ground = (int)(whole - ((int)clearance >> 16) - borrow) < 0;
    }
}

// Original: SIM1.sim 0x2200f41d
// FUNCTION: SIM1 0x2200f41d
void UpdateDisabledControls()
{
    g_stepTicks = 0x1555;
    UpdateLandingGear();
    UpdateFlaps();
    UpdateSpoilers();
    UpdateDisabledGroundState();
}

// Original: SIM1.sim 0x2200f3d7
// FUNCTION: SIM1 0x2200f3d7
void UpdatePeriodicEnvironment()
{
    GLOBAL* state = ImportTable.global;
    if (state->sim_disabled) {
        g_airForward = (long)state->airspeed_true * g_inverse128 * g_knotsToFeetPerSecond;
        UpdateDisabledControls();
    } else if (--g_turbulenceCountdown == 0) {
        g_turbulenceCountdown = 6;
        UpdateTurbulence();
    }
}

// Original: SIM1.sim 0x22010cf0
// FUNCTION: SIM1 0x22010cf0
void UpdatePeriodicSystems(unsigned, unsigned)
{
    GLOBAL* state = ImportTable.global;
    UpdateAmmeter();
    if (state->fs_clamp || state->pause_flag)
        return;

    UpdatePeriodicEnvironment();
    switch (state->engine_type) {
    case 0: UpdateLegacyPistons(); break;
    case 1: UpdateTurbines(); break;
    }
}
