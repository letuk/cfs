#include <math.h>
#include "module/state.h"
#include "aerodynamics.h"
#include "payload.h"
#include "tables.h"
#include "motion.h"
#include "coefficients.h"
#include "conversion.h"

extern AircraftCurve<47> g_liftByAlpha;
extern double g_inverse65535, g_radiansPerAngleUnit, g_degreesPerRadian;
extern unsigned short g_machUnits;
extern short g_stallAngleUnits;

// GLOBAL: SIM1 0x2201d868
double g_inverse2047 = 0.0004885197851;
// GLOBAL: SIM1 0x22021a00
ConversionResult g_conversion;
// GLOBAL: SIM1 0x22021bc8
double g_stallFraction;
// GLOBAL: SIM1 0x22020170
double g_dragAngleLimit = 0.5235602094240838;
// GLOBAL: SIM1 0x22020178
double g_dampingAssist = 0.15;
// GLOBAL: SIM1 0x22021ee8
double g_dampingMultiplier;
// GLOBAL: SIM1 0x22021ef0
double g_aileronMultiplier;
// GLOBAL: SIM1 0x22021bd8
double g_rightTipDragAngle;
// GLOBAL: SIM1 0x22022f50
double g_liftSlope;
// GLOBAL: SIM1 0x22021a68
double g_trimSensitivity;
// GLOBAL: SIM1 0x2201d9b8
double g_loadFactor = 1.0;

// GLOBAL: SIM1 0x22025ec4
int g_rawLiftPitchRate;
// GLOBAL: SIM1 0x22023800
short g_machLiftPitchRate[17];
// GLOBAL: SIM1 0x22023888
short g_rawLiftElevator;
// GLOBAL: SIM1 0x220262c0
short g_machLiftElevator[17];
// GLOBAL: SIM1 0x220261d4
int g_rawLiftAlphaRate;
// GLOBAL: SIM1 0x22026100
short g_machLiftAlphaRate[17];
// GLOBAL: SIM1 0x220267b2
short g_rawLiftIncidence;
// GLOBAL: SIM1 0x22024cc0
short g_machLiftIncidence[17];
// GLOBAL: SIM1 0x220259f0
unsigned short g_rawBaseDrag;
// GLOBAL: SIM1 0x22024ac0
short g_machBaseDrag[17];
// GLOBAL: SIM1 0x22026270
unsigned short g_rawFlapDrag;
// GLOBAL: SIM1 0x22026694
unsigned short g_rawGearDrag;
// GLOBAL: SIM1 0x22025f22
unsigned short g_rawSpoilerDrag;
// GLOBAL: SIM1 0x220273b8
short g_rawZeroLiftUnits;
// GLOBAL: SIM1 0x22024340
unsigned g_rawDragFactor;
// GLOBAL: SIM1 0x22024240
unsigned short g_rawDragMode;
// GLOBAL: SIM1 0x22024654
int g_rawSideBankRate;
// GLOBAL: SIM1 0x22023840
short g_machSideBankRate[17];
// GLOBAL: SIM1 0x220261c0
short g_rawSideRudder;
// GLOBAL: SIM1 0x22025cc0
short g_machSideRudder[17];
// GLOBAL: SIM1 0x22024658
int g_rawSideHeadingRate;
// GLOBAL: SIM1 0x22026040
short g_machSideHeadingRate[17];
// GLOBAL: SIM1 0x220266f2
short g_rawSideBeta;
// GLOBAL: SIM1 0x22025e80
short g_machSideBeta[17];
// GLOBAL: SIM1 0x2202747c
int g_rawPitchElevator;
// GLOBAL: SIM1 0x22025f40
short g_machPitchElevator[17];
// GLOBAL: SIM1 0x22024258
int g_rawPitchRate;
// GLOBAL: SIM1 0x22024d40
short g_machPitchRate[17];
// GLOBAL: SIM1 0x22024190
int g_rawPitchBias;
// GLOBAL: SIM1 0x22024680
short g_machPitchBias[17];
// GLOBAL: SIM1 0x22026474
int g_rawPitchAlphaRate;
// GLOBAL: SIM1 0x22026700
short g_machPitchAlphaRate[17];
// GLOBAL: SIM1 0x22025ec0
int g_rawPitchIncidence;
// GLOBAL: SIM1 0x220249c0
short g_machPitchIncidence[17];
// GLOBAL: SIM1 0x22025ed0
int g_rawTrimEnabled;
// GLOBAL: SIM1 0x22026528
double g_rawPitchTrim;
// GLOBAL: SIM1 0x22025390
short g_rawRollAileron;
// GLOBAL: SIM1 0x22025d00
short g_machRollAileron[17];
// GLOBAL: SIM1 0x22024250
int g_rawRollBankRate;
// GLOBAL: SIM1 0x22026740
short g_machRollBankRate[17];
// GLOBAL: SIM1 0x22024254
int g_rawRollHeadingRate;
// GLOBAL: SIM1 0x22025a00
short g_machRollHeadingRate[17];
// GLOBAL: SIM1 0x22024e24
int g_rawRollRudder;
// GLOBAL: SIM1 0x22027600
short g_machRollRudder[17];
// GLOBAL: SIM1 0x220264a8
short g_rawRollBeta;
// GLOBAL: SIM1 0x220242e0
short g_machRollBeta[17];
// GLOBAL: SIM1 0x22025c40
int g_rawYawRudder;
// GLOBAL: SIM1 0x22026780
short g_machYawRudder[17];
// GLOBAL: SIM1 0x220242d8
short g_rawYawHeadingRate;
// GLOBAL: SIM1 0x220275a0
short g_machYawHeadingRate[17];
// GLOBAL: SIM1 0x22023890
int g_rawYawBeta;
// GLOBAL: SIM1 0x22025aa0
short g_machYawBeta[17];
// GLOBAL: SIM1 0x220242d4
int g_rawYawBankRate;
// GLOBAL: SIM1 0x22025ae0
short g_machYawBankRate[17];
// GLOBAL: SIM1 0x22025a70
short g_rawYawAileron;
// GLOBAL: SIM1 0x22024da0
short g_machYawAileron[17];
// GLOBAL: SIM1 0x22025e70
int g_rawYawAsymmetry;
// GLOBAL: SIM1 0x22025d40
AircraftCurve<5> g_pitchControlByAlpha;
// GLOBAL: SIM1 0x22024260
AircraftCurve<7> g_pitchByElevator;
// GLOBAL: SIM1 0x22025c60
AircraftCurve<5> g_pitchRateByAlpha;
// GLOBAL: SIM1 0x220264c0
AircraftCurve<5> g_pitchAlphaRateByAlpha;
// GLOBAL: SIM1 0x22025b20
AircraftCurve<5> g_pitchIncidenceByAlpha;
// GLOBAL: SIM1 0x220265a0
AircraftCurve<5> g_rollControlScale;
// GLOBAL: SIM1 0x22023720
AircraftCurve<7> g_rollByAileron;
// GLOBAL: SIM1 0x22025dc0
AircraftCurve<9> g_rollRateByAlpha;
// GLOBAL: SIM1 0x22025940
AircraftCurve<9> g_rollBetaByAlpha;
// GLOBAL: SIM1 0x22025ba0
AircraftCurve<9> g_yawRateByAlpha;
// GLOBAL: SIM1 0x22025f80
AircraftCurve<9> g_yawBetaByAlpha;

