#include "module/state.h"
#include "dynamics/tables.h"
#include "dynamics/aerodynamics.h"
#include "dynamics/coefficients.h"
#include "dynamics/motion.h"
#include "controls.h"
#include "autopilot/autopilot.h"
#include "dynamics/payload.h"

extern double g_dynamicPressure, g_radiansPerDegree;
extern double g_aileronTrim, g_rudderTrim;

// GLOBAL: SIM1 0x2201d118
AircraftCurve<9> g_controlResponse = {9, {
    {-16384, -16384}, {-12288, -10240}, {-8192, -5120}, {-4096, -2048},
    {0, 0}, {4096, 2048}, {8192, 5120}, {12288, 10240}, {16384, 16384}
}};

// GLOBAL: SIM1 0x2201d378
ControlInput g_aileronInputs[6] = {
    {-1}, {1, 0, 8192}, {-1, 0, 8192}, {-1}, {-1}, {0}
};
// GLOBAL: SIM1 0x2201d3a8
ControlInput g_rudderInputs[6] = {
    {-1}, {1, 0, 8192}, {-1, 0, 8192}, {-1}, {-1}, {0}
};
// GLOBAL: SIM1 0x2201d3d8
ControlInput g_elevatorInputs[6] = {
    {-1}, {1, 0, 8192}, {-1, 0, 8192}, {-1}, {-1}, {0}
};
// GLOBAL: SIM1 0x2201d858
double g_inverse16384 = 1.0 / 16384.0;
// GLOBAL: SIM1 0x22021268
double g_previousElevator;
// GLOBAL: SIM1 0x22021270
double g_previousLeftAileron;
// GLOBAL: SIM1 0x22021278
double g_previousRightAileron;
// GLOBAL: SIM1 0x22021280
double g_previousRudder;
// GLOBAL: SIM1 0x22025ec8
double g_trimTravel;
// GLOBAL: SIM1 0x22024dc8
double g_positiveElevatorTravel;
// GLOBAL: SIM1 0x22026268
double g_negativeElevatorTravel;
// GLOBAL: SIM1 0x220261e8
double g_positiveAileronTravel;
// GLOBAL: SIM1 0x22027468
double g_negativeAileronTravel;
// GLOBAL: SIM1 0x22024c58
double g_rudderTravel;
// GLOBAL: SIM1 0x22026080
AircraftCurve<5> g_elevatorByPressure;
// GLOBAL: SIM1 0x22026200
AircraftCurve<5> g_rudderByPressure;
// GLOBAL: SIM1 0x22026620
AircraftCurve<5> g_aileronByPressure;
// GLOBAL: SIM1 0x2201d110
double g_actuatorLimit = 10.0;

// Original: SIM1.sim 0x2200683b
// FUNCTION: SIM1 0x2200683b
short MixControlInputs(const ControlInput* input)
{
    short overrideValue = 32767;
    int total = 0, weights = 0;
    for (; input->mode; ++input) {
        if (input->mode == -1)
            continue;
        if (input->mode == 2) {
            overrideValue = input->value;
        } else {
            weights += input->weight;
            total += input->value * input->weight;
        }
    }
    short average = (short)(total / weights);
    return overrideValue == 32767 ? average : overrideValue;
}


// Original: SIM1.sim 0x22001550
// FUNCTION: SIM1 0x22001550
void UpdateElevatorInput()
{
    g_elevatorInputs[1].value = (short)LookupCurve((const Curve*)&g_controlResponse,
                                                     ImportTable.global->yoke_pos_y);
    ImportTable.global->elev_pos = MixControlInputs(g_elevatorInputs);
}

// Original: SIM1.sim 0x220015f0
// FUNCTION: SIM1 0x220015f0
void UpdateRudderInput()
{
    g_rudderInputs[1].value = (short)LookupCurve((const Curve*)&g_controlResponse,
                                                     ImportTable.global->rudped_pos);
    if (ImportTable.global->auto_coord && !ImportTable.global->sim_on_ground)
        g_rudderInputs[1].value = (short)(g_rudderInputs[1].value * 0.1);
    ImportTable.global->rudder_pos = MixControlInputs(g_rudderInputs);
}

