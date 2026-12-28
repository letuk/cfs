#include "rotation.h"
#include "module/services.h"
#include <math.h>
#include "motion.h"
#include "engine/runtime.h"

// The scalar stores in the retail update loop use X, Y, Z for forces
// and pitch, bank, heading for moments.
// GLOBAL: SIM1 0x220214e8
double g_aeroX;
// GLOBAL: SIM1 0x220214f0
double g_aeroY;
// GLOBAL: SIM1 0x220214f8
double g_aeroZ;
// GLOBAL: SIM1 0x22021500
double g_contactX;
// GLOBAL: SIM1 0x22021508
double g_contactY;
// GLOBAL: SIM1 0x22021510
double g_contactZ;
// GLOBAL: SIM1 0x22021518
double g_appliedX;
// GLOBAL: SIM1 0x22021520
double g_appliedY;
// GLOBAL: SIM1 0x22021528
double g_appliedZ;
// GLOBAL: SIM1 0x22021530
double g_forceX;
// GLOBAL: SIM1 0x22021538
double g_forceY;
// GLOBAL: SIM1 0x22021540
double g_forceZ;
// GLOBAL: SIM1 0x22021548
double g_gravityX;
// GLOBAL: SIM1 0x22021550
double g_gravityY;
// GLOBAL: SIM1 0x22021558
double g_gravityZ;
// GLOBAL: SIM1 0x22021588
double g_aeroPitch;
// GLOBAL: SIM1 0x22021590
double g_aeroBank;
// GLOBAL: SIM1 0x22021598
double g_aeroHeading;
// GLOBAL: SIM1 0x220215a0
double g_contactPitch;
// GLOBAL: SIM1 0x220215a8
double g_contactBank;
// GLOBAL: SIM1 0x220215b0
double g_contactHeading;
// GLOBAL: SIM1 0x220215b8
double g_appliedPitch;
// GLOBAL: SIM1 0x220215c0
double g_appliedBank;
// GLOBAL: SIM1 0x220215c8
double g_appliedHeading;
// GLOBAL: SIM1 0x220215d0
double g_pitchMoment;
// GLOBAL: SIM1 0x220215d8
double g_bankMoment;
// GLOBAL: SIM1 0x220215e0
double g_headingMoment;

// GLOBAL: SIM1 0x22022088
double g_transientY;
// GLOBAL: SIM1 0x22022090
double g_transientZ;
// GLOBAL: SIM1 0x22022080
double g_transientX;
// GLOBAL: SIM1 0x220227a8
double g_transientSeconds;
// GLOBAL: SIM1 0x22021a20
unsigned g_mass;
// GLOBAL: SIM1 0x220218a8
double g_bankInertia;
// GLOBAL: SIM1 0x220218b0
double g_pitchInertia;
// GLOBAL: SIM1 0x220218b8
double g_headingInertia;
// GLOBAL: SIM1 0x220218c0
double g_productInertia;
// GLOBAL: SIM1 0x2201d1c8
double g_inertiaScale = 1.0;
// GLOBAL: SIM1 0x2201d938
double g_half = 0.5;

// GLOBAL: SIM1 0x220215e8
double g_accelX;
// GLOBAL: SIM1 0x220215f0
double g_accelY;
// GLOBAL: SIM1 0x220215f8
double g_accelZ;
// GLOBAL: SIM1 0x22021600
double g_previousAccelX;
// GLOBAL: SIM1 0x22021608
double g_previousAccelY;
// GLOBAL: SIM1 0x22021610
double g_previousAccelZ;
// GLOBAL: SIM1 0x22021618
double g_pitchAccel;
// GLOBAL: SIM1 0x22021620
double g_bankAccel;
// GLOBAL: SIM1 0x22021628
double g_headingAccel;
// GLOBAL: SIM1 0x22021630
double g_previousPitchAccel;
// GLOBAL: SIM1 0x22021638
double g_previousBankAccel;
// GLOBAL: SIM1 0x22021640
double g_previousHeadingAccel;
// GLOBAL: SIM1 0x220216c0
double g_windPitchRate;
// GLOBAL: SIM1 0x220216c8
double g_windBankRate;
// GLOBAL: SIM1 0x220216d0
double g_windHeadingRate;
// GLOBAL: SIM1 0x22021768
double g_angleOfAttack;
// GLOBAL: SIM1 0x22021788
double g_cosAlpha;
// GLOBAL: SIM1 0x22021790
double g_sinAlpha;