// Original: SIM1.sim 0x2200f248
// FUNCTION: SIM1 0x2200f248
double MachCorrection(const short* samples)
{
    g_conversion.low = LookupFixed16(samples, g_machUnits);
    return g_conversion.low * g_inverse2047;
}

// Original: SIM1.sim 0x220142d0
// FUNCTION: SIM1 0x220142d0
void ComputeStallFraction()
{
    double stall = g_stallAngleUnits * g_radiansPerAngleUnit;
    if (g_outerRightAlpha < stall && g_outerLeftAlpha < stall) {
        g_stallFraction = 0.0;
        return;
    }
    if (g_outerLeftAlpha > g_outerRightAlpha)
        g_stallFraction = (g_outerLeftAlpha - stall) / (g_outerLeftAlpha - g_outerRightAlpha);
    else if (g_outerRightAlpha > g_outerLeftAlpha)
        g_stallFraction = (g_outerRightAlpha - stall) / (g_outerRightAlpha - g_outerLeftAlpha);
    else
        g_stallFraction = 1.0;
    if (g_stallFraction > 1.0)
        g_stallFraction = 1.0;
}

// Reconstruction-only helper for the repeated wing-section calculations.
static inline double DragAngle(double alpha, double zeroLift)
{
    double angle = fabs(alpha - zeroLift);
    if (angle >= g_dragAngleLimit) {
        if (angle <= 3.14159265359 - g_dragAngleLimit)
            angle = g_dragAngleLimit;
        else
            angle = 3.14159265359 - angle;
    }
    return angle;
}

// Reconstruction-only helper for the four local drag terms.
static inline double SectionDrag(double angle)
{
    return g_inverse65535 * angle * g_liftSlope * angle * g_liftSlope * g_rawDragFactor;
}