// Original: SIM1.sim 0x220015a0
// FUNCTION: SIM1 0x220015a0
void UpdateAileronInput()
{
    g_aileronInputs[1].value = (short)LookupCurve((const Curve*)&g_controlResponse,
                                                     ImportTable.global->yoke_pos_x);
    ImportTable.global->ailer_pos = MixControlInputs(g_aileronInputs);
}

// Original: SIM1.sim 0x22001760
// FUNCTION: SIM1 0x22001760
void AdjustAileronTrim(int command)
{
    if (command == 1)
        g_aileronTrim -= g_radiansPerDegree * -0.4;
    else if (command == 2)
        g_aileronTrim -= g_radiansPerDegree * 0.4;
    g_aileronTrim = max(min(g_aileronTrim, 10.0), -10.0);
}

// Original: SIM1.sim 0x22001810
// FUNCTION: SIM1 0x22001810
void AdjustRudderTrim(int command)
{
    if (command == 1)
        g_rudderTrim -= g_radiansPerDegree * -0.4;
    else if (command == 2)
        g_rudderTrim -= g_radiansPerDegree * 0.4;
    g_rudderTrim = max(min(g_rudderTrim, 10.0), -10.0);
}

// Original: SIM1.sim 0x22002ba0
// FUNCTION: SIM1 0x22002ba0
void UpdateControlDeflections()
{
    g_previousElevator = g_elevator;
    g_previousLeftAileron = g_leftAileron;
    g_previousRightAileron = g_rightAileron;
    g_previousRudder = g_rudder;

    GLOBAL* state = ImportTable.global;
    g_elevatorTrim = state->elvtrm_pos * g_trimTravel * g_inverse16384;
    if (state->elev_pos > 0)
        g_elevator = g_positiveElevatorTravel * g_inverse16384 * state->elev_pos;
    else
        g_elevator = g_negativeElevatorTravel * g_inverse16384 * state->elev_pos;
    if (state->ailer_pos > 0) {
        g_leftAileron = g_positiveAileronTravel * g_inverse16384 * state->ailer_pos;
        g_rightAileron = g_negativeAileronTravel * g_inverse16384 * state->ailer_pos;
    } else {
        g_leftAileron = g_negativeAileronTravel * g_inverse16384 * state->ailer_pos;
        g_rightAileron = g_positiveAileronTravel * g_inverse16384 * state->ailer_pos;
    }
    g_rudder = state->rudder_pos * g_rudderTravel * g_inverse16384;
    g_elevator *= LookupCurve((const Curve*)&g_elevatorByPressure, g_dynamicPressure);
    g_rudder *= LookupCurve((const Curve*)&g_rudderByPressure, g_dynamicPressure);
    double scale = LookupCurve((const Curve*)&g_aileronByPressure, g_dynamicPressure);
    g_leftAileron *= scale;
    g_rightAileron *= scale;

    double authority = 1.0 - g_elevatorInputs[0].weight * (-1.0 / 8192.0);
    g_elevator *= authority;
    g_leftAileron *= authority;
    g_rightAileron *= authority;
}

// Original: SIM1.sim 0x22002dc0
// FUNCTION: SIM1 0x22002dc0
double MoveActuator(double position, double target, double seconds, double factor, double travel)
{
    if (position != target && factor < g_actuatorLimit) {
        if (position < target) {
            position += travel * g_stepSeconds / (factor * seconds);
            if (position >= target)
                position = target;
        } else {
            position -= travel * g_stepSeconds / (factor * seconds);
            if (position <= target)
                position = target;
        }
    }
    return position;
}

