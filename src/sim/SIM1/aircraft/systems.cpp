#include "module/events.h"
#include "autopilot/autopilot.h"
#include "controls/actuators.h"
#include "dynamics/payload.h"
#include "dynamics/tables.h"
#include "engine/runtime.h"
#include "fuel/tanks.h"
#include "aircraft/parameters.h"

extern int g_useLocalEngines, g_coolingType, g_rawPitchElevator;
extern unsigned g_legacyPropellerDiameter;
extern double g_legacyPropellerInertia, g_inchesToFeet;
extern double g_propellerInertia, g_propellerRatio, g_propellerDiameter;
extern double g_positiveElevatorTravel, g_trimTravel, g_rawPitchTrim, g_trimSensitivity;
extern double g_gearPosition[3], g_gearTarget[3], g_inverse16384;
extern double g_liftSlope;
extern AircraftCurve<47> g_liftByAlpha;

void InitializeCylinderCycle();
void ReadAttitude();

// GLOBAL: SIM1 0x220238a0
AircraftData g_defaultAircraftData;
// GLOBAL: SIM1 0x22023120
ActuatorSource g_actuatorSource1;
// GLOBAL: SIM1 0x220230e0
ActuatorSource g_actuatorSource2;
// GLOBAL: SIM1 0x22023100
ActuatorSource g_actuatorSource3;
// GLOBAL: SIM1 0x22023140
ActuatorSource g_actuatorSource4;

// Original: SIM1.sim 0x220156e0
// FUNCTION: SIM1 0x220156e0
void InitializeAircraftSystems()
{
    GLOBAL* state = ImportTable.global;
    g_engines[0] = &g_engine1;
    g_sharedEngines[0] = &state->eng1;
    g_engines[1] = &g_engine2;
    g_sharedEngines[1] = &state->eng2;
    g_engines[2] = &g_engine3;
    g_sharedEngines[2] = &state->eng3;
    g_engines[3] = &g_engine4;
    g_sharedEngines[3] = &state->eng4;
    if (g_useLocalEngines) {
        g_engine1.magneto1 = state->eng1.lf_mag;
        g_engine1.magneto2 = state->eng1.rt_mag;
        g_engine2.magneto1 = state->eng2.lf_mag;
        g_engine2.magneto2 = state->eng2.rt_mag;
        g_engine3.magneto1 = state->eng3.lf_mag;
        g_engine3.magneto2 = state->eng3.rt_mag;
        g_engine4.magneto1 = state->eng4.lf_mag;
        g_engine4.magneto2 = state->eng4.rt_mag;
    }
    if (g_coolingType == 1) {
        g_engine1.coolantLevel = 1.0;
        g_engine2.coolantLevel = 1.0;
        g_engine3.coolantLevel = 1.0;
        g_engine4.coolantLevel = 1.0;
    }
    g_actuatorSources[0] = &g_actuatorSource1;
    g_actuatorSources[1] = &g_actuatorSource2;
    g_actuatorSources[2] = &g_actuatorSource3;
    g_actuatorSources[3] = &g_actuatorSource4;
    ConfigureTanks();

    if (state->ac_category == 0 || state->ac_category == 2) {
        const Curve* lift = (const Curve*)&g_liftByAlpha;
        double atTenDegrees = LookupCurve(lift, 0.17452006980802792);
        g_liftSlope = (atTenDegrees - LookupCurve(lift, 0.0)) * 5.73;
    }
    g_trimSensitivity = g_rawPitchElevator / g_trimTravel -
        (g_trimTravel * g_rawPitchTrim + g_positiveElevatorTravel * g_rawPitchElevator) /
        (g_trimTravel * g_positiveElevatorTravel);

    g_aircraft.surfaces = 0;
    g_aircraft.state = g_aircraft.defaultState;
    g_aircraft.state[0] = g_aircraft.state[1] = g_aircraft.state[2] = 0;
    g_aircraft.state[6] = g_aircraft.state[14] = g_aircraft.state[30] = 0;
    g_aircraft.state[33] = g_aircraft.state[34] = 0;
    g_aircraft.data = &g_defaultAircraftData;
    g_defaultAircraftData.referenceSpeedKnots = g_referenceSpeedKnots;
    g_defaultAircraftData.loads = 0;
    g_aircraft.controlsEnabled = 1;

    if (!g_useLocalEngines) {
        g_propellerInertia = g_legacyPropellerInertia;
        g_propellerRatio = 1.0;
        g_propellerDiameter = g_legacyPropellerDiameter * g_inchesToFeet;
    } else {
        InitializeCylinderCycle();
    }

    if (state->retractable_gear) {
        g_gearPosition[0] = g_gearTarget[0] = state->gear_pos1 >= 16383 ?
            1.0 : state->gear_pos1 * g_inverse16384;
        g_gearPosition[1] = g_gearTarget[1] = state->gear_pos2 >= 16383 ?
            1.0 : state->gear_pos2 * g_inverse16384;
        g_gearPosition[2] = g_gearTarget[2] = state->gear_pos3 >= 16383 ?
            1.0 : state->gear_pos3 * g_inverse16384;
    } else {
        g_gearPosition[0] = g_gearPosition[1] = g_gearPosition[2] = 1.0;
        g_gearTarget[0] = g_gearTarget[1] = g_gearTarget[2] = 1.0;
    }
}

// Original: SIM1.sim 0x2200f280
// FUNCTION: SIM1 0x2200f280
void StartAircraft()
{
    GLOBAL* state = ImportTable.global;
    RegisterControls();
    InitializeBankLimits();
    InitializeAircraftSystems();
    ReadAttitude();

    unsigned mask = 1;
    if (state->number_of_engines >= 2) mask |= 2;
    if (state->number_of_engines >= 3) mask |= 4;
    if (state->number_of_engines >= 4) mask |= 8;
    state->engine_control_select = mask;
}
