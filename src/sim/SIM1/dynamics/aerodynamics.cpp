#include "module/state.h"
#include "engine/runtime.h"
#include "aerodynamics.h"
#include "motion.h"

// GLOBAL: SIM1 0x22021560
double g_lift;
// GLOBAL: SIM1 0x22021568
double g_drag;
// GLOBAL: SIM1 0x22021570
double g_totalThrust;
// GLOBAL: SIM1 0x22021888
double g_pressureArea;
// GLOBAL: SIM1 0x22021380
double g_sideRateScale;
// GLOBAL: SIM1 0x220213b0
double g_iceDragCoefficient;
// GLOBAL: SIM1 0x22021900
double g_rudder;
// GLOBAL: SIM1 0x22021920
double g_leftSpoiler;
// GLOBAL: SIM1 0x22021928
double g_rightSpoiler;
// GLOBAL: SIM1 0x22021ac8
double g_baseDrag;
// GLOBAL: SIM1 0x22021ad0
double g_flapDragCoefficient;
// GLOBAL: SIM1 0x22021ad8
double g_gearDragCoefficient;
// GLOBAL: SIM1 0x22021ae0
double g_spoilerDragCoefficient;
// GLOBAL: SIM1 0x22021ae8
double g_additionalDrag;
// GLOBAL: SIM1 0x22021b10
double g_inducedDrag;
// GLOBAL: SIM1 0x22021ba8
double g_sideRudder;
// GLOBAL: SIM1 0x22021bb0
double g_sideBankRate;
// GLOBAL: SIM1 0x22021bb8
double g_sideHeadingRate;
// GLOBAL: SIM1 0x22021bc0
double g_sideBeta;
// GLOBAL: SIM1 0x220278c0
double g_rightFlapDrag;
// GLOBAL: SIM1 0x22027900
double g_leftFlapDrag;
// GLOBAL: SIM1 0x22027930
double g_rudderEffectiveness;

extern double g_gearPosition[3], g_leftFlap, g_rightFlap, g_airframeIce, g_loadDrag;
extern double g_windBankRate, g_windHeadingRate, g_sideslip;
extern double g_aeroX, g_aeroY, g_aeroZ;

// Original: SIM1.sim 0x22007220
// FUNCTION: SIM1 0x22007220
void ComputeDrag()
{
    double gear = (g_gearPosition[2] + g_gearPosition[1]) * 0.333333 -
                  g_gearPosition[0] * -0.333334;
    double spoiler = (g_rightSpoiler + g_leftSpoiler) * g_half;
    g_rightFlapDrag = g_rightFlap * g_half * g_flapDragCoefficient;
    g_leftFlapDrag = g_leftFlap * g_half * g_flapDragCoefficient;
    g_drag = (gear * g_gearDragCoefficient + spoiler * g_spoilerDragCoefficient +
              g_iceDragCoefficient * g_airframeIce + g_rightFlapDrag + g_leftFlapDrag +
              g_inducedDrag + g_additionalDrag + g_baseDrag) * g_pressureArea + g_loadDrag;
}

// Original: SIM1.sim 0x220072f0
// FUNCTION: SIM1 0x220072f0
void ComputeSideForce()
{
    g_aeroX = (g_rudderEffectiveness * g_rudder * g_sideRudder + g_sideslip * g_sideBeta) *
              g_pressureArea + (g_windBankRate * g_sideBankRate +
              g_windHeadingRate * g_sideHeadingRate) * g_sideRateScale;
}

// Original: SIM1.sim 0x22007350
// FUNCTION: SIM1 0x22007350
void SumEngineThrust()
{
    g_totalThrust = 0.0;
    for (unsigned i = 0; i < ImportTable.global->number_of_engines; ++i)
        g_totalThrust += g_engines[i]->thrust;
}

// Original: SIM1.sim 0x22007d20
// FUNCTION: SIM1 0x22007d20
void ResolveLiftAndDrag()
{
    g_aeroZ = g_totalThrust - g_cosAlpha * g_drag + g_sinAlpha * g_lift;
    g_aeroY = g_sinAlpha * g_drag + g_cosAlpha * g_lift;
}

// Original: SIM1.sim 0x220011a0
// FUNCTION: SIM1 0x220011a0
void ComputeAerodynamics()
{
    ComputeTailPressure();
    ComputeWingAngles();
    UpdateCoefficients();
    ComputeAeroScales();
    ComputeLift();
    ComputeDrag();
    SumEngineThrust();
    ComputeSideForce();
    ResolveLiftAndDrag();
    ComputePitchMoment();
    ComputeBankMoment();
    ComputeHeadingMoment();
}
