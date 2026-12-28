#include "state.h"
#include "dynamics/payload.h"

extern "C" {
// GLOBAL: SIM1 0x2201d000
__declspec(dllexport) SimulatorImports ImportTable = {
    { 1, 0 }, 2, 0,
    {
        { 23, 0 }, { 4, 0 }, { 16, 0 }, { 44, 0 }, { 14, 0 },
        { 3, 0 }, { 32, 0 }, { 39, 0 }, { 20, 0 }, { 10, 0 }, { 0, 0 }
    }
};
}

// Original: SIM1.sim 0x220154a0
// FUNCTION: SIM1 0x220154a0
void SetPosition(PositionComponent latitude, PositionComponent longitude,
                 PositionComponent altitude)
{
    // Only the upper 48 bits of each component are replaced.
    ImportTable.state->position[0].whole = latitude.whole;
    ImportTable.state->position[0].fraction = latitude.fraction;
    ImportTable.state->position[1].whole = longitude.whole;
    ImportTable.state->position[1].fraction = longitude.fraction;
    ImportTable.state->position[2].whole = altitude.whole;
    ImportTable.state->position[2].fraction = altitude.fraction;
}

// GLOBAL: SIM1 0x220267e0
AircraftState g_aircraft;

// Original: SIM1.sim 0x220168a0
// FUNCTION: SIM1 0x220168a0
int GetAircraftState(AircraftState** state)
{
    *state = &g_aircraft;
    return 0;
}
