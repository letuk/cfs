#include <math.h>
#include "module/state.h"
#include "dynamics/motion.h"
#include "dynamics/tables.h"

extern double g_airDensity, g_inchesToFeet, g_heightAboveGround;
extern double g_rotorForward, g_lateralCyclic, g_longitudinalCyclic;

// GLOBAL: SIM1 0x22021578
double g_rotorLiftIncrement;
// GLOBAL: SIM1 0x22021580
double g_rotorSideDrag;
// GLOBAL: SIM1 0x22021c20
double g_stabilizerX;
// GLOBAL: SIM1 0x22021c28
double g_stabilizerY;
// GLOBAL: SIM1 0x22021c30
double g_stabilizerZ;
// GLOBAL: SIM1 0x22021c38
double g_stabilizerRoll;
// GLOBAL: SIM1 0x22021c40
double g_stabilizerPitch;
// GLOBAL: SIM1 0x22021c48
double g_stabilizerYaw;
// GLOBAL: SIM1 0x22021c50
double g_finY;
// GLOBAL: SIM1 0x22021c58
double g_finX;
// GLOBAL: SIM1 0x22021c60
double g_finZ;
// GLOBAL: SIM1 0x22021c68
double g_finRoll;
// GLOBAL: SIM1 0x22021c70
double g_finPitch;
// GLOBAL: SIM1 0x22021c78
double g_finYaw;
// GLOBAL: SIM1 0x22021c80
double g_fuselagePitch;
// GLOBAL: SIM1 0x22021c88
double g_fuselageYaw;
// GLOBAL: SIM1 0x22021c90
double g_fuselageRoll;
// GLOBAL: SIM1 0x22021c98
double g_fuselageX;
// GLOBAL: SIM1 0x22021ca0
double g_fuselageY;
// GLOBAL: SIM1 0x22021ca8
double g_fuselageZ;
// GLOBAL: SIM1 0x22021d10
double g_rotorSpeed;
// GLOBAL: SIM1 0x22021d30
double g_rotorBeta;
// GLOBAL: SIM1 0x22021d38
double g_rotorAlpha;
// GLOBAL: SIM1 0x22021d48
double g_rotorVerticalAngle;
// GLOBAL: SIM1 0x22021d50
double g_rotorPressure;
// GLOBAL: SIM1 0x22021e38
double g_rotorZ;
// GLOBAL: SIM1 0x22021e48
double g_rotorLongitudinalDrag;
// GLOBAL: SIM1 0x22021e60
double g_mainRotorTorque;
// GLOBAL: SIM1 0x22021e68
double g_rotorYaw;
// GLOBAL: SIM1 0x22021e70
double g_tailRotorThrust;
// GLOBAL: SIM1 0x22021e78
double g_rotorRoll;
// GLOBAL: SIM1 0x22021e88
double g_mainRotorThrust;
// GLOBAL: SIM1 0x22021ea8
double g_rotorPitch;
// GLOBAL: SIM1 0x22021eb8
double g_rotorX;
// GLOBAL: SIM1 0x22021ec0
double g_rotorY;
// GLOBAL: SIM1 0x22023710
double g_finHeight;
// GLOBAL: SIM1 0x220237d0
double g_stabilizerLiftBias;
// GLOBAL: SIM1 0x22023868
double g_nominalRotorRate;
// GLOBAL: SIM1 0x22024200
double g_rotorIncidence;
// GLOBAL: SIM1 0x22024218
double g_finArm;
// GLOBAL: SIM1 0x22024238
double g_stabilizerDragBias;
// GLOBAL: SIM1 0x22024668
double g_fuselageDragBias;
// GLOBAL: SIM1 0x22024d78
double g_finArea;
// GLOBAL: SIM1 0x22024d88
double g_rotorReferenceArea;
// GLOBAL: SIM1 0x22024df0
double g_fuselageVerticalArea;
// GLOBAL: SIM1 0x220259e8
double g_finLiftBias;
// GLOBAL: SIM1 0x22025ea8
double g_rotorProfileDrag;
// GLOBAL: SIM1 0x22025ee8
double g_finAspectRatio;
// GLOBAL: SIM1 0x22026018
double g_fuselageSideArea;
// GLOBAL: SIM1 0x220260d8
double g_stabilizerArm;
// GLOBAL: SIM1 0x22026128
double g_rotorRadius;
// GLOBAL: SIM1 0x220261f0
double g_tailRotorArm;
// GLOBAL: SIM1 0x22026278
double g_rotorHeight;
// GLOBAL: SIM1 0x22026288
double g_fuselageAlphaDrag;
// GLOBAL: SIM1 0x22026298
double g_fuselageFrontArea;
// GLOBAL: SIM1 0x220264a0
double g_fuselageSideDrag;
// GLOBAL: SIM1 0x220264b0
double g_finEfficiency;
// GLOBAL: SIM1 0x22026530
double g_stabilizerEffectiveness;
// GLOBAL: SIM1 0x22026698
double g_rotorPitchTrim;
// GLOBAL: SIM1 0x220273b0
double g_stabilizerArea;
// GLOBAL: SIM1 0x220275d0
double g_stabilizerAspectRatio;
// GLOBAL: SIM1 0x22027708
double g_rotorRollTrim;
// GLOBAL: SIM1 0x22021088
double g_rotorRate = 41.36;

