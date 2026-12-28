#ifndef SIM1_AERODYNAMICS_H
#define SIM1_AERODYNAMICS_H

extern unsigned short g_spanInches, g_chordInches;
extern unsigned g_wingArea;
extern double g_pressureArea, g_pressureAreaSpan, g_pressureAreaChord;
extern double g_sideRateScale, g_pitchRateScale, g_rollRateScale, g_pitchDampingScale;
extern double g_tailPitchScale, g_tailYawScale;
extern double g_outerRightEffectiveness, g_innerRightEffectiveness;
extern double g_outerLeftEffectiveness, g_innerLeftEffectiveness;
extern double g_leftElevatorEffectiveness, g_rightElevatorEffectiveness;
extern double g_rudderEffectiveness, g_leftAileronEffectiveness, g_rightAileronEffectiveness;
extern double g_aileronEffectiveness, g_wingEffectiveness, g_yawTrimEffectiveness;
extern double g_lift, g_drag, g_totalThrust;
extern double g_leftFlapDrag, g_rightFlapDrag, g_leftFlapLift, g_rightFlapLift;
extern double g_innerLeftLift, g_innerRightLift, g_outerLeftLift, g_outerRightLift;
extern double g_rudder, g_elevator, g_leftSpoiler, g_rightSpoiler;

void ComputeTailPressure();
void ComputeWingAngles();
void UpdateCoefficients();
void ComputeAeroScales();
void ComputeLift();
void ComputeDrag();
void SumEngineThrust();
void ComputeSideForce();
void ResolveLiftAndDrag();
void ComputePitchMoment();
void ComputeBankMoment();
void ComputeHeadingMoment();
void ComputeAerodynamics();

#endif
