#include "module/state.h"
#include "aerodynamics.h"
#include "engine/runtime.h"
#include "units.h"
#include "motion.h"
#include "airdata.h"
#include "tables.h"
#include "aircraft/parameters.h"

extern double g_knotsToFeetPerSecond;
extern double g_gearPosition[3], g_leftFlap, g_rightFlap;
extern double g_sideslip, g_alphaRate, g_windPitchRate, g_windBankRate, g_windHeadingRate;
extern double g_fuelPitchMoment, g_fuelBankMoment, g_fuelHeadingMoment;
extern double g_loadPitchMoment, g_loadBankMoment, g_loadHeadingMoment;
extern double g_aeroPitch, g_aeroBank, g_aeroHeading;
extern short g_stallAngleUnits, g_liftOffsetUnits;

// GLOBAL: SIM1 0x22024360
AircraftCurve<47> g_pitchByAlpha;
// GLOBAL: SIM1 0x22021b18
double g_pitchElevator;
// GLOBAL: SIM1 0x22021b20
double g_pitchTrim;
// GLOBAL: SIM1 0x22021b28
double g_pitchRateCoefficient;
// GLOBAL: SIM1 0x22021b30
double g_pitchBias;
// GLOBAL: SIM1 0x22021b38
double g_pitchAlphaRate;
// GLOBAL: SIM1 0x22021b40
double g_pitchIncidence;
// GLOBAL: SIM1 0x22021b48
double g_rollBankRate;
// GLOBAL: SIM1 0x22021b50
double g_rollLeftAileron;
// GLOBAL: SIM1 0x22021b58
double g_rollRightAileron;
// GLOBAL: SIM1 0x22021b60
double g_rollHeadingRate;
// GLOBAL: SIM1 0x22021b68
double g_rollRudder;
// GLOBAL: SIM1 0x22021b70
double g_rollBeta;
// GLOBAL: SIM1 0x22021b78
double g_yawBankRate;
// GLOBAL: SIM1 0x22021b80
double g_yawBeta;
// GLOBAL: SIM1 0x22021b88
double g_yawRudder;
// GLOBAL: SIM1 0x22021b90
double g_yawAileron;
// GLOBAL: SIM1 0x22021b98
double g_yawHeadingRate;
// GLOBAL: SIM1 0x22021ba0
double g_yawAsymmetry;
// GLOBAL: SIM1 0x220218f0
double g_leftAileron;
// GLOBAL: SIM1 0x220218f8
double g_rightAileron;
// GLOBAL: SIM1 0x22021908
double g_elevatorTrim;
// GLOBAL: SIM1 0x22021910
double g_aileronTrim;
// GLOBAL: SIM1 0x22021918
double g_rudderTrim;
// GLOBAL: SIM1 0x22021af0
double g_leftOuterDrag;
// GLOBAL: SIM1 0x22021af8
double g_leftInnerDrag;
// GLOBAL: SIM1 0x22021b00
double g_rightInnerDrag;
// GLOBAL: SIM1 0x22021b08
double g_rightOuterDrag;
// GLOBAL: SIM1 0x220237c0
double g_pitchGear;
// GLOBAL: SIM1 0x220237c8
double g_pitchTailRate;
// GLOBAL: SIM1 0x22023708
double g_pitchFlap;
// GLOBAL: SIM1 0x220259d8
double g_pitchSpoiler;
// GLOBAL: SIM1 0x220237a8
double g_pitchTailControl;
// GLOBAL: SIM1 0x220218a0
double g_tailPressure;
// GLOBAL: SIM1 0x22024230
double g_rollSpoiler;
// GLOBAL: SIM1 0x220241e0
double g_rollTrim;
// GLOBAL: SIM1 0x2201d438
double g_fullWingEffectiveness = 4.0;
// GLOBAL: SIM1 0x22025f28
double g_propellerRatio;
// GLOBAL: SIM1 0x220275e8
double g_propellerInertia;
// GLOBAL: SIM1 0x22024208
double g_gyroPitchScale;
// GLOBAL: SIM1 0x22025a68
double g_gyroYawScale;
// GLOBAL: SIM1 0x22024678
double g_yawTailRate;
// GLOBAL: SIM1 0x22025b80
double g_yawTailControl;
// GLOBAL: SIM1 0x22027648
double g_yawTrimScale;
// GLOBAL: SIM1 0x220262f8
double g_propellerDiameter;
// GLOBAL: SIM1 0x220266b0
double g_asymmetricThrustArm;
// GLOBAL: SIM1 0x2201d918
double g_rpmToRadians = 0.1047197551;

