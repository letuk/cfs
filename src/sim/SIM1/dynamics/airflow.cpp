#include <math.h>
#include "module/state.h"
#include "units.h"
#include "motion.h"
#include "airdata.h"
#include "aircraft/parameters.h"

extern double g_knotsToFeetPerSecond;

// GLOBAL: SIM1 0x2201d830
double g_radiansPerDegree = 0.017453292;
// GLOBAL: SIM1 0x2201d838
double g_degreesPerRadian = 57.29577951;
// GLOBAL: SIM1 0x2201d8f0
double g_inchesToFeet = 0.0833333;

// GLOBAL: SIM1 0x22021648
double g_airForward;
// GLOBAL: SIM1 0x22021650
double g_airLateral;
// GLOBAL: SIM1 0x22021658
double g_airVertical;
// GLOBAL: SIM1 0x22021710
double g_airSpeed;
// GLOBAL: SIM1 0x22021770
double g_alphaDegrees;
// GLOBAL: SIM1 0x22021778
double g_sideslip;
// GLOBAL: SIM1 0x22021780
double g_localSideslip;
// GLOBAL: SIM1 0x22021798
double g_cosBeta;
// GLOBAL: SIM1 0x220217a0
double g_sinBeta;
// GLOBAL: SIM1 0x220217d8
double g_cosLocalSideslip;
// GLOBAL: SIM1 0x220217e0
double g_verticalAirAngle;
// GLOBAL: SIM1 0x220217e8
short g_alphaUnits;
// GLOBAL: SIM1 0x220217ec
short g_betaUnits;
// GLOBAL: SIM1 0x220217f0
short g_sinAlphaUnits;
// GLOBAL: SIM1 0x220217f4
short g_cosAlphaUnits;
// GLOBAL: SIM1 0x220217f8
double g_alphaRate;
// GLOBAL: SIM1 0x22021800
double g_betaRate;

// GLOBAL: SIM1 0x220259e2
short g_stallAngleUnits;
// GLOBAL: SIM1 0x22025b8c
short g_incidenceUnits;
// GLOBAL: SIM1 0x220267b0
short g_lateralArmInches;
// GLOBAL: SIM1 0x22027480
int g_reportStall;

// Original: SIM1.sim 0x22016780
// FUNCTION: SIM1 0x22016780
void ComputeAirAngleRates()
{
    double longitudinal = g_airForward * g_airForward + g_airVertical * g_airVertical;
    if (longitudinal > 0.0)
        g_alphaRate = (g_airVertical * g_accelZ - g_airForward * g_accelY) / longitudinal;
    else
        g_alphaRate = 0.0;

    double speedRate = (g_airForward * g_accelZ + g_airLateral * g_accelX +
                        g_airVertical * g_accelY) / g_airSpeed;
    double denominator = cos(g_betaUnits * g_radiansPerAngleUnit) * g_airSpeed * g_airSpeed;
    if (denominator > 0.0)
        g_betaRate = (speedRate * g_airLateral - g_airSpeed * g_accelX) / denominator;
    else
        g_betaRate = 0.0;
}

// Original: SIM1.sim 0x22018330
// FUNCTION: SIM1 0x22018330
void UpdateAngleIndicator()
{
    double fraction = g_airForward > 40.0 ?
        g_angleOfAttack * 0.65 / (g_stallAngleUnits * g_radiansPerAngleUnit) : 0.0;
    ImportTable.global->angle_of_attack_ind = (unsigned short)
        ((1.0 - max(min(fraction, 1.0), 0.0)) * g_scale32767);
}

// Original: SIM1.sim 0x22018220
// FUNCTION: SIM1 0x22018220
void UpdateStallWarning()
{
    GLOBAL* state = ImportTable.global;
    double correction = (1.0 - state->realism_sense * 0.01) * g_radiansPerDegree * -4.0;
    double threshold = g_stallAngleUnits * g_radiansPerAngleUnit - correction;
    double minimumSpeed = g_referenceSpeedKnots * g_knotsToFeetPerSecond * 0.6;
    int previous = state->stall_warning;
    if (g_angleOfAttack >= threshold && g_airForward > minimumSpeed && state->ac_category == 0)
        state->stall_warning = 1;
    else
        state->stall_warning = 0;
    if (ImportTable.global->stall_warning != previous && ImportTable.global->aircraft_stall_horn_available) {
        WarningNotifications* audio = (WarningNotifications*)ImportTable.remaining[7].linkage;
        audio->set(7, ImportTable.global->stall_warning);
    }
    if (g_reportStall) {
        SimulatorOutput* output = (SimulatorOutput*)ImportTable.remaining[2].linkage;
        output->set(4, ImportTable.global->stall_warning);
    }
}

// Original: SIM1.sim 0x22017f10
// FUNCTION: SIM1 0x22017f10
void UpdateAirAngles()
{
    const double pi = 3.14159265359;
    const double epsilon = 1e-7;
    if (fabs(g_airForward) > epsilon) {
        g_angleOfAttack = atan(-g_airVertical / g_airForward) + g_incidenceUnits * g_radiansPerAngleUnit;
        if (g_airForward < 0.0) {
            if (g_airVertical > 0.0)
                g_angleOfAttack -= pi;
            else if (g_airVertical < 0.0)
                g_angleOfAttack += pi;
            else
                g_angleOfAttack = pi;
        }
    } else {
        g_angleOfAttack = g_airVertical >= 0.0 ? -pi / 2 : pi / 2;
    }
    g_cosAlpha = cos(g_angleOfAttack);
    g_alphaDegrees = g_degreesPerRadian * g_angleOfAttack;
    g_sinAlpha = sin(g_angleOfAttack);
    g_alphaUnits = (short)(g_angleUnitsPerRadian * g_angleOfAttack);
    g_sinAlphaUnits = (short)(g_scale32767 * g_sinAlpha);
    g_cosAlphaUnits = (short)(g_scale32767 * g_cosAlpha);

    if (g_airSpeed > epsilon)
        g_sideslip = asin(g_airLateral / g_airSpeed);
    else
        g_sideslip = g_airLateral >= 0.0 ? pi / 2 : -pi / 2;
    g_cosBeta = cos(g_sideslip);
    g_sinBeta = sin(g_sideslip);
    g_betaUnits = (short)(g_sideslip * g_angleUnitsPerRadian);

    // Both signs of vertical velocity take the same fallback in the retail code.
    g_verticalAirAngle = g_airSpeed > epsilon ? asin(-g_airVertical / g_airSpeed) : -pi / 2;
    if (g_airForward > epsilon)
        g_localSideslip = atan((g_airLateral + g_lateralArmInches * g_bodyHeadingRate * g_inchesToFeet)
                               / g_airForward);
    else if (g_airLateral + g_lateralArmInches * g_bodyHeadingRate * g_inchesToFeet > 0.0)
        g_localSideslip = pi / 2;
    else
        g_localSideslip = -pi / 2;
    g_cosLocalSideslip = cos(g_localSideslip);
    ComputeAirAngleRates();
    UpdateAngleIndicator();
    UpdateStallWarning();
}
