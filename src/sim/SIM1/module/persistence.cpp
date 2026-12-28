#include <fs6/fs6api.h>
#include "dynamics/units.h"
#include "module/persistence.h"
#include "events.h"
#include "dynamics/motion.h"
#include "dynamics/airdata.h"

extern short g_alphaUnits, g_incidenceUnits;
void UpdateAngleFunctions();
int RoundControl(double value);

// GLOBAL: SIM1 0x22021be4
int g_discardFlightState;

// The loader carries this record between module instances via GLOBAL::sim_state_ptr.
struct SavedMotion {
    double pitch, bank, heading;
    double bodyPitchRate, bodyBankRate, bodyHeadingRate;
    double bodyX, bodyY, bodyZ, dynamicPressure;
    unsigned height, onGround;
    double pitchAccel, bankAccel, headingAccel;
    double accelX, accelY, accelZ;
    double worldPitchRate, worldBankRate, worldHeadingRate;
    double worldX, worldY, worldZ, airframeIce;
};
typedef char CheckSavedMotion[sizeof(SavedMotion) == 0xc0 &&
    offsetof(SavedMotion, height) == 0x50 && offsetof(SavedMotion, airframeIce) == 0xb8 ? 1 : -1];

// Original: SIM1.sim 0x2200f170
// FUNCTION: SIM1 0x2200f170
short GetAirVectorAngle(double forward, double vertical)
{
    FlightUtilities* utilities = (FlightUtilities*)ImportTable.remaining[8].linkage;
    int x = RoundControl(forward * g_scale65535);
    int y = RoundControl(vertical * g_scale65535);
    return (short)(0x4000 - utilities->angle(x, y));
}

// Original: SIM1.sim 0x22014c40
// FUNCTION: SIM1 0x22014c40
void RefreshFlightAngles()
{
    UpdateAngleFunctions();
    g_alphaUnits = (short)(g_incidenceUnits - GetAirVectorAngle(g_airForward, g_airVertical));
}

// Original: SIM1.sim 0x220147f0
// FUNCTION: SIM1 0x220147f0
void StoreMotion(SavedMotion* state)
{
    state->pitch = g_pitch;
    state->bank = g_bank;
    state->heading = g_heading;
    state->bodyPitchRate = g_bodyPitchRate;
    state->bodyBankRate = g_bodyBankRate;
    state->bodyHeadingRate = g_bodyHeadingRate;
    state->bodyX = g_bodyX;
    state->bodyY = g_bodyY;
    state->bodyZ = g_bodyZ;
    state->dynamicPressure = g_dynamicPressure;
    double height = g_heightAboveGround * g_feetToPosition * g_scale256;
    state->height = (unsigned)min(height, 32747.0);
    state->onGround = ImportTable.global->sim_on_ground;
    state->pitchAccel = g_pitchAccel;
    state->bankAccel = g_bankAccel;
    state->headingAccel = g_headingAccel;
    state->accelX = g_accelX;
    state->accelY = g_accelY;
    state->accelZ = g_accelZ;
    state->worldPitchRate = g_worldPitchRate;
    state->worldBankRate = g_worldBankRate;
    state->worldHeadingRate = g_worldHeadingRate;
    state->worldX = g_worldX;
    state->worldY = g_worldY;
    state->worldZ = g_worldZ;
    state->airframeIce = g_airframeIce;
}

// Original: SIM1.sim 0x220149f0
// FUNCTION: SIM1 0x220149f0
void RestoreMotion(const SavedMotion* state)
{
    g_pitch = state->pitch;
    g_bank = state->bank;
    g_heading = state->heading;
    g_rawPitch = (unsigned)(g_pitch * g_scale65535 * g_angleUnitsPerRadian);
    g_rawBank = (unsigned)(g_bank * g_scale65535 * g_angleUnitsPerRadian);
    g_rawHeading = (unsigned)(g_heading * g_scale65535 * g_angleUnitsPerRadian);
    g_bodyPitchRate = state->bodyPitchRate;
    g_bodyBankRate = state->bodyBankRate;
    g_bodyHeadingRate = state->bodyHeadingRate;
    g_bodyX = state->bodyX;
    g_bodyY = state->bodyY;
    g_bodyZ = state->bodyZ;
    g_dynamicPressure = state->dynamicPressure;
    g_heightAboveGround = state->height * g_positionToFeet * g_inverse256;
    ImportTable.global->sim_on_ground = (unsigned char)state->onGround;
    g_pitchAccel = state->pitchAccel;
    g_bankAccel = state->bankAccel;
    g_headingAccel = state->headingAccel;
    g_accelX = state->accelX;
    g_accelY = state->accelY;
    g_accelZ = state->accelZ;
    g_worldPitchRate = state->worldPitchRate;
    g_worldBankRate = state->worldBankRate;
    g_worldHeadingRate = state->worldHeadingRate;
    g_worldX = state->worldX;
    g_worldY = state->worldY;
    g_worldZ = state->worldZ;
    g_airframeIce = state->airframeIce;
    RefreshFlightAngles();
}

// Original: SIM1.sim 0x220146e0
// FUNCTION: SIM1 0x220146e0
void LoadSimulatorState()
{
    if (ImportTable.global->sim_state_ptr) {
        RestoreMotion((const SavedMotion*)ImportTable.global->sim_state_ptr);
        ((FS6API*)ImportTable.api.linkage)->memory_free(&ImportTable.global->sim_state_ptr);
    } else {
        LoadFlightVariables(0);
        LoadEngineVariables(0);
        LoadFuelVariables(0);
    }
}

// Original: SIM1.sim 0x22014730
// FUNCTION: SIM1 0x22014730
void SaveSimulatorState()
{
    if (ImportTable.global->sim_state_ptr)
        ((FS6API*)ImportTable.api.linkage)->memory_free(&ImportTable.global->sim_state_ptr);
    if (!g_discardFlightState) {
        ((FS6API*)ImportTable.api.linkage)->memory_alloc(1, sizeof(SavedMotion),
            &ImportTable.global->sim_state_ptr, 1);
        StoreMotion((SavedMotion*)ImportTable.global->sim_state_ptr);
    }
}

// Original: SIM1.sim 0x22014790
// FUNCTION: SIM1 0x22014790
void HandleFlightEvent(unsigned event, unsigned value)
{
    void* file = (void*)value;
    switch (event) {
    case 0x25:
        LoadFlightVariables(file);
        LoadEngineVariables(file);
        LoadFuelVariables(file);
        break;
    case 0x26:
        SaveFlightVariables(file);
        SaveEngineVariables(file);
        SaveFuelVariables(file);
        break;
    case 0x37:
        g_discardFlightState = 1;
        break;
    }
}