// GLOBAL: SIM1 0x22020db0
AircraftCurve<6> g_fuselageDrag = { 6, {
    {185.78, 0}, {202.67, 0.06}, {219.56, 0.18}, {236.44, 0.31}, {253.33, 0.5}, {270.22, 0.78}
} };
// GLOBAL: SIM1 0x22020e18
AircraftCurve<3> g_rollCrossDamping = { 3, {
    {-17, 0}, {0, 4580}, {33.77, 0}
} };
// GLOBAL: SIM1 0x22020e50
AircraftCurve<3> g_rotorRollDamping = { 3, {
    {-1.7, 0}, {0, 0}, {1.7, 10.25}
} };
// GLOBAL: SIM1 0x22020e88
AircraftCurve<3> g_rotorPitchDamping = { 3, {
    {-17, 0}, {0, 200}, {33.77, 0}
} };
// GLOBAL: SIM1 0x22020ec0
AircraftCurve<3> g_yawCrossDamping = { 3, {
    {-17, 0}, {0, -250}, {33.77, 0}
} };
// GLOBAL: SIM1 0x22020ef8
AircraftCurve<3> g_rotorYawDamping = { 3, {
    {-10.7, 1850.5}, {0, 0}, {1.7, -58.5}
} };
// GLOBAL: SIM1 0x22020fd8
AircraftCurve<10> g_translationalLift = { 10, {
    {0, 0.96}, {33.77, 1.26}, {67.56, 1.31}, {101.33, 1.37}, {135.11, 1.31}, {168.89, 1.21}, {185.78, 1.14}, {202.67, 1.06}, {219.56, 0.98}, {236.44, 0.88}
} };

// Original: SIM1.sim 0x22018d90
// FUNCTION: SIM1 0x22018d90
void ComputeRotorAirframe()
{
    double sinAlpha = sin(g_rotorAlpha);
    double cosAlpha = cos(g_rotorAlpha);
    double sinBeta = sin(g_rotorBeta);
    double cosBeta = cos(g_rotorBeta);
    double cl = (g_rotorIncidence + g_rotorVerticalAngle) *
        (g_stabilizerAspectRatio * 6.2832 / (g_stabilizerAspectRatio + 2.0)) *
        g_stabilizerEffectiveness + g_stabilizerLiftBias;
    double induced = fabs(cl + g_stabilizerLiftBias) / (g_stabilizerAspectRatio * 3.14159);
    double pressureArea = g_stabilizerArea * g_rotorPressure;
    double drag = (induced + g_stabilizerDragBias) * pressureArea;
    double lift = cl * pressureArea;
    g_stabilizerX = -((induced + g_rotorProfileDrag) * cosAlpha * pressureArea - sinAlpha * lift);
    g_stabilizerZ = -(sinAlpha * drag + cosAlpha * lift);
    g_stabilizerY = 0.0;
    g_stabilizerPitch = (-sinAlpha * drag - cosAlpha * lift) * g_inchesToFeet * g_stabilizerArm +
        (cosAlpha * drag - sinAlpha * lift) * g_inchesToFeet * g_stabilizerArm;
    g_stabilizerRoll = g_stabilizerYaw = 0.0;

    if (g_rotorVerticalAngle > 0.0 && g_rotorForward >= 0.0)
        g_rotorLiftIncrement = g_rotorRate / g_nominalRotorRate * sin(g_rotorVerticalAngle) *
            g_rotorReferenceArea * g_rotorPressure * 1.08;
    else
        g_rotorLiftIncrement = 0.0;

    double angle = g_rotorIncidence - g_rotorBeta;
    double cosine = cos(angle);
    double sine = sin(angle);
    cl = g_finAspectRatio * 6.2832 / (g_finAspectRatio + 2.0) * angle + g_finLiftBias;
    pressureArea = g_finArea * g_rotorPressure;
    lift = pressureArea * cl;
    drag = (fabs(cl) / (g_finEfficiency * g_finAspectRatio * 3.14159) +
            g_rotorProfileDrag) * pressureArea;
    g_finY = drag * sine + lift * cosine;
    g_finRoll = g_inchesToFeet * g_finHeight * g_finY;
    g_finX = -(drag * cosine - lift * sine);
    g_finYaw = -(g_inchesToFeet * g_finArm * g_finY);
    g_finZ = g_finPitch = 0.0;

    double cd = LookupCurve((const Curve*)&g_fuselageDrag, g_rotorForward);
    double side = sinBeta * g_fuselageSideArea * g_fuselageSideDrag * g_rotorPressure;
    double vertical = sinAlpha * g_fuselageVerticalArea;
    g_fuselageX = -((cd + g_fuselageDragBias) * cosBeta * cosAlpha *
        g_fuselageFrontArea * g_rotorPressure) - fabs(side) -
        g_fuselageAlphaDrag * g_rotorPressure * vertical;
    g_fuselageY = -side - sinBeta * cosAlpha * g_fuselageDragBias *
        g_fuselageFrontArea * g_rotorPressure;
    g_fuselageZ = -(g_fuselageVerticalArea * g_rotorPressure * vertical) -
        cosBeta * sinAlpha * g_fuselageDragBias * g_fuselageFrontArea * g_rotorPressure;

    double time = g_rotorRadius / g_rotorSpeed;
    double pitchSpeed = g_bodyPitchRate * g_inchesToFeet * g_rotorHeight;
    g_fuselagePitch = LookupCurve((const Curve*)&g_rotorPitchDamping, g_rotorForward) *
        time * (pitchSpeed * pitchSpeed) * g_airDensity * g_bodyPitchRate * g_half * g_rotorReferenceArea;
    g_fuselagePitch -= time * g_bodyPitchRate * g_rotorReferenceArea * g_rotorPressure * -7.0;

    // Retail replaces the first yaw and roll results after the next lookup.
    double yawSpeed = g_bodyHeadingRate * g_inchesToFeet * g_tailRotorArm;
    g_fuselageYaw = LookupCurve((const Curve*)&g_yawCrossDamping, g_rotorForward) *
        time * (yawSpeed * yawSpeed) * g_airDensity * g_bodyHeadingRate * g_half * g_finArea;
    g_fuselageYaw = LookupCurve((const Curve*)&g_rotorYawDamping, g_rotorForward) *
        time * g_bodyHeadingRate * g_finArea * g_rotorPressure;
    double rollSpeed = g_bodyBankRate * g_inchesToFeet * g_rotorHeight;
    yawSpeed = g_bodyHeadingRate * g_inchesToFeet * g_rotorHeight;
    g_fuselageRoll = LookupCurve((const Curve*)&g_rollCrossDamping, g_rotorForward) *
        time * (yawSpeed * rollSpeed) * g_airDensity * g_bodyBankRate * g_half * g_rotorReferenceArea;
    g_fuselageRoll = LookupCurve((const Curve*)&g_rotorRollDamping, g_rotorForward) *
        time * g_bodyBankRate * g_rotorReferenceArea * g_rotorPressure;
}