// Original: SIM1.sim 0x220073b0
// FUNCTION: SIM1 0x220073b0
void ComputePitchMoment()
{
    double bias = g_pressureAreaChord * g_pitchBias;
    double tail = 0.0;
    double curve = LookupCurve((const Curve*)&g_pitchByAlpha, g_angleOfAttack);
    double elevatorFactor = (g_rightElevatorEffectiveness + g_leftElevatorEffectiveness) * 0.5;
    double elevator = g_elevator * g_pressureAreaChord * g_pitchElevator * elevatorFactor;
    double rate = g_pitchDampingScale * g_windPitchRate * g_pitchRateCoefficient;
    double alphaRate = g_pitchDampingScale * g_alphaRate * g_pitchAlphaRate;
    double incidence = g_pressureAreaChord * g_radiansPerAngleUnit * g_pitchIncidence * g_liftOffsetUnits;
    double trim = g_elevatorTrim * g_pressureAreaChord * g_pitchTrim;
    double gear = (g_gearPosition[2] + g_gearPosition[1] + g_gearPosition[0]) *
                  g_pressureAreaChord * g_pitchGear * 0.33333;
    double flap = (g_rightFlap + g_leftFlap) * g_pressureAreaChord * g_half * g_pitchFlap;
    double spoiler = (g_rightSpoiler + g_leftSpoiler) * g_pressureAreaChord * g_half * g_pitchSpoiler;

    GLOBAL* state = ImportTable.global;
    double gyro = 0.0;
    if (state->engine_type == 0 && !state->auto_coord && state->realism_sense) {
        for (int i = 0; i < state->number_of_engines; ++i)
            gyro -= g_engines[i]->rpm / g_propellerRatio * g_bodyHeadingRate * g_rpmToRadians *
                    g_propellerInertia * g_gyroPitchScale * state->realism_sense * -0.01;
        if (g_propellerRatio < 0.0)
            gyro = -gyro;
    }

    double thrust = g_engine1.thrust * g_engine1.verticalArm;
    if (state->number_of_engines >= 2)
        thrust += g_engine2.thrust * g_engine2.verticalArm;
    if (state->number_of_engines >= 3)
        thrust += g_engine3.thrust * g_engine3.verticalArm;
    if (state->number_of_engines >= 4)
        thrust += g_engine4.thrust * g_engine4.verticalArm;

    if (g_angleOfAttack < g_half * 3.14159265359 && g_angleOfAttack > g_half * -3.14159265359) {
        tail = (g_tailPitchScale * g_windPitchRate * g_pitchTailRate +
                (g_elevator - g_radiansPerAngleUnit * g_liftOffsetUnits) * (g_wingArea * g_chordInches) *
                g_tailPressure * g_pitchTailControl * elevatorFactor) * g_cosAlpha * g_cosAlpha;
    }
    g_aeroPitch = tail + thrust + gyro + gear + spoiler + flap + trim + incidence +
                  alphaRate + rate + elevator + curve * g_pressureAreaChord + bias +
                  g_fuelPitchMoment + g_loadPitchMoment;
}

