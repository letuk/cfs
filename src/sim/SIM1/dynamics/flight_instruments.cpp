#include <math.h>
#include "module/state.h"
#include "engine/runtime.h"
#include "units.h"
#include "motion.h"
#include "airdata.h"

extern double g_bank, g_gravity;
double AddAngles(double angle, double delta);

// GLOBAL: SIM1 0x220213c8
double g_indicatedPitch;
// GLOBAL: SIM1 0x220213d0
double g_indicatedBank;

// GLOBAL: SIM1 0x2201d458
double g_gyroResponse = 1.0;
// GLOBAL: SIM1 0x2201d460
double g_gyroResponseRate = 0.12;
// GLOBAL: SIM1 0x2201d468
double g_pitchDrift = -0.3 / 57.3;
// GLOBAL: SIM1 0x2201d470
double g_bankDrift = 0.5 / 57.3;
// GLOBAL: SIM1 0x2201d478
double g_pitchRecovery = -10.0 / 57.3;
// GLOBAL: SIM1 0x2201d480
double g_bankRecovery = -10.0 / 57.3;
// GLOBAL: SIM1 0x2201d488
double g_pitchStop = -20.0 / 57.3;
// GLOBAL: SIM1 0x2201d490
double g_bankStop = 29.0 / 57.3;
// GLOBAL: SIM1 0x2201d498
double g_gyroRecoveryTime = 30.0;
// GLOBAL: SIM1 0x2201d4a0
double g_minSuction = 4.4;
// GLOBAL: SIM1 0x2201d4a8
double g_pumpThreshold = 300.0;
// GLOBAL: SIM1 0x2201d4b0
double g_suctionSlope = 0.00031579;
// GLOBAL: SIM1 0x2201d4b8
double g_suctionBase = 4.35;
// GLOBAL: SIM1 0x2201d4c0
int g_previousVacuumFailure = 1;
// GLOBAL: SIM1 0x220213b8
double g_indicatedPitchDegrees;
// GLOBAL: SIM1 0x220213c0
double g_indicatedBankDegrees;
// GLOBAL: SIM1 0x220213d8
double g_gyroPitchError;
// GLOBAL: SIM1 0x220213e0
double g_gyroBankError;
// GLOBAL: SIM1 0x220213e8
double g_gyroRecoverySeconds;
// GLOBAL: SIM1 0x220213f0
int g_gyroRecovering;
// GLOBAL: SIM1 0x220213f4
int g_vacuumFailure;
// GLOBAL: SIM1 0x220213f8
double g_gyroPitch;
// GLOBAL: SIM1 0x22021400
double g_gyroBank;
// GLOBAL: SIM1 0x22021408
double g_previousGyroPitch;
// GLOBAL: SIM1 0x22021410
double g_previousGyroBank;
// GLOBAL: SIM1 0x22021c00
double g_turnBall;

// Original: SIM1.sim 0x22008080
// FUNCTION: SIM1 0x22008080
void UpdateAttitudeIndicator()
{
    const double pi = 3.14159265359;
    g_previousGyroPitch = g_gyroPitch;
    g_previousGyroBank = g_gyroBank;
    g_gyroPitch = g_inverse65535 * g_radiansPerAngleUnit * ImportTable.state->attitude[0];
    if (g_gyroPitch > pi)
        g_gyroPitch -= g_two * pi;
    g_gyroBank = g_inverse65535 * g_radiansPerAngleUnit * ImportTable.state->attitude[1];
    if (g_gyroBank > pi)
        g_gyroBank -= g_two * pi;

    if (!ImportTable.global->pp_attitude && !g_vacuumFailure) {
        if (g_gyroRecovering && g_gyroRecoverySeconds < g_gyroRecoveryTime) {
            g_gyroPitchError *= 1.0 + g_pitchRecovery * g_stepSeconds;
            g_gyroBankError *= 1.0 + g_bankRecovery * g_stepSeconds;
            g_indicatedPitch = AddAngles(g_gyroPitch, g_gyroPitchError);
            g_indicatedBank = AddAngles(g_gyroBank, g_gyroBankError);
            if (g_gyroResponse < 1.0)
                g_gyroResponse += g_gyroResponseRate * g_stepSeconds;
            else
                g_gyroResponse = 1.0;
            g_gyroRecoverySeconds += g_stepSeconds;
        } else {
            // Normal indications use the signed angles directly, without wrapping.
            g_indicatedPitch = g_inverse65535 * g_radiansPerAngleUnit * (int)ImportTable.state->attitude[0];
            g_indicatedBank = g_inverse65535 * g_radiansPerAngleUnit * (int)ImportTable.state->attitude[1];
            g_gyroResponse = 1.0;
            g_gyroRecovering = 0;
            g_gyroBankError = g_gyroPitchError = 0.0;
        }
    } else {
        if (g_gyroResponse > 0.0)
            g_gyroResponse -= g_gyroResponseRate * g_stepSeconds;
        else
            g_gyroResponse = 0.0;

        g_gyroPitchError += g_pitchDrift * g_stepSeconds;
        g_gyroBankError += g_bankDrift * g_stepSeconds;
        if (g_gyroPitchError <= g_pitchStop) {
            g_indicatedPitch += g_pitchDrift;
            if (g_indicatedPitch <= g_pitchStop)
                g_indicatedPitch = g_pitchStop;
        } else {
            g_indicatedPitch = g_gyroPitch + AddAngles(g_gyroPitch, -g_previousGyroPitch) *
                               g_gyroResponse + g_gyroPitchError;
        }
        if (g_gyroBankError >= g_bankStop) {
            g_indicatedBank += g_bankDrift;
            if (g_indicatedBank >= g_bankStop)
                g_indicatedBank = g_bankStop;
        } else {
            g_indicatedBank = g_gyroBank + AddAngles(g_gyroBank, -g_previousGyroBank) *
                              g_gyroResponse + g_gyroBankError;
        }
        g_gyroRecovering = 1;
        g_gyroRecoverySeconds = 0.0;
    }
    g_indicatedPitchDegrees = g_indicatedPitch * (180.0 / pi);
    g_indicatedBankDegrees = g_indicatedBank * (180.0 / pi);
}

