#include <math.h>

extern double g_airDensity, g_rotorRate, g_nominalRotorRate, g_rotorRadius;
extern double g_rotorAzimuth, g_rotorLateral, g_rotorVerticalAngle, g_rotorSpeed;
extern double g_collectivePitch, g_mainRotorThrust, g_mainRotorTorque;
extern double g_rotorLongitudinalDrag, g_rotorSideDrag;

struct MainRotorState {
    double inducedAngle, coning, flapCos, flapSin, flapAngle, flapRate;
    double radiusExponent, inducedSpeed, inflow, flowMagnitude, lockNumber;
    double tipSpeed, inverseFlow, tangentialSpeed, normalSpeed, advance;
    double thrustFactor, liftSlope, lift, inducedDrag;
};

// GLOBAL: SIM1 0x22020f30
MainRotorState g_mainRotorData = { 0, 0, 0, 0, 0, 0, 4.0 };
// GLOBAL: SIM1 0x22020fd0
MainRotorState* g_mainRotor = &g_mainRotorData;

// GLOBAL: SIM1 0x22021e50
double g_mainThrustCoefficient;
// GLOBAL: SIM1 0x22021e80
double g_mainDragCoefficient;
// GLOBAL: SIM1 0x22021ec8
double g_mainTorqueCoefficient;
// GLOBAL: SIM1 0x22023880
double g_mainBladeInertia;
// GLOBAL: SIM1 0x22024188
double g_mainThrustScale;
// GLOBAL: SIM1 0x22024660
double g_mainProfileDrag;
// GLOBAL: SIM1 0x22024c48
double g_mainSolidity;
// GLOBAL: SIM1 0x22024d68
double g_mainAspectRatio;
// GLOBAL: SIM1 0x22024de0
double g_mainLiftBias;
// GLOBAL: SIM1 0x22025e60
double g_mainBladeFactor;
// GLOBAL: SIM1 0x22027718
double g_mainBladeChord;