// Original: SIM1.sim 0x22007720
// FUNCTION: SIM1 0x22007720
void ComputeBankMoment()
{
    double controls = g_rudderEffectiveness * g_rudder * g_rollRudder +
                      (g_leftSpoiler - g_rightSpoiler) * g_rollSpoiler +
                      g_rightAileronEffectiveness * g_rightAileron * g_rollRightAileron +
                      g_leftAileronEffectiveness * g_leftAileron * g_rollLeftAileron +
                      g_aileronEffectiveness * g_aileronTrim * g_rollTrim + g_sideslip * g_rollBeta;
    double damping = (g_windBankRate * g_rollBankRate + g_windHeadingRate * g_rollHeadingRate) *
                     g_rollRateScale;
    double flap = (g_rightFlapLift - g_leftFlapLift) * g_pressureArea * g_inchesToFeet * g_spanInches * 0.125;
    g_aeroBank = controls * g_pressureAreaSpan + damping + flap;

    GLOBAL* state = ImportTable.global;
    if (state->engine_type == 0 && !state->auto_coord) {
        double factor = (1.0 - g_airForward / (g_referenceSpeedKnots * g_knotsToFeetPerSecond * 1.5)) *
                        state->realism_sense * 0.01;
        if (factor > 0.0)
            for (unsigned i = 0; i < state->number_of_engines; ++i)
                g_aeroBank += g_engines[i]->torque * factor;
    }
    if (g_wingEffectiveness < g_fullWingEffectiveness) {
        g_aeroBank -= (g_outerRightLift - g_outerLeftLift) * g_inchesToFeet * g_spanInches * -0.5;
        g_aeroBank -= (g_innerRightLift - g_innerLeftLift) * g_inchesToFeet * g_spanInches * -0.25;
    }
    g_aeroBank += g_fuelBankMoment;
    g_aeroBank += g_loadBankMoment;
}

// Original: SIM1.sim 0x22007960
// FUNCTION: SIM1 0x22007960
void ComputeHeadingMoment()
{
    double drag = (g_rightOuterDrag - g_leftOuterDrag) -
                  (g_rightInnerDrag - g_leftInnerDrag) * -0.5;
    double controls = g_sideslip * g_yawBeta + g_yawTrimEffectiveness * g_rudderTrim * g_yawTrimScale +
                      g_rudderEffectiveness * g_rudder * g_yawRudder +
                      (g_rightAileronEffectiveness * g_rightAileron +
                       g_leftAileronEffectiveness * g_leftAileron) * g_yawAileron -
                      drag * g_yawAsymmetry * -0.125;
    g_aeroHeading = controls * g_pressureAreaSpan +
                    (g_windBankRate * g_yawBankRate + g_windHeadingRate * g_yawHeadingRate) *
                    g_rollRateScale + (g_rightFlapDrag - g_leftFlapDrag) * g_pressureArea *
                    g_inchesToFeet * g_spanInches * 0.125;

    GLOBAL* state = ImportTable.global;
    double gyro = 0.0;
    if (state->engine_type == 0 && !state->auto_coord && state->realism_sense) {
        for (int i = 0; i < state->number_of_engines; ++i)
            gyro -= -(g_engines[i]->rpm / g_propellerRatio * g_bodyPitchRate * g_rpmToRadians *
                      g_propellerInertia) * g_gyroYawScale * state->realism_sense * -0.01;
        if (g_propellerRatio < 0.0)
            gyro = -gyro;
    }
    g_aeroHeading += gyro;
    for (unsigned i = 0; i < state->number_of_engines; ++i)
        g_aeroHeading -= g_engines[i]->thrust * g_engines[i]->thrustArm;

    if (state->engine_type == 0 && !state->auto_coord && state->realism_sense > 0) {
        double limit = g_stallAngleUnits * g_radiansPerAngleUnit - 0.08726003490401396;
        double angle = min(max(g_angleOfAttack, -limit), limit);
        double offset = angle / limit * g_propellerDiameter * 0.4 * g_asymmetricThrustArm *
                        state->realism_sense * 0.01;
        for (unsigned engine = 0; engine < state->number_of_engines; ++engine) {
            // The sign change occurs inside the original loop, even for multiple engines.
            if (g_propellerRatio < 0.0)
                offset = -offset;
            g_aeroHeading -= g_engines[engine]->thrust + offset;
        }
    }

    if (g_angleOfAttack < g_half * 3.14159265359 && g_angleOfAttack > g_half * -3.14159265359) {
        g_aeroHeading += g_tailYawScale * g_cosAlpha * g_cosAlpha * g_windHeadingRate * g_yawTailRate +
                         (g_wingArea * g_spanInches) * g_rudderEffectiveness * g_rudder *
                         g_tailPressure * g_yawTailControl;
    }
    g_aeroHeading += g_fuelHeadingMoment + g_loadHeadingMoment;
}
