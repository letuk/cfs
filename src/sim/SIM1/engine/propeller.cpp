#include <math.h>
#include "runtime.h"
#include "dynamics/airdata.h"
#include "dynamics/motion.h"
#include "dynamics/tables.h"

extern double g_rpmToRadians, g_inverse65535, g_scale65535, g_angleUnitsPerRadian;
extern double g_degreesPerRadian, g_propellerRatio, g_propellerInertia, g_propellerDiameter;
extern double g_airDensity;
extern int g_systemFlag;

// GLOBAL: SIM1 0x22024afc
int g_propellerEnabled;
// GLOBAL: SIM1 0x220214e0
double g_propellerOmega;
// GLOBAL: SIM1 0x2201d920
double g_radiansToRpm = 9.549296586;
// GLOBAL: SIM1 0x22024b48
double g_fixedPitch;
// GLOBAL: SIM1 0x22024318
double g_minGovernedRpm;
// GLOBAL: SIM1 0x220261e0
double g_governorGain;
// GLOBAL: SIM1 0x22026518
double g_maxPitch;
// GLOBAL: SIM1 0x22026728
double g_minPitch;
// GLOBAL: SIM1 0x220253a0
PropellerGrid<171> g_powerGrid;
// GLOBAL: SIM1 0x22024e40
PropellerGrid<169> g_efficiencyGrid;
// GLOBAL: SIM1 0x220261b8
double g_staticBlendSpeed;
// GLOBAL: SIM1 0x22027720
double g_absorbedPower;
// GLOBAL: SIM1 0x22027728
double g_propellerAcceleration;
// GLOBAL: SIM1 0x22027730
double g_advanceRatio;
// GLOBAL: SIM1 0x22027738
double g_forwardThrust;
// GLOBAL: SIM1 0x22027740
double g_propellerRps;
// GLOBAL: SIM1 0x22027748
double g_propellerEfficiency;
// GLOBAL: SIM1 0x22027750
double g_powerCoefficient;
// GLOBAL: SIM1 0x22027758
double g_bladeIncidence;
// GLOBAL: SIM1 0x22027760
double g_propellerRadius;
// GLOBAL: SIM1 0x22027768
double g_governorTarget;
// GLOBAL: SIM1 0x22027770
double g_diskArea;
// GLOBAL: SIM1 0x22027778
double g_excessPower;
// GLOBAL: SIM1 0x22027780
double g_staticThrust;

// GLOBAL: SIM1 0x2201d630
AircraftCurve<13> g_thrustPerHorsepower = {13, {
    {1, 7.5}, {1.5, 6.5}, {2, 5.9}, {2.5, 5.5}, {3, 5.2}, {4, 4.7},
    {5, 4.4}, {6, 4.0}, {8, 3.7}, {10, 3.3}, {20, 2.6}, {30, 2.0}, {40, 1.8}
}};
// GLOBAL: SIM1 0x2201d708
AircraftCurve<5> g_staticSpeedFactor = {5, {
    {0, 1.0}, {20, 0.91}, {40, 0.82}, {60, 0.74}, {80, 0.66}
}};

// Original: SIM1.sim 0x2200dc90
// FUNCTION: SIM1 0x2200dc90
void ReadPropellerSpeed(const ENG* shared, RuntimeEngine*)
{
    double scaledSpeed = shared->n2_rpm * g_rpmScale * g_rpmToRadians;
    g_propellerOmega = scaledSpeed * g_inverse65535 / g_propellerRatio;
}