// Original: SIM1.sim 0x22008490
// FUNCTION: SIM1 0x22008490
void UpdateHeadingFailure()
{
    if (g_vacuumFailure == 1 && g_previousVacuumFailure == 0)
        ImportTable.global->pp_heading = 1;
    else if (g_vacuumFailure == 0 && g_previousVacuumFailure == 1)
        ImportTable.global->pp_heading = 0;
    g_previousVacuumFailure = g_vacuumFailure;
}

// Original: SIM1.sim 0x220084e0
// FUNCTION: SIM1 0x220084e0
void UpdateVacuumPump()
{
    if (!ImportTable.global->pp_vacuum) {
        if (g_rpmScale) {
            // Only engine one uses the scaled product. The other three use integer division.
            double rpm = ImportTable.global->eng1.n2_rpm * g_rpmScale * g_inverse65535;
            if (rpm > g_pumpThreshold)
                ImportTable.global->suction_pressure = g_suctionSlope * rpm + g_suctionBase;
            else if ((rpm = ImportTable.global->eng2.n2_rpm / g_rpmScale) > g_pumpThreshold)
                ImportTable.global->suction_pressure = g_suctionSlope * rpm + g_suctionBase;
            else if ((rpm = ImportTable.global->eng3.n2_rpm / g_rpmScale) > g_pumpThreshold)
                ImportTable.global->suction_pressure = g_suctionSlope * rpm + g_suctionBase;
            else if ((rpm = ImportTable.global->eng4.n2_rpm / g_rpmScale) > g_pumpThreshold)
                ImportTable.global->suction_pressure = g_suctionSlope * rpm + g_suctionBase;
            else
                ImportTable.global->suction_pressure = 0.0;
            if (ImportTable.global->suction_pressure < g_minSuction)
                g_vacuumFailure = 1;
            else
                g_vacuumFailure = 0;
        } else {
            ImportTable.global->suction_pressure = 0.0;
            g_vacuumFailure = 0;
        }
    } else {
        ImportTable.global->suction_pressure = 0.0;
        g_vacuumFailure = 1;
    }
}

// Original: SIM1.sim 0x22016480
// FUNCTION: SIM1 0x22016480
void UpdateMagneticCompass()
{
    const double pi = 3.14159265359;
    const PositionComponent& latitude = ImportTable.state->position[0];
    // Retail stores both intermediate results as doubles at 0x220164e7
    // and 0x2201650c before applying the turn and acceleration terms.
    volatile double dip = sin(((long)latitude.whole + latitude.fraction * g_inverse65535) * 1.57052e-7);
    volatile double heading = ((int)ImportTable.state->attitude[2] * g_inverse65535 -
                      (short)ImportTable.global->magvar) * g_radiansPerAngleUnit;
    double turn = g_cosHeading * g_sinBank * 3.0 * dip;
    if (turn > pi)
        turn = pi;
    if (turn < -pi)
        turn = -pi;
    double acceleration = g_sinHeading * g_accelZ * -0.1 * dip;
    if (acceleration > pi)
        acceleration = pi;
    if (acceleration < -pi)
        acceleration = -pi;
    double indication = turn + acceleration + heading;
    if (indication > 2.0 * pi)
        indication -= 2.0 * pi;
    else if (indication < 0.0)
        indication += 2.0 * pi;
    ImportTable.global->whiskey_compass_ind_deg = indication * g_degreesPerRadian;
}

// Original: SIM1.sim 0x220165c0
// FUNCTION: SIM1 0x220165c0
void UpdateTurnBall()
{
    const double halfPi = 1.570796326795;
    double bank;
    if (fabs(g_bank - halfPi) < 0.0001)
        bank = 1.553;
    else if (fabs(g_bank + halfPi) < 0.0001)
        bank = -1.553;
    else if (g_bank <= halfPi && g_bank >= -halfPi)
        bank = g_bank;
    else
        bank = -g_bank;

    double rate = fabs(g_airSpeed) < 1.0 ? 0.0 : tan(bank) * g_gravity / (g_airSpeed + 1.0);
    double target = g_accelX * 0.03 - (rate + g_bodyHeadingRate) * 11.0;
    target = max(min(target, 1.0), -1.0);
    double response;
    if ((target > g_turnBall && g_turnBall < 0.0) || (target < g_turnBall && g_turnBall > 0.0))
        response = 0.8;
    else
        response = 0.4;
    g_turnBall += (target - g_turnBall) * response * g_stepSeconds;
    if (ImportTable.global->auto_coord)
        g_turnBall *= 0.125;
    ImportTable.global->turn_coordinator_ball = (char)(g_turnBall * 127.0);
}
