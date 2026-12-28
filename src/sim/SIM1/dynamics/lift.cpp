#include <math.h>
#include "module/state.h"
#include "aerodynamics.h"
#include "motion.h"
#include "airdata.h"
#include "tables.h"

extern double g_heightAboveGround, g_inchesToFeet;
extern double g_radiansPerAngleUnit, g_radiansPerDegree, g_alphaRate;
extern double g_leftFlap, g_rightFlap;
extern double g_windPitchRate, g_airframeIce;
extern short g_stallAngleUnits;

// GLOBAL: SIM1 0x220274e0
AircraftCurve<11> g_groundEffect;
// GLOBAL: SIM1 0x22026360
AircraftCurve<17> g_liftByMach;
// GLOBAL: SIM1 0x220246c0
AircraftCurve<47> g_liftByAlpha;
// GLOBAL: SIM1 0x22025b74
unsigned short g_spanInches;
// GLOBAL: SIM1 0x22026290
double g_flapLiftCoefficient;
// GLOBAL: SIM1 0x220217a8
double g_outerRightAlpha;
// GLOBAL: SIM1 0x220217b0
double g_outerLeftAlpha;
// GLOBAL: SIM1 0x220217b8
double g_innerRightAlpha;
// GLOBAL: SIM1 0x220217c0
double g_innerLeftAlpha;
// GLOBAL: SIM1 0x22027910
double g_leftFlapLift;
// GLOBAL: SIM1 0x220278c8
double g_rightFlapLift;
// GLOBAL: SIM1 0x22027918
double g_outerRightLift;
// GLOBAL: SIM1 0x220278d0
double g_innerRightLift;
// GLOBAL: SIM1 0x220278f8
double g_innerLeftLift;
// GLOBAL: SIM1 0x22027908
double g_outerLeftLift;
// GLOBAL: SIM1 0x220278d8
double g_outerRightEffectiveness;
// GLOBAL: SIM1 0x220278e8
double g_innerRightEffectiveness;
// GLOBAL: SIM1 0x220278f0
double g_innerLeftEffectiveness;
// GLOBAL: SIM1 0x220278e0
double g_outerLeftEffectiveness;
// GLOBAL: SIM1 0x220278b0
double g_rightElevatorEffectiveness;
// GLOBAL: SIM1 0x220278b8
double g_leftElevatorEffectiveness;
// GLOBAL: SIM1 0x220218e8
double g_elevator;
// GLOBAL: SIM1 0x22021aa8
double g_liftPitchRate;
// GLOBAL: SIM1 0x22021ab0
double g_liftElevator;
// GLOBAL: SIM1 0x22021ab8
double g_liftAlphaRate;
// GLOBAL: SIM1 0x22021ac0
double g_liftIncidence;
// GLOBAL: SIM1 0x22025ed8
double g_liftSpoiler;
// GLOBAL: SIM1 0x220259f2
short g_liftOffsetUnits;
// GLOBAL: SIM1 0x22021390
double g_pitchRateScale;
// GLOBAL: SIM1 0x2201d450
double g_iceLiftCoefficient = -0.15;

extern double g_airDensity, g_tailPressure;
extern short g_incidenceUnits;

// GLOBAL: SIM1 0x22023870
short g_wingTwistUnits;
// GLOBAL: SIM1 0x220217c8
double g_cosOuterLeft;
// GLOBAL: SIM1 0x220217d0
double g_cosOuterRight;

// Original: SIM1.sim 0x22001490
// FUNCTION: SIM1 0x22001490
void ComputeTailPressure()
{
    if (ImportTable.global->number_of_engines == 1) {
        double induced = ImportTable.global->eng1.induced_velocity;
        g_tailPressure = induced * induced;
        g_tailPressure = (g_tailPressure - g_airSpeed * induced * -2.0) * g_airDensity * g_half;
    } else
        g_tailPressure = 0.0;
}

