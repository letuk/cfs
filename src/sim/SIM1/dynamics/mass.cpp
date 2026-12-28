#include "module/state.h"
#include "fuel/tanks.h"
#include "motion.h"
#include "payload.h"

#include "rotation.h"
extern double g_inverse256;

// GLOBAL: SIM1 0x220246a4
unsigned g_emptyWeight;
// GLOBAL: SIM1 0x22021a58
double g_airframeIce;
// GLOBAL: SIM1 0x220218d0
double g_iceWeight;
// GLOBAL: SIM1 0x2201d958
double g_gravity = 32.174;
// GLOBAL: SIM1 0x220226c0
double g_fuelPitchMoment;
// GLOBAL: SIM1 0x220226c8
double g_fuelBankMoment;
// GLOBAL: SIM1 0x220226d0
double g_fuelHeadingMoment;

extern double g_bankInertia, g_pitchInertia, g_headingInertia, g_productInertia;
extern double g_gravityX, g_gravityY, g_gravityZ, g_positionToFeet, g_dynamicPressure;
extern unsigned g_mass;

// GLOBAL: SIM1 0x22024c60
unsigned g_emptyBankInertia;
// GLOBAL: SIM1 0x22024c6c
unsigned g_emptyPitchInertia;
// GLOBAL: SIM1 0x22024ca4
unsigned g_emptyHeadingInertia;
// GLOBAL: SIM1 0x22024c68
unsigned g_emptyProductInertia;
// GLOBAL: SIM1 0x22021a1c
unsigned g_weight;
// GLOBAL: SIM1 0x22022e00
double g_loadPitchMoment;
// GLOBAL: SIM1 0x22022e08
double g_loadBankMoment;
// GLOBAL: SIM1 0x22022e10
double g_loadHeadingMoment;
// GLOBAL: SIM1 0x220218c8
double g_loadDrag;

// Original: SIM1.sim 0x22007e70
// FUNCTION: SIM1 0x22007e70
void UpdateAirframeIce()
{
    GLOBAL* state = ImportTable.global;
    if (state->ambient_temp_degC * g_inverse256 <= 0.0 && state->realism_sense * 0.01 > 0.0) {
        if (state->inside_a_cloud && state->in_cloud_charact == 1)
            g_airframeIce -= g_stepSeconds * state->realism_sense * -0.00001;
        else
            g_airframeIce -= g_stepSeconds * 0.0005;
    } else if (g_airframeIce > 0.0)
        g_airframeIce -= g_stepSeconds * 0.002;
    else
        g_airframeIce = 0.0;

    if (g_airframeIce < 0.0)
        g_airframeIce = 0.0;
    if (g_airframeIce > 4.0)
        g_airframeIce = 4.0;
    g_iceWeight = g_emptyWeight * g_airframeIce * 0.0139;
}

// Original: SIM1.sim 0x22018a40
// FUNCTION: SIM1 0x22018a40
void AddTankMass(const TANK* tank, const double* position, double* weight, unsigned* inertia)
{
    double pounds = tank->level * (1.0 / (128.0 * 65535.0)) * tank->capacity *
                    (ImportTable.global->fuel_wgt_per_gal * (1.0 / 256.0));
    *weight += pounds;
    double mass = pounds / g_gravity;
    double xx = position[0] * position[0];
    double yy = position[1] * position[1];
    double zz = position[2] * position[2];
    inertia[0] += (unsigned)((xx + yy) * mass);
    inertia[1] += (unsigned)((zz + yy) * mass);
    inertia[2] += (unsigned)((zz + xx) * mass);

    double x = 0.0, y = 0.0, z = -pounds;
    TransformVector(&x, &y, &z, g_rotation);
    g_fuelPitchMoment += x * position[1] - z * position[2];
    g_fuelBankMoment += z * position[0] - y * position[1];
    g_fuelHeadingMoment += y * position[2] - x * position[0];
}

