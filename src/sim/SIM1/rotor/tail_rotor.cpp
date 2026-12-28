#include <math.h>

extern double g_airDensity, g_rotorBeta, g_rotorSpeed, g_tailRotorPitch, g_tailRotorThrust;

// GLOBAL: SIM1 0x22021080
double g_tailRotorRate = 268.08;
// GLOBAL: SIM1 0x22021258
double g_rotorRadiusExponent = 4.0;
// GLOBAL: SIM1 0x22021c18
double g_rotorAzimuth;
// GLOBAL: SIM1 0x22021d20
double g_rotorLateral;
// GLOBAL: SIM1 0x22021d70
double g_tailBladeAlpha;
// GLOBAL: SIM1 0x22021d78
double g_tailInducedAngle;
// GLOBAL: SIM1 0x22021d80
double g_tailConing;
// GLOBAL: SIM1 0x22021d88
double g_tailFlapCos;
// GLOBAL: SIM1 0x22021d90
double g_tailFlapSin;
// GLOBAL: SIM1 0x22021da0
double g_tailFlapAngle;
// GLOBAL: SIM1 0x22021da8
double g_tailFlapRate;
// GLOBAL: SIM1 0x22021db0
double g_tailInducedSpeed;
// GLOBAL: SIM1 0x22021db8
double g_tailInflow;
// GLOBAL: SIM1 0x22021dc0
double g_tailFlowMagnitude;
// GLOBAL: SIM1 0x22021dc8
double g_tailLockNumber;
// GLOBAL: SIM1 0x22021dd0
double g_tailTipSpeed;
// GLOBAL: SIM1 0x22021dd8
double g_tailInverseFlow;
// GLOBAL: SIM1 0x22021de0
double g_tailTangentialSpeed;
// GLOBAL: SIM1 0x22021de8
double g_tailNormalSpeed;
// GLOBAL: SIM1 0x22021df0
double g_tailFlapDrag;
// GLOBAL: SIM1 0x22021df8
double g_tailAdvance;
// GLOBAL: SIM1 0x22021e08
double g_tailTorqueCoefficient;
// GLOBAL: SIM1 0x22021e10
double g_tailLiftCoefficient;
// GLOBAL: SIM1 0x22021e18
double g_tailThrustFactor;
// GLOBAL: SIM1 0x22021e28
double g_tailDragCoefficient;
// GLOBAL: SIM1 0x22021e40
double g_tailTorque;
// GLOBAL: SIM1 0x22021e90
double g_tailDrag;
// GLOBAL: SIM1 0x220241c0
double g_tailBladeChord;
// GLOBAL: SIM1 0x22024248
double g_tailProfileDrag;
// GLOBAL: SIM1 0x22024c40
double g_tailRadius;
// GLOBAL: SIM1 0x22024ca8
double g_tailLiftSlope;
// GLOBAL: SIM1 0x22025388
double g_tailBladeFactor;
// GLOBAL: SIM1 0x22027470
double g_tailBladeInertia;
// GLOBAL: SIM1 0x22027628
double g_tailThrustScale;