// Original: SIM1.sim 0x220011e0
// FUNCTION: SIM1 0x220011e0
void ComputeWingAngles()
{
    double radius = g_spanInches * g_half * g_inchesToFeet;
    double outerYaw = radius * g_bodyHeadingRate;
    double outerRoll = radius * g_bodyBankRate;
    radius *= g_half;
    double innerYaw = radius * g_bodyHeadingRate;
    double innerRoll = radius * g_bodyBankRate;
    double twist = g_wingTwistUnits * g_radiansPerAngleUnit;
    double incidence = g_incidenceUnits * g_radiansPerAngleUnit;
    double leftTipForward = g_airForward + outerYaw;
    double leftTipVertical = g_airVertical - outerRoll;
    double leftForward = g_airForward + innerYaw;
    double leftVertical = g_airVertical - innerRoll;
    double rightForward = g_airForward - innerYaw;
    double rightVertical = g_airVertical + innerRoll;
    double rightTipForward = g_airForward - outerYaw;
    double rightTipVertical = g_airVertical + outerRoll;

    if (fabs(leftTipForward) > 1e-7)
        g_outerLeftAlpha = atan(-leftTipVertical / leftTipForward) + twist + incidence;
    else
        g_outerLeftAlpha = g_half * (leftTipVertical < 0.0 ? 3.14159265359 : -3.14159265359);
    if (fabs(leftForward) > 1e-7)
        g_innerLeftAlpha = atan(-leftVertical / leftForward) + incidence;
    else
        g_innerLeftAlpha = g_half * (leftVertical < 0.0 ? 3.14159265359 : -3.14159265359);
    if (fabs(rightForward) > 1e-7)
        g_innerRightAlpha = atan(-rightVertical / rightForward) + incidence;
    else
        g_innerRightAlpha = g_half * (rightVertical < 0.0 ? 3.14159265359 : -3.14159265359);
    if (fabs(rightTipForward) > 1e-7)
        g_outerRightAlpha = atan(-rightTipVertical / rightTipForward) + twist + incidence;
    else
        g_outerRightAlpha = g_half * (rightTipVertical < 0.0 ? 3.14159265359 : -3.14159265359);
    g_cosOuterLeft = cos(g_outerLeftAlpha);
    g_cosOuterRight = cos(g_outerRightAlpha);
}

// Original: SIM1.sim 0x22006e20
// FUNCTION: SIM1 0x22006e20
void ComputeLift()
{
    double ground = LookupCurve((const Curve*)&g_groundEffect,
                                g_heightAboveGround / (g_spanInches * g_inchesToFeet));
    double mach = LookupCurve((const Curve*)&g_liftByMach, g_mach);
    g_leftFlapLift = g_leftFlap * g_half * g_flapLiftCoefficient;
    g_rightFlapLift = g_rightFlap * g_half * g_flapLiftCoefficient;

    const Curve* lift = (const Curve*)&g_liftByAlpha;
    double outerLeft, innerLeft, innerRight, outerRight;
    if (ImportTable.global->realism_sense == 100) {
        outerLeft = LookupCurve(lift, g_outerLeftAlpha) * 0.25;
        innerLeft = g_leftFlapLift - LookupCurve(lift, g_innerLeftAlpha) * -0.25;
        innerRight = g_rightFlapLift - LookupCurve(lift, g_innerRightAlpha) * -0.25;
        outerRight = LookupCurve(lift, g_outerRightAlpha) * 0.25;
    } else {
        const double vertical = 1.570796326795;
        double stall = g_stallAngleUnits * g_radiansPerAngleUnit;
        double coefficient;
        if (g_angleOfAttack > stall && g_angleOfAttack < vertical) {
            coefficient = LookupCurve(lift, stall);
            stall -= (1.0 - ImportTable.global->realism_sense * 0.01) * g_radiansPerDegree * -3.0;
            if (g_angleOfAttack > stall)
                coefficient *= 1.0 - (g_angleOfAttack - stall) / (vertical - stall);
        } else
            coefficient = LookupCurve(lift, g_angleOfAttack);
        outerRight = outerLeft = coefficient * 0.25;
        innerLeft = g_leftFlapLift - coefficient * -0.25;
        innerRight = g_rightFlapLift - coefficient * -0.25;
    }

    double factor = mach * ground;
    g_outerRightLift = outerRight * g_pressureArea * factor * g_outerRightEffectiveness;
    g_innerRightLift = innerRight * g_pressureArea * factor * g_innerRightEffectiveness;
    g_innerLeftLift = innerLeft * g_pressureArea * factor * g_innerLeftEffectiveness;
    g_outerLeftLift = outerLeft * g_pressureArea * factor * g_outerLeftEffectiveness;

    double elevator = (g_rightElevatorEffectiveness + g_leftElevatorEffectiveness) * 0.5 *
                      g_pressureArea * g_elevator * g_liftElevator;
    double spoiler = (g_rightSpoiler + g_leftSpoiler) * g_half * g_pressureArea * g_liftSpoiler;
    double correction = g_liftOffsetUnits * g_radiansPerAngleUnit * g_liftIncidence +
                        g_iceLiftCoefficient * g_airframeIce;
    g_lift = g_outerRightLift + g_innerRightLift + g_innerLeftLift + g_outerLeftLift +
             elevator + spoiler + correction * g_pressureArea +
             g_pitchRateScale * g_alphaRate * g_liftAlphaRate +
             g_pitchRateScale * g_windPitchRate * g_liftPitchRate;
}