// The original writes these components directly into the third force and
// moment group. The source of the scalar inputs is still unidentified.
// GLOBAL: SIM1 0x22021320
double g_forceDelta;
// GLOBAL: SIM1 0x22021328
double g_forceReference;
// GLOBAL: SIM1 0x22021330
double g_forceInput;
// GLOBAL: SIM1 0x22021338
double g_forceGain;
// GLOBAL: SIM1 0x22021340
double g_forceMagnitude;
// GLOBAL: SIM1 0x22021348
double g_forceArmX;
// GLOBAL: SIM1 0x22021350
double g_forceArmY;
// GLOBAL: SIM1 0x22021358
double g_forceArmZ;
// GLOBAL: SIM1 0x22021360
double g_horizontalFactor;
// GLOBAL: SIM1 0x22021368
double g_verticalFactor;
// GLOBAL: SIM1 0x22021370
double g_forwardFactor;
// GLOBAL: SIM1 0x22021378
double g_lateralFactor;

// Original: SIM1.sim 0x22007d80
// FUNCTION: SIM1 0x22007d80
void ComputeAppliedForce()
{
    g_forceDelta = g_forceInput - g_forceReference;
    g_forceMagnitude = g_forceGain * g_forceDelta;
    g_appliedX = g_lateralFactor * g_horizontalFactor * g_forceMagnitude;
    g_appliedY = g_verticalFactor * g_forceMagnitude;
    g_appliedZ = g_forwardFactor * g_horizontalFactor * g_forceMagnitude;
    g_appliedPitch = g_forceArmY * g_appliedZ - g_forceArmZ * g_appliedY;
    g_appliedBank = g_forceArmX * g_appliedY - g_forceArmY * g_appliedX;
    g_appliedHeading = g_forceArmZ * g_appliedX - g_forceArmX * g_appliedZ;
}

// Original: SIM1.sim 0x22002fd0
// FUNCTION: SIM1 0x22002fd0
void SumForcesAndMoments()
{
    g_forceZ = g_gravityZ + g_appliedZ + g_contactZ + g_aeroZ;
    g_forceX = g_gravityX + g_appliedX + g_contactX + g_aeroX;
    g_forceY = g_gravityY + g_appliedY + g_contactY + g_aeroY;
    g_pitchMoment = g_appliedPitch + g_contactPitch + g_aeroPitch;
    g_bankMoment = g_appliedBank + g_contactBank + g_aeroBank;
    g_headingMoment = g_appliedHeading + g_contactHeading + g_aeroHeading;

    if (g_transientSeconds > 0.0) {
        g_forceX += g_transientX;
        g_forceY += g_transientY;
        g_forceZ += g_transientZ;

        double pitch = 2.0 * sqrt(g_transientZ * g_transientZ + g_transientY * g_transientY);
        if (g_transientZ * g_transientY < 0.0)
            pitch = -pitch;
        double bank = 2.0 * sqrt(g_transientX * g_transientX + g_transientY * g_transientY);
        if (g_transientX * g_transientY > 0.0)
            bank = -bank;
        double heading = 2.0 * sqrt(g_transientX * g_transientX + g_transientZ * g_transientZ);
        if (g_transientX * g_transientZ > 0.0)
            heading = -heading;

        g_pitchMoment += pitch;
        g_bankMoment += bank;
        g_headingMoment += heading;
        g_transientSeconds -= g_stepSeconds;
        if (g_transientSeconds <= 0.0)
            g_transientSeconds = 0.0;
    } else {
        g_transientX = 0.0;
        g_transientY = 0.0;
        g_transientZ = 0.0;
    }
}

// Reconstruction-only helper for repeated symmetric limits.
static inline void LimitComponent(double& value, double maximum)
{
    if (value > maximum)
        value = maximum;
    if (value < -maximum)
        value = -maximum;
}