// Original: SIM1.sim 0x2201ab00
// FUNCTION: SIM1 0x2201ab00
void ComputeTailRotor()
{
    g_tailTipSpeed = g_tailRadius * g_tailRotorRate;
    g_tailAdvance = g_rotorLateral / g_tailTipSpeed;
    g_tailInflow = (sin(g_rotorBeta) * g_rotorSpeed - g_tailInducedSpeed) / g_tailTipSpeed;
    g_tailLockNumber = pow(g_tailRadius, g_rotorRadiusExponent) *
        g_airDensity * g_tailLiftSlope / g_tailBladeInertia;
    double inflowSquared = pow(g_tailInflow, 2.0);
    g_tailFlowMagnitude = pow(inflowSquared + pow(g_tailInducedSpeed, 2.0), 0.5);
    g_tailInverseFlow = g_tailFlowMagnitude == 0.0 ? 0.0 : 1.0 / g_tailFlowMagnitude;

    // Evaluate the blade at the current azimuth using the preceding step's harmonics.
    double cosine = cos(g_rotorAzimuth);
    double sine = sin(g_rotorAzimuth);
    g_tailFlapAngle = g_tailConing - g_tailFlapCos * cosine - g_tailFlapSin * sine;
    g_tailFlapRate = (g_tailFlapCos * sine - g_tailFlapSin * cosine) * g_tailRotorRate;
    g_tailTangentialSpeed = g_tailAdvance * g_tailTipSpeed * sine + g_tailTipSpeed;
    g_tailNormalSpeed = g_tailTipSpeed * g_tailInflow -
        g_tailTipSpeed * g_tailInflow * g_tailFlapAngle * cosine - g_tailFlapRate * g_tailRadius;
    g_tailBladeAlpha = g_tailNormalSpeed / g_tailTangentialSpeed + g_tailRotorPitch;
    g_tailInducedAngle = (g_tailLiftCoefficient * 0.5 * g_tailInverseFlow + g_tailInflow) /
        g_tailAdvance;
    g_tailInducedSpeed = 0.1;

    double mu2 = pow(g_tailAdvance, 2.0);
    double densitySlope = g_airDensity * g_tailLiftSlope;
    g_tailLiftCoefficient = g_tailRotorPitch / 3.0 + g_tailRotorPitch * mu2 * 0.5 +
        g_tailInflow * 0.5;
    g_tailConing = (g_tailInflow * 0.3333 + g_tailRotorPitch * (mu2 + 1.0) * 0.25) *
        g_tailLockNumber * 0.5;
    g_tailFlapCos = ((g_tailRotorPitch * (8.0 / 3.0) + g_tailInflow + g_tailInflow) *
        g_tailAdvance) / (1.0 - mu2 * 0.5);
    g_tailFlapSin = g_tailAdvance * g_tailConing * 4.0 / ((1.0 + mu2 * 0.5) * 3.0);
    g_tailThrustFactor = g_tailBladeFactor * g_tailRadius * densitySlope * 0.5 *
        g_tailLiftCoefficient * g_tailBladeChord;
    g_tailTorqueCoefficient = g_tailProfileDrag * 0.25 / g_tailLiftSlope * (mu2 + 1.0) -
        g_tailInflow * g_tailRotorPitch * 0.3333 - inflowSquared * 0.5;
    g_tailRotorThrust = g_tailThrustFactor * g_tailTipSpeed * g_tailTipSpeed *
        g_tailThrustScale * g_tailBladeFactor;

    double cos2 = pow(g_tailFlapCos, 2.0);
    double coning2 = pow(g_tailConing, 2.0);
    double sin2 = pow(g_tailFlapSin, 2.0);
    g_tailFlapDrag = (coning2 * 0.5 + sin2 * 0.125 + cos2 * 0.375) * 0.5 * mu2;
    g_tailTorqueCoefficient -= (sin2 + cos2) * 0.125;
    g_tailTorqueCoefficient -= g_tailFlapDrag;
    g_tailTorqueCoefficient = g_tailAdvance * g_tailFlapSin * g_tailConing * 0.333 +
        (g_tailTorqueCoefficient - g_tailFlapCos * g_tailAdvance * g_tailInflow * 0.5);
    double scale = g_tailRadius * densitySlope;
    g_tailTorque = g_tailTorqueCoefficient * scale * 0.5 * g_tailRadius * g_tailTipSpeed * g_tailTipSpeed;
    g_tailDragCoefficient = g_tailAdvance * coning2 * 0.25 +
        (g_tailInflow * g_tailFlapCos * 0.75 + g_tailAdvance * cos2 * 0.25 +
         (g_tailFlapCos * g_tailRotorPitch * 0.333 + g_tailAdvance * g_tailProfileDrag *
          0.5 / g_tailLiftSlope - g_tailRotorPitch * g_tailAdvance * g_tailInflow * 0.5) -
         g_tailFlapSin * g_tailConing * 0.1667);
    g_tailDrag = g_tailDragCoefficient * scale * 0.5 * g_tailThrustScale *
        g_tailBladeFactor * g_tailTipSpeed * g_tailTipSpeed;
}
