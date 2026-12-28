#ifndef SIM1_MOTION_H
#define SIM1_MOTION_H

extern double g_stepSeconds, g_half, g_two;
extern double g_bodyX, g_bodyY, g_bodyZ;
extern double g_bodyPitchRate, g_bodyBankRate, g_bodyHeadingRate;
extern double g_worldX, g_worldY, g_worldZ;
extern double g_previousWorldX, g_previousWorldY, g_previousWorldZ;
extern double g_previousDw, g_previousDx, g_previousDy, g_previousDz;
extern double g_worldPitchRate, g_worldBankRate, g_worldHeadingRate;
extern double g_accelX, g_accelY, g_accelZ;
extern double g_pitchAccel, g_bankAccel, g_headingAccel;
extern double g_cosPitch, g_sinPitch, g_cosBank, g_sinBank;
extern double g_cosHeading, g_sinHeading;

extern double g_angleOfAttack, g_cosAlpha, g_sinAlpha;
void UpdateAirAngles();
void SumForcesAndMoments();
void ComputeAccelerations();
void IntegrateBodyVelocities();
void StopGroundDrift();
void IntegrateAttitude();
void IntegratePosition();
void UpdateWorldRates();

#endif