// Original: SIM1.sim 0x22003250
// FUNCTION: SIM1 0x22003250
void ComputeAccelerations()
{
    const double mass = g_mass;
    const double p = g_bodyBankRate;
    const double q = g_bodyPitchRate;
    const double r = g_bodyHeadingRate;

    g_previousAccelX = g_accelX;
    g_previousAccelY = g_accelY;
    g_previousAccelZ = g_accelZ;
    g_accelX = g_forceX / mass + p * g_bodyY - r * g_bodyZ;
    g_accelY = g_forceY / mass + q * g_bodyZ - p * g_bodyX;
    g_accelZ = g_forceZ / mass + r * g_bodyX - q * g_bodyY;
    LimitComponent(g_accelX, 216.7);
    LimitComponent(g_accelY, 216.7);
    LimitComponent(g_accelZ, 216.7);

    // Both cross terms use the accelerations from the preceding step.
    g_previousPitchAccel = g_pitchAccel;
    g_previousBankAccel = g_bankAccel;
    g_previousHeadingAccel = g_headingAccel;
    g_pitchAccel = ((g_headingInertia - g_bankInertia) * r * p
                  + (p * p - r * r) * g_productInertia + g_pitchMoment)
                  / (g_inertiaScale * g_pitchInertia);
    g_bankAccel = ((g_pitchInertia - g_headingInertia) * r * q + g_bankMoment
                 - (p * q + g_previousHeadingAccel) * g_productInertia)
                 / (g_inertiaScale * g_bankInertia);
    g_headingAccel = ((g_bankInertia - g_pitchInertia) * p * q
                    + (r * q - g_previousBankAccel) * g_productInertia + g_headingMoment)
                    / (g_inertiaScale * g_headingInertia);
    LimitComponent(g_pitchAccel, 5.23);
    LimitComponent(g_bankAccel, 5.23);
    LimitComponent(g_headingAccel, 5.23);
}

// Reconstruction-only helper. A clipped rate also changes the next step's inertia.
static inline bool LimitRate(double& rate, double maximum)
{
    if (rate > maximum) {
        rate = maximum;
        return true;
    }
    if (rate < -maximum) {
        rate = -maximum;
        return true;
    }
    return false;
}

// Original: SIM1.sim 0x22003650
// FUNCTION: SIM1 0x22003650
void IntegrateBodyVelocities()
{
    // Trapezoidal integration. The retail x87 code subtracts a negative half step.
    const double halfStep = -0.5;
    g_bodyX -= (g_previousAccelX + g_accelX) * g_stepSeconds * halfStep;
    g_bodyY -= (g_previousAccelY + g_accelY) * g_stepSeconds * halfStep;
    g_bodyZ -= (g_previousAccelZ + g_accelZ) * g_stepSeconds * halfStep;
    LimitComponent(g_bodyX, 4500.0);
    LimitComponent(g_bodyY, 4500.0);
    LimitComponent(g_bodyZ, 4500.0);

    g_bodyPitchRate -= (g_previousPitchAccel + g_pitchAccel) * g_stepSeconds * halfStep;
    g_bodyBankRate -= (g_previousBankAccel + g_bankAccel) * g_stepSeconds * halfStep;
    g_bodyHeadingRate -= (g_previousHeadingAccel + g_headingAccel) * g_stepSeconds * halfStep;

    double c = g_cosAlpha, s = g_sinAlpha;
    if (g_angleOfAttack < g_half * -3.14159265359 || g_angleOfAttack > g_half * 3.14159265359) {
        c = -c;
        s = -s;
    }
    g_windPitchRate = g_bodyPitchRate;
    g_windBankRate = c * g_bodyBankRate - s * g_bodyHeadingRate;
    g_windHeadingRate = s * g_bodyBankRate + c * g_bodyHeadingRate;

    bool limited = LimitRate(g_bodyPitchRate, 4.363);
    limited |= LimitRate(g_bodyBankRate, 7.33);
    limited |= LimitRate(g_bodyHeadingRate, 3.491);
    limited |= LimitRate(g_windPitchRate, 4.363);
    limited |= LimitRate(g_windBankRate, 7.33);
    limited |= LimitRate(g_windHeadingRate, 3.491);
    if (limited)
        g_inertiaScale *= 1.01;
    else {
        g_inertiaScale *= 0.98;
        if (g_inertiaScale <= 1.0)
            g_inertiaScale = 1.0;
    }
}