// Original: SIM1.sim 0x22019e80
// FUNCTION: SIM1 0x22019e80
void ResolveRotorForces()
{
    double height = g_inchesToFeet * g_rotorHeight;
    double realism = ImportTable.global->realism_sense * 0.01;
    double thrust = LookupCurve((const Curve*)&g_translationalLift, g_rotorForward) * g_mainRotorThrust;
    double lift = thrust + g_rotorLiftIncrement;
    double roll = realism * g_rotorRollTrim + g_lateralCyclic;
    double pitch = realism * g_rotorPitchTrim + g_longitudinalCyclic;
    double sr = sin(roll), cr = cos(roll);
    double sp = sin(pitch), cp = cos(pitch);
    double longitudinal = cp * g_rotorLongitudinalDrag;
    double side = sr * lift * cp - cr * g_rotorSideDrag;
    double groundEffect = 1.2 - (height + g_heightAboveGround - 2.52) /
        (g_rotorRadius + g_rotorRadius) * 0.243 - g_rotorSpeed * 0.00592;
    if (groundEffect < 1.0)
        groundEffect = 1.0;

    g_rotorX = -(sin(g_rotorBeta) * g_tailRotorThrust) + (longitudinal - sp * cr * lift) +
        g_fuselageX + g_finX + g_stabilizerX;
    g_rotorY = cos(g_rotorBeta) * realism * g_tailRotorThrust + side +
        g_fuselageY + g_finY + g_stabilizerY;
    g_rotorZ = groundEffect * (sr * g_rotorSideDrag + sp * g_rotorLongitudinalDrag - cp * cr * lift) +
        g_fuselageZ + g_finZ + g_stabilizerZ;
    g_rotorRoll = side * height - g_rotorReferenceArea * g_rotorPressure *
        g_lateralCyclic * -4.0 + g_fuselageRoll;
    g_rotorPitch = (thrust * sp + longitudinal) * height - g_rotorReferenceArea *
        g_rotorPressure * g_longitudinalCyclic * -0.5 + g_fuselagePitch + g_finPitch + g_stabilizerPitch;
    g_rotorYaw = -g_mainRotorTorque * realism - g_inchesToFeet * g_tailRotorArm *
        g_tailRotorThrust * -0.75 + g_fuselageYaw + g_finYaw;
}