// Original: SIM1.sim 0x22002e30
// FUNCTION: SIM1 0x22002e30
void UpdateControlIndicators()
{
    ImportTable.global->yoke_ind_x = ImportTable.global->ailer_pos;
    ImportTable.global->yoke_ind_y = ImportTable.global->elev_pos;
    ImportTable.global->rudped_ind = ImportTable.global->rudder_pos;
}

// GLOBAL: SIM1 0x22021288
short g_savedYokeY;
// GLOBAL: SIM1 0x2202128c
short g_savedYokeX;
// GLOBAL: SIM1 0x22021290
short g_savedPedals;
// GLOBAL: SIM1 0x22021294
short g_savedThrottle1;
// GLOBAL: SIM1 0x22021298
short g_savedThrottle2;
// GLOBAL: SIM1 0x2202129c
short g_savedThrottle3;
// GLOBAL: SIM1 0x220212a0
short g_savedThrottle4;
// GLOBAL: SIM1 0x220212a4
unsigned long g_savedGearHandle;
// GLOBAL: SIM1 0x220212a8
unsigned long g_savedFlapHandle;

// Original: SIM1.sim 0x22002e70
// FUNCTION: SIM1 0x22002e70
void SaveControlInputs()
{
    GLOBAL* state = ImportTable.global;
    g_savedYokeY = state->yoke_pos_y;
    g_savedYokeX = state->yoke_pos_x;
    g_savedPedals = state->rudped_pos;
    g_savedThrottle1 = state->eng1.throttle_lvr_pos;
    if (state->number_of_engines > 1)
        g_savedThrottle2 = state->eng2.throttle_lvr_pos;
    if (state->number_of_engines > 2)
        g_savedThrottle3 = state->eng3.throttle_lvr_pos;
    if (state->number_of_engines > 3)
        g_savedThrottle4 = state->eng4.throttle_lvr_pos;
    g_savedGearHandle = state->gear_handle_pos;
    g_savedFlapHandle = state->flaps_handle_pos;
}

// Original: SIM1.sim 0x22001670
// FUNCTION: SIM1 0x22001670
void RestoreDisabledControls()
{
    AircraftState* aircraft;
    if (GetAircraftState(&aircraft) || !aircraft || aircraft->controlsEnabled)
        return;

    ImportTable.global->yoke_pos_y = 0;
    ImportTable.global->yoke_pos_x = 0;
    ImportTable.global->rudped_pos = 0;
    ImportTable.global->eng1.throttle_lvr_pos = g_savedThrottle1;
    if (ImportTable.global->number_of_engines > 1)
        ImportTable.global->eng2.throttle_lvr_pos = g_savedThrottle2;
    if (ImportTable.global->number_of_engines > 2)
        ImportTable.global->eng3.throttle_lvr_pos = g_savedThrottle3;
    if (ImportTable.global->number_of_engines > 3)
        ImportTable.global->eng4.throttle_lvr_pos = g_savedThrottle4;

    // Both stores at 0x22001738 and 0x22001749 use the saved gear handle
    // and offset +0xbe8. The saved flap handle is not restored here.
    ImportTable.global->gear_handle_pos = g_savedGearHandle;
    ImportTable.global->gear_handle_pos = g_savedGearHandle;
}

// Original: SIM1.sim 0x22001500
// FUNCTION: SIM1 0x22001500
void UpdateControls()
{
    UpdateAutopilot();
    RestoreDisabledControls();
    UpdateElevatorInput();
    UpdateAileronInput();
    UpdateRudderInput();
    UpdateControlDeflections();
    UpdateControlForces();
    UpdateActuatorSupply();
    UpdateSpoilers();
    UpdateFlaps();
    UpdateLandingGear();
    UpdateAutoBrakes();
    UpdateControlIndicators();
    SaveControlInputs();
}

// Original: SIM1.sim 0x220068aa
// FUNCTION: SIM1 0x220068aa
void MixElevatorCommand(short elevator)
{
    g_elevatorInputs[1].value = elevator;
    ImportTable.global->elev_pos = MixControlInputs(g_elevatorInputs);
}