// Original: SIM1.sim 0x22013440
// FUNCTION: SIM1 0x22013440
void UpdateCoefficients()
{
    double realism = ImportTable.global->realism_sense * 0.01;
    double control = 0.9 - realism * (0.9 - 1.0);
    g_dampingMultiplier = (1.0 - realism) * g_dampingAssist - -1.0;
    ComputeStallFraction();

    g_liftPitchRate = g_rawLiftPitchRate * g_inverse2047 + MachCorrection(g_machLiftPitchRate);
    g_liftElevator = g_rawLiftElevator * g_inverse2047 + MachCorrection(g_machLiftElevator) * g_cosAlpha;
    g_liftAlphaRate = g_rawLiftAlphaRate * g_inverse2047 + MachCorrection(g_machLiftAlphaRate);
    g_liftIncidence = g_rawLiftIncidence * g_inverse2047 + MachCorrection(g_machLiftIncidence);
    g_baseDrag = g_rawBaseDrag * g_inverse2047 + MachCorrection(g_machBaseDrag);
    g_flapDragCoefficient = g_rawFlapDrag * g_inverse2047;
    g_gearDragCoefficient = g_rawGearDrag * g_inverse2047;
    g_spoilerDragCoefficient = g_rawSpoilerDrag * g_inverse2047;
    double zeroLift = g_radiansPerAngleUnit * g_rawZeroLiftUnits;
    double angle = DragAngle(g_angleOfAttack, zeroLift);
    if (realism == 0.0) {
        double stall = (g_stallAngleUnits - g_rawZeroLiftUnits) * g_radiansPerAngleUnit;
        if (angle >= stall)
            angle = stall;
    }
    double cl = angle * g_liftSlope + (g_rightFlap + g_leftFlap) * g_flapLiftCoefficient * g_half;
    g_additionalDrag = cl * cl * g_inverse65535 * g_rawDragFactor;
    g_leftOuterDrag = SectionDrag(DragAngle(g_outerLeftAlpha, zeroLift));
    g_leftInnerDrag = SectionDrag(DragAngle(g_innerLeftAlpha, zeroLift));
    g_rightInnerDrag = SectionDrag(DragAngle(g_innerRightAlpha, zeroLift));
    g_rightTipDragAngle = DragAngle(g_outerRightAlpha, zeroLift);
    g_rightOuterDrag = SectionDrag(g_rightTipDragAngle);
    if (g_rawDragMode == 1) {
        const Curve* lift = (const Curve*)&g_liftByAlpha;
        g_inducedDrag = 0.0005 - LookupCurve(lift, g_angleOfAttack) *
                        LookupCurve(lift, g_angleOfAttack) * 0.00735;
    } else
        g_inducedDrag = 0.0;

    g_sideBankRate = g_rawSideBankRate * g_inverse2047 + MachCorrection(g_machSideBankRate);
    g_sideRudder = g_rawSideRudder * g_inverse2047 + MachCorrection(g_machSideRudder);
    g_sideHeadingRate = g_rawSideHeadingRate * g_inverse2047 + MachCorrection(g_machSideHeadingRate);
    g_sideBeta = g_rawSideBeta * g_inverse2047 + MachCorrection(g_machSideBeta);

    g_pitchElevator = g_rawPitchElevator * g_inverse2047 - fabs(g_elevatorTrim) * g_trimSensitivity +
                      MachCorrection(g_machPitchElevator);
    g_pitchElevator *= LookupCurve((Curve*)&g_pitchControlByAlpha, g_alphaDegrees);
    g_pitchElevator *= LookupCurve((Curve*)&g_pitchByElevator, g_elevator);
    g_pitchElevator *= control;
    g_pitchRateCoefficient = g_rawPitchRate * g_inverse2047 + MachCorrection(g_machPitchRate);
    g_pitchRateCoefficient *= LookupCurve((Curve*)&g_pitchRateByAlpha, g_alphaDegrees);
    g_pitchRateCoefficient *= g_dampingMultiplier;
    g_pitchBias = g_rawPitchBias * g_inverse2047 + MachCorrection(g_machPitchBias);
    g_pitchAlphaRate = g_rawPitchAlphaRate * g_inverse2047 + MachCorrection(g_machPitchAlphaRate);
    g_pitchAlphaRate *= LookupCurve((Curve*)&g_pitchAlphaRateByAlpha, g_alphaDegrees);
    g_pitchIncidence = g_rawPitchIncidence * g_inverse2047 + MachCorrection(g_machPitchIncidence);
    g_pitchIncidence *= LookupCurve((Curve*)&g_pitchIncidenceByAlpha, g_alphaDegrees);
    if (g_rawTrimEnabled) {
        g_pitchTrim = g_rawPitchTrim;
        g_pitchTrim *= LookupCurve((Curve*)&g_pitchControlByAlpha, g_alphaDegrees);
    } else
        g_pitchTrim = 0.0;

    g_aileronMultiplier = LookupCurve((Curve*)&g_rollControlScale, fabs(g_loadFactor));
    double left = g_rawRollAileron * g_half * g_inverse2047 + MachCorrection(g_machRollAileron);
    g_rollLeftAileron = LookupCurve((Curve*)&g_rollByAileron, g_leftAileron) * left *
                        g_aileronMultiplier * g_cosOuterLeft;
    double right = g_rawRollAileron * g_half * g_inverse2047 + MachCorrection(g_machRollAileron);
    g_rollRightAileron = LookupCurve((Curve*)&g_rollByAileron, g_rightAileron) * right *
                         g_aileronMultiplier * g_cosOuterRight;
    g_rollBankRate = g_rawRollBankRate * g_inverse2047 + MachCorrection(g_machRollBankRate);
    if (realism == 1.0)
        g_rollBankRate *= LookupCurve((Curve*)&g_rollRateByAlpha, g_angleOfAttack * g_degreesPerRadian);
    g_rollBankRate *= g_dampingMultiplier;
    g_rollHeadingRate = g_rawRollHeadingRate * g_inverse2047 + MachCorrection(g_machRollHeadingRate);
    g_rollHeadingRate *= realism;
    g_rollRudder = (g_rawRollRudder * g_inverse2047 + MachCorrection(g_machRollRudder)) * g_cosAlpha;
    g_rollRudder *= realism;
    g_rollBeta = g_rawRollBeta * g_inverse2047 + MachCorrection(g_machRollBeta);
    if (realism == 1.0)
        g_rollBeta *= LookupCurve((Curve*)&g_rollBetaByAlpha, g_angleOfAttack * g_degreesPerRadian);

    g_yawRudder = (g_rawYawRudder * g_inverse2047 + MachCorrection(g_machYawRudder)) * g_cosLocalSideslip;
    g_yawHeadingRate = g_rawYawHeadingRate * g_inverse2047 + MachCorrection(g_machYawHeadingRate);
    if (realism == 1.0)
        g_yawHeadingRate *= LookupCurve((Curve*)&g_yawRateByAlpha, g_angleOfAttack * g_degreesPerRadian);
    g_yawHeadingRate *= g_dampingMultiplier;
    g_yawBeta = g_rawYawBeta * g_inverse2047 + MachCorrection(g_machYawBeta);
    if (realism == 1.0)
        g_yawBeta *= LookupCurve((Curve*)&g_yawBetaByAlpha, g_angleOfAttack * g_degreesPerRadian);
    g_yawBankRate = g_rawYawBankRate * g_inverse2047 + MachCorrection(g_machYawBankRate);
    g_yawBankRate *= realism;
    g_yawAileron = (g_rawYawAileron * g_half * g_inverse2047 + MachCorrection(g_machYawAileron)) *
                   g_cosAlpha * 0.25 * realism;
    g_yawAsymmetry = g_rawYawAsymmetry * g_inverse65535;

    const SurfaceState* surfaces = g_aircraft.surfaces;
    const LoadConfiguration* config = g_aircraft.data->loads;
    if (surfaces && config) {
        double leftLoss = surfaces[config->leftElevator].lossPercent;
        double rightLoss = surfaces[config->rightElevator].lossPercent;
        double finLoss = surfaces[config->fin].lossPercent;
        double stabilizerLoss = surfaces[config->stabilizer].lossPercent;
        double rudderLoss = surfaces[config->rudder].lossPercent;
        double leftRollLoss = surfaces[config->leftAileron].lossPercent;
        double rightRollLoss = surfaces[config->rightAileron].lossPercent;
        g_liftIncidence *= 1.0 - rightLoss * 0.0025;
        g_pitchIncidence *= (1.0 - rightLoss * 0.0015) * (1.0 - leftLoss * 0.0015);
        g_rollBankRate *= (1.0 - rightRollLoss * 0.0014) * (1.0 - leftRollLoss * 0.0014);
        g_yawHeadingRate *= 1.0 - rudderLoss * 0.004;
        g_yawBeta *= 1.0 - rudderLoss * 0.005;
        g_pitchBias -= stabilizerLoss * -0.003;
        g_pitchRateCoefficient *= (1.0 - stabilizerLoss * 0.01) *
                                  (1.0 - rightLoss * 0.0015) * (1.0 - leftLoss * 0.0015);
        g_pitchTrim *= 1.0 - (rightLoss + leftLoss) * 0.01 * g_half;
        double totalLoss = surfaces[config->innerLeft].lossPercent +
                           surfaces[config->innerRight].lossPercent +
                           leftLoss + rightLoss + leftRollLoss + rightRollLoss +
                           rudderLoss + finLoss + stabilizerLoss + surfaces[config->body].lossPercent;
        g_baseDrag *= min(1.0 + totalLoss * 0.01, 8.0);
    }
}