// Original: SIM1.sim 0x22003d90
// FUNCTION: SIM1 0x22003d90
void UpdateWorldRates()
{
    if (g_cosPitch > 1.0e-7) {
        g_worldHeadingRate = (g_cosBank * g_bodyHeadingRate + g_sinBank * g_bodyPitchRate) / g_cosPitch;
        g_worldPitchRate = g_cosBank * g_bodyPitchRate - g_sinBank * g_bodyHeadingRate;
        g_worldBankRate = g_sinPitch * g_worldHeadingRate + g_bodyBankRate;
    }
}

// Original: SIM1.sim 0x22017540
// FUNCTION: SIM1 0x22017540
void ResetAngularMotion()
{
    g_bodyPitchRate = 0.0;
    g_bodyBankRate = 0.0;
    g_bodyHeadingRate = 0.0;
    g_windPitchRate = 0.0;
    g_windBankRate = 0.0;
    g_windHeadingRate = 0.0;
    g_pitchAccel = 0.0;
    g_bankAccel = 0.0;
    g_headingAccel = 0.0;
    g_previousPitchAccel = 0.0;
    g_previousBankAccel = 0.0;
    g_previousHeadingAccel = 0.0;
}

extern double g_airForward, g_airLateral, g_airVertical;

// Original: SIM1.sim 0x22017640
// FUNCTION: SIM1 0x22017640
void ResetLinearMotion()
{
    g_accelX = 0.0;
    g_accelY = 0.0;
    g_accelZ = 0.0;
    g_previousAccelX = 0.0;
    g_previousAccelY = 0.0;
    g_previousAccelZ = 0.0;
    g_airForward = 0.0;
    g_airLateral = 0.0;
    g_airVertical = 0.0;
    g_bodyX = 0.0;
    g_bodyY = 0.0;
    g_bodyZ = 0.0;
    g_worldX = 0.0;
    g_worldY = 0.0;
    g_worldZ = 0.0;
    g_previousWorldX = 0.0;
    g_previousWorldY = 0.0;
    g_previousWorldZ = 0.0;
    g_engine1.thrust = 0.0;
    g_engine2.thrust = 0.0;
    g_engine3.thrust = 0.0;
    g_engine4.thrust = 0.0;
}

struct PositionServices {
    FS6LINK header;
    void* unknown18[15];
    void (*bearing)(const LATLONALTPBH*, const void*, int, unsigned*, unsigned*, unsigned*);
    void* unknown58[35];
    void (*direction)(double*, double*, const LATLONALTPBH*, const void*);
};
typedef char CheckPositionServices[offsetof(PositionServices, bearing) == 0x54 &&
    offsetof(PositionServices, direction) == 0xe4 ? 1 : -1];

// Original: SIM1.sim 0x22017800
// FUNCTION: SIM1 0x22017800
void AddTransientForce(const void* origin, double magnitude, double seconds, double radius)
{
    extern double g_positionToFeet;
    double direction[3], distance;
    PositionServices* positions = (PositionServices*)ImportTable.remaining[8].linkage;
    positions->direction(direction, &distance, &ImportTable.global->plane0time.llapbh, origin);
    double feet = distance * g_positionToFeet;
    if (feet < radius) {
        TransformVector(&direction[2], &direction[0], &direction[1], g_rotation);
        double scale = (1.0 - feet / radius) * magnitude;
        g_transientX += direction[0] * scale;
        g_transientY += direction[1] * scale;
        g_transientZ += direction[2] * scale;
        if (seconds > g_transientSeconds)
            g_transientSeconds = seconds;

        unsigned range, bearing, elevation;
        positions->bearing(&ImportTable.global->plane0time.llapbh, origin, 3,
                           &range, &bearing, &elevation);
        ((SimulatorOutput*)ImportTable.remaining[2].linkage)->set(14,
            (int)((bearing & 0xffff) * (360.0 / 65536.0)));
    }
}