// Original: SIM1.sim 0x220187f0
// FUNCTION: SIM1 0x220187f0
void AddStationMass(const LoadConfiguration* loads, const LoadStation* station,
                    const StationState* state, double* weight, unsigned* inertia)
{
    double pounds = 0.0;
    unsigned exposed = 0;
    for (unsigned i = 0; i < station->groupCount; ++i) {
        unsigned count = state->counts[i];
        pounds += count * station->unitWeight;
        if (station->kind == 2 || (station->kind == 3 && station->typeIndex < loads->typeCount &&
                                  loads->types[station->typeIndex].category != 43))
            exposed += count;
    }

    *weight += pounds;
    double mass = pounds / g_gravity;
    double lateral = station->position[1] * g_positionToFeet;
    double height = station->position[2] * g_positionToFeet;
    double forward = station->position[0] * g_positionToFeet;
    inertia[0] += (unsigned)((lateral * lateral + height * height) * mass);
    inertia[1] += (unsigned)((forward * forward + height * height) * mass);
    inertia[2] += (unsigned)((forward * forward + lateral * lateral) * mass);

    double x = 0.0, y = 0.0, z = -pounds;
    TransformVector(&x, &y, &z, g_rotation);
    g_loadPitchMoment += x * height - z * forward;
    g_loadBankMoment += z * lateral - y * height;
    g_loadHeadingMoment += y * forward - x * lateral;
    if (exposed) {
        double drag = 0.047 * g_dynamicPressure;
        if (exposed > 1)
            drag *= exposed * 0.75;
        g_loadDrag += drag;
        g_loadHeadingMoment += drag * lateral;
    }
}

// Original: SIM1.sim 0x220183e0
// FUNCTION: SIM1 0x220183e0
void UpdateMassProperties()
{
    double weight = g_emptyWeight + g_iceWeight;
    g_bankInertia = g_emptyBankInertia;
    g_pitchInertia = g_emptyPitchInertia;
    g_headingInertia = g_emptyHeadingInertia;
    g_productInertia = g_emptyProductInertia;

    double fuel = 0.0;
    unsigned fuelInertia[3] = {0, 0, 0};
    g_fuelPitchMoment = 0.0;
    g_fuelBankMoment = 0.0;
    g_fuelHeadingMoment = 0.0;
    AddTankMass(&ImportTable.global->fuel_tanks.center, g_center.position, &fuel, fuelInertia);
    AddTankMass(&ImportTable.global->fuel_tanks.center2, g_center2.position, &fuel, fuelInertia);
    AddTankMass(&ImportTable.global->fuel_tanks.center3, g_center3.position, &fuel, fuelInertia);
    AddTankMass(&ImportTable.global->fuel_tanks.left_main, g_leftMain.position, &fuel, fuelInertia);
    AddTankMass(&ImportTable.global->fuel_tanks.right_main, g_rightMain.position, &fuel, fuelInertia);
    AddTankMass(&ImportTable.global->fuel_tanks.left_aux, g_leftAux.position, &fuel, fuelInertia);
    AddTankMass(&ImportTable.global->fuel_tanks.right_aux, g_rightAux.position, &fuel, fuelInertia);
    AddTankMass(&ImportTable.global->fuel_tanks.left_tip, g_leftTip.position, &fuel, fuelInertia);
    AddTankMass(&ImportTable.global->fuel_tanks.right_tip, g_rightTip.position, &fuel, fuelInertia);
    AddTankMass(&ImportTable.global->fuel_tanks.external1, g_external1.position, &fuel, fuelInertia);
    AddTankMass(&ImportTable.global->fuel_tanks.external2, g_external2.position, &fuel, fuelInertia);
    weight += fuel;
    g_bankInertia += fuelInertia[0];
    g_pitchInertia += fuelInertia[1];
    g_headingInertia += fuelInertia[2];

    const LoadConfiguration* loads = g_aircraft.data->loads;
    const StationState* state = g_aircraft.stations;
    double payload = 0.0;
    unsigned loadInertia[3] = {0, 0, 0};
    g_loadPitchMoment = 0.0;
    g_loadBankMoment = 0.0;
    g_loadHeadingMoment = 0.0;
    g_loadDrag = 0.0;
    if (state && loads) {
        const LoadStation* station = loads->stations;
        for (unsigned i = 0; i < loads->stationCount; ++i)
            AddStationMass(loads, station++, state++, &payload, loadInertia);
        weight += payload;
        g_bankInertia += loadInertia[0];
        g_pitchInertia += loadInertia[1];
        g_headingInertia += loadInertia[2];
    }

    g_weight = (unsigned)weight;
    g_mass = (unsigned)(weight / g_gravity);
    g_gravityX = -weight * g_sinBank * g_cosPitch;
    g_gravityY = -weight * g_cosBank * g_cosPitch;
    g_gravityZ = weight * g_sinPitch;
}