// Original: SIM1.sim 0x22019600
// FUNCTION: SIM1 0x22019600
void ComputeMainRotor()
{
    MainRotorState& rotor = *g_mainRotor;
    rotor.liftSlope = g_mainAspectRatio * 6.2832 / (g_mainAspectRatio + 2.0);
    rotor.lift = rotor.liftSlope * g_collectivePitch;
    rotor.lift += g_mainLiftBias;
    rotor.lockNumber = pow(g_rotorRadius, rotor.radiusExponent);
    rotor.lockNumber = g_airDensity * g_mainLiftBias * rotor.lockNumber / g_mainBladeInertia;
    rotor.tipSpeed = g_rotorRadius * g_rotorRate;
    rotor.advance = fabs(g_rotorLateral / rotor.tipSpeed);
    rotor.inflow = (sin(g_rotorVerticalAngle) * g_rotorSpeed + rotor.inducedSpeed) / rotor.tipSpeed;
    rotor.flowMagnitude = pow(pow(rotor.inflow, 2.0) + pow(rotor.advance, 2.0), 0.5);
    rotor.inverseFlow = rotor.flowMagnitude == 0.0 ? 0.0 : 1.0 / rotor.flowMagnitude;

    // This branch tests the signed velocity, even though advance is unsigned.
    if (g_rotorLateral < 1.47)
        rotor.inducedSpeed = pow(g_mainThrustCoefficient * 0.5, 0.5) * rotor.tipSpeed;
    else
        rotor.inducedSpeed = rotor.tipSpeed * g_mainThrustCoefficient * 0.5 * rotor.inverseFlow;
    if (rotor.inducedSpeed <= 0.2)
        rotor.inducedSpeed = 0.2;
    else if (rotor.inducedSpeed >= 40.0)
        rotor.inducedSpeed = 40.0;

    rotor.inducedAngle = g_mainThrustCoefficient * 0.5 * rotor.inverseFlow;
    rotor.inducedAngle = (rotor.inflow + rotor.inducedAngle) / rotor.advance;
    rotor.tangentialSpeed = sin(g_rotorAzimuth) * rotor.tipSpeed * rotor.advance;
    rotor.tangentialSpeed += rotor.tipSpeed;
    rotor.flapAngle = rotor.coning - cos(g_rotorAzimuth) * rotor.flapCos -
        sin(g_rotorAzimuth) * rotor.flapSin;
    rotor.flapRate = (sin(g_rotorAzimuth) * rotor.flapCos -
        cos(g_rotorAzimuth) * rotor.flapSin) * g_rotorRate;
    rotor.normalSpeed = cos(g_rotorAzimuth) * rotor.flapAngle * rotor.inflow * rotor.tipSpeed;
    rotor.normalSpeed = rotor.inflow * rotor.tipSpeed - rotor.normalSpeed;
    rotor.normalSpeed -= rotor.flapRate * g_rotorRadius;

    g_mainThrustCoefficient = g_collectivePitch * (1.0 / 3.0) +
        pow(rotor.advance, 2.0) * g_collectivePitch * 0.5;
    g_mainThrustCoefficient += rotor.inflow * 0.5;
    rotor.thrustFactor = g_mainBladeChord * g_mainThrustCoefficient;
    g_mainThrustCoefficient = g_mainSolidity * rotor.lift * 0.5 * g_mainThrustCoefficient;
    rotor.thrustFactor = g_airDensity * rotor.lift * 0.5 * rotor.thrustFactor;
    rotor.thrustFactor = g_mainBladeFactor * g_rotorRadius * rotor.thrustFactor;
    g_mainRotorThrust = rotor.thrustFactor * g_mainThrustScale * g_mainBladeFactor *
        rotor.tipSpeed * rotor.tipSpeed * g_rotorRate / g_nominalRotorRate;

    rotor.coning = (pow(rotor.advance, 2.0) + 1.0) * g_collectivePitch * 0.25;
    rotor.coning = (rotor.inflow * 0.3333 + rotor.coning) * rotor.lockNumber * 0.5;
    rotor.flapCos = (g_collectivePitch * (8.0 / 3.0) + rotor.inflow + rotor.inflow) * rotor.advance;
    rotor.flapCos /= 1.0 - pow(rotor.advance, 2.0) * 0.5;
    rotor.flapSin = rotor.coning * rotor.advance * 4.0;
    rotor.flapSin /= (1.0 + pow(rotor.advance, 2.0) * 0.5) * 3.0;

    g_mainTorqueCoefficient = g_mainProfileDrag * 0.25 / rotor.lift * (pow(rotor.advance, 2.0) + 1.0);
    g_mainTorqueCoefficient -= g_collectivePitch * rotor.inflow * 0.3333 + pow(rotor.inflow, 2.0) * 0.5;
    g_mainTorqueCoefficient -= (pow(rotor.flapSin, 2.0) + pow(rotor.flapCos, 2.0)) * 0.125;
    // At 0x22019b87 ST(1) holds the weighted harmonic sum. Advance
    // remains below it and multiplies the squared result after _CIpow.
    double flapDrag = pow((pow(rotor.flapSin, 2.0) * 0.125 + pow(rotor.coning, 2.0) * 0.5 +
        pow(rotor.flapCos, 2.0) * 0.375) * 0.5, 2.0) * rotor.advance;
    g_mainTorqueCoefficient = rotor.flapSin * rotor.coning * rotor.advance * 0.333 +
        (g_mainTorqueCoefficient - flapDrag - rotor.inflow * rotor.flapCos * rotor.advance * 0.5);
    g_mainRotorTorque = g_rotorRadius * g_airDensity * g_rotorRadius * g_mainTorqueCoefficient *
        rotor.lift * 0.5 * rotor.tipSpeed * rotor.tipSpeed;

    rotor.inducedDrag = rotor.lift / (g_mainAspectRatio * 3.14159);
    g_mainDragCoefficient = g_collectivePitch * rotor.flapCos * 0.333 +
        (rotor.inducedDrag + g_mainProfileDrag) * rotor.advance * 0.5 / rotor.lift -
        g_collectivePitch * rotor.inflow * rotor.advance * 0.5;
    g_mainDragCoefficient += rotor.inflow * rotor.flapCos * 0.75 +
        pow(rotor.flapCos, 2.0) * rotor.advance * 0.25;
    g_mainDragCoefficient = g_mainDragCoefficient - rotor.flapSin * rotor.coning * 0.1667 +
        pow(rotor.coning, 2.0) * rotor.advance * 0.25;
    g_rotorLongitudinalDrag = g_mainThrustScale * g_mainBladeFactor * g_airDensity * g_mainLiftBias *
        g_rotorRadius * g_mainDragCoefficient * 0.5 * rotor.tipSpeed * rotor.tipSpeed;

    double sideLift = (rotor.flapSin * rotor.advance * rotor.advance * 0.5 -
        (rotor.flapSin * 0.08333 + rotor.coning * rotor.advance * 0.75)) * g_collectivePitch;
    double sideFlow = rotor.inflow * rotor.flapSin +
        ((rotor.flapSin * rotor.flapCos * 0.25 - rotor.inflow * rotor.coning * 1.5) *
         rotor.advance - rotor.flapCos * rotor.coning * 0.666);
    g_rotorSideDrag = g_airDensity * (sideLift - sideFlow -
        rotor.flapCos * rotor.coning * rotor.advance * rotor.advance) * g_mainThrustScale *
        g_mainBladeFactor * g_rotorRadius * rotor.lift * rotor.tipSpeed * rotor.tipSpeed * 0.5;
}