// Original: SIM1.sim 0x2200dcd0
// FUNCTION: SIM1 0x2200dcd0
void ComputePropeller(RuntimeEngine* engine)
{
    const double epsilon = 1.0e-7;
    const double pi = 3.14159265359;
    g_propellerRps = g_propellerOmega * (1.0 / (2.0 * pi));
    g_propellerRadius = g_half * g_propellerDiameter;
    if (fabs(g_propellerRps) > epsilon && fabs(g_airForward) > epsilon)
        g_advanceRatio = g_airForward / (g_propellerRps * g_propellerDiameter);
    else if (fabs(g_airForward) > epsilon)
        g_advanceRatio = 999.0;
    else
        g_advanceRatio = 0.0;

    g_bladeIncidence = engine->bladeAngle - atan2(g_airForward, g_propellerOmega * g_propellerRadius * 0.75);
    switch (ImportTable.global->prop_adv_sel) {
    case 0:
        engine->bladeAngle = g_fixedPitch;
        break;
    case 1:
    case 2:
        g_governorTarget = ((g_ratedRpm - g_minGovernedRpm) * engine->propeller + g_minGovernedRpm) *
                           g_rpmToRadians;
        engine->bladeAngle += (g_propellerOmega * g_propellerRatio - g_governorTarget) *
                              g_governorGain * g_stepSeconds;
        engine->bladeAngle = max(min(engine->bladeAngle, g_maxPitch), g_minPitch);
        break;
    }

    g_powerCoefficient = LookupGrid((const Grid*)&g_powerGrid, g_advanceRatio,
                                    g_degreesPerRadian * engine->bladeAngle);
    g_absorbedPower = pow(g_propellerRadius * g_two, 5.0) * pow(g_propellerRps, 3.0) *
                      g_powerCoefficient * g_airDensity;
    g_excessPower = engine->shaftPower - g_absorbedPower;
    if (g_propellerOmega > epsilon || g_propellerOmega < -epsilon)
        g_propellerAcceleration = g_excessPower / g_propellerOmega / g_propellerInertia;
    else
        g_propellerAcceleration = 0.0;
    g_propellerAcceleration += engine->auxiliaryTorque / g_propellerInertia;
    if (g_systemFlag)
        g_propellerAcceleration = -g_propellerOmega / g_stepSeconds;
    g_propellerOmega += g_propellerAcceleration * g_stepSeconds;
    engine->rpm = g_propellerOmega * g_radiansToRpm * g_propellerRatio;

    if (fabs(g_airForward) < epsilon) {
        g_forwardThrust = 0.0;
    } else {
        g_propellerEfficiency = LookupGrid((const Grid*)&g_efficiencyGrid, g_advanceRatio,
                                          g_degreesPerRadian * engine->bladeAngle);
        g_forwardThrust = g_propellerEfficiency * g_absorbedPower / g_airForward;
    }

    if (g_airForward < g_staticBlendSpeed) {
        g_diskArea = g_propellerRadius * g_propellerRadius * pi;
        double thrust = LookupCurve((const Curve*)&g_thrustPerHorsepower,
                                    g_absorbedPower * (1.0 / 550.0) / g_diskArea) *
                        engine->shaftPower * (1.0 / 550.0);
        g_staticThrust = LookupCurve((const Curve*)&g_staticSpeedFactor, g_airForward) * thrust;
        engine->thrust = (g_staticBlendSpeed - g_airForward) * g_staticThrust / g_staticBlendSpeed +
                         (g_airForward / g_staticBlendSpeed) * g_forwardThrust;
    } else {
        engine->thrust = g_forwardThrust;
    }
}

// Original: SIM1.sim 0x2200e190
// FUNCTION: SIM1 0x2200e190
void ComputeSlipstream(RuntimeEngine* engine)
{
    double thrust = max(engine->thrust, 0.0);
    double area = g_propellerDiameter * g_propellerDiameter * 0.7853981633975;
    engine->slipstream = sqrt(thrust / (2.0 * area * g_airDensity) - g_airForward * g_airForward * -0.25);
    engine->slipstream -= g_airForward * 0.5;
}

// Original: SIM1.sim 0x2200e0f0
// FUNCTION: SIM1 0x2200e0f0
void PublishPropeller(ENG* shared, const RuntimeEngine* engine)
{
    shared->thrust_lbs = (long)engine->thrust;
    if (engine->rpm >= 0.0) {
        shared->n2_rpm = (unsigned short)(engine->rpm / g_rpmScale * g_scale65535);
        shared->n1_rpm = (unsigned short)(engine->rpm / g_rpmScale * g_scale65535);
    } else {
        shared->n2_rpm = 0;
        shared->n1_rpm = 0;
    }
    shared->blade_angle_pdeg = (unsigned short)(engine->bladeAngle * g_angleUnitsPerRadian);
    shared->induced_velocity = engine->slipstream;
}

// Original: SIM1.sim 0x2200dc10
// FUNCTION: SIM1 0x2200dc10
void UpdatePropellers()
{
    if (g_propellerEnabled) {
        for (int i = 0; i < ImportTable.global->number_of_engines; ++i) {
            ReadPropellerSpeed(g_sharedEngines[i], g_engines[i]);
            ComputePropeller(g_engines[i]);
            ComputeSlipstream(g_engines[i]);
            PublishPropeller(g_sharedEngines[i], g_engines[i]);
        }
    }
}
