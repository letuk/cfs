#include "aerodynamics.h"
#include "airdata.h"
#include "payload.h"
#include "engine/runtime.h"

extern double g_airDensity, g_dynamicPressure, g_inchesToFeet;

// GLOBAL: SIM1 0x22025ee4
unsigned short g_chordInches;
// GLOBAL: SIM1 0x220267b8
unsigned g_wingArea;
// GLOBAL: SIM1 0x220219f0
double g_spanTime;
// GLOBAL: SIM1 0x220219f8
double g_chordTime;
// GLOBAL: SIM1 0x22021890
double g_pressureAreaSpan;
// GLOBAL: SIM1 0x22021898
double g_pressureAreaChord;
// GLOBAL: SIM1 0x22021388
double g_rollRateScale;
// GLOBAL: SIM1 0x22021398
double g_pitchDampingScale;
// GLOBAL: SIM1 0x220213a0
double g_tailPitchScale;
// GLOBAL: SIM1 0x220213a8
double g_tailYawScale;
// GLOBAL: SIM1 0x22027928
double g_wingEffectiveness;
// GLOBAL: SIM1 0x22027940
double g_leftAileronEffectiveness;
// GLOBAL: SIM1 0x22027920
double g_rightAileronEffectiveness;
// GLOBAL: SIM1 0x22027938
double g_aileronEffectiveness;
// GLOBAL: SIM1 0x220278a8
double g_yawTrimEffectiveness;

// Original: SIM1.sim 0x22006960
// FUNCTION: SIM1 0x22006960
void ComputeAeroScales()
{
    double chord = g_chordInches, span = g_spanInches, area = g_wingArea;
    g_chordTime = g_inchesToFeet * chord * 0.5 / g_airSpeed;
    g_spanTime = g_inchesToFeet * span * 0.5 / g_airSpeed;
    double damping = g_airDensity * g_airSpeed * area * 0.006944444;
    g_pressureArea = g_dynamicPressure * area;
    double tail = (g_engine1.slipstream + g_airSpeed) * g_airDensity * area * 0.006944444;
    double rate = g_airDensity * g_airSpeed * g_inchesToFeet * area;
    double moment = g_dynamicPressure * area * g_inchesToFeet;
    g_pressureAreaSpan = moment * span;
    g_pressureAreaChord = moment * chord;
    g_sideRateScale = rate * span * 0.25;
    g_rollRateScale = damping * span * span * 0.25;
    g_pitchRateScale = rate * chord * 0.25;
    g_pitchDampingScale = damping * chord * chord * 0.25;
    g_tailPitchScale = tail * chord * chord * 0.25;
    g_tailYawScale = tail * span * chord * 0.25;

    const LoadConfiguration* config = g_aircraft.data->loads;
    if (g_aircraft.surfaces && config) {
        g_outerLeftEffectiveness = 1.0 - g_aircraft.surfaces[config->outerLeft].lossPercent * 0.01;
        g_innerLeftEffectiveness = 1.0 - g_aircraft.surfaces[config->innerLeft].lossPercent * 0.01;
        g_innerRightEffectiveness = 1.0 - g_aircraft.surfaces[config->innerRight].lossPercent * 0.01;
        g_outerRightEffectiveness = 1.0 - g_aircraft.surfaces[config->outerRight].lossPercent * 0.01;
        g_wingEffectiveness = g_outerRightEffectiveness + g_innerRightEffectiveness +
                              g_innerLeftEffectiveness + g_outerLeftEffectiveness;
        g_rudderEffectiveness = 1.0 - g_aircraft.surfaces[config->rudder].lossPercent * 0.01;
        g_leftElevatorEffectiveness = 1.0 - g_aircraft.surfaces[config->leftElevator].lossPercent * 0.01;
        g_rightElevatorEffectiveness = 1.0 - g_aircraft.surfaces[config->rightElevator].lossPercent * 0.01;
        g_leftAileronEffectiveness = 1.0 - g_aircraft.surfaces[config->leftAileron].lossPercent * 0.01;
        g_rightAileronEffectiveness = 1.0 - g_aircraft.surfaces[config->rightAileron].lossPercent * 0.01;
        g_aileronEffectiveness = (g_rightAileronEffectiveness + g_leftAileronEffectiveness) * 0.5;
        g_yawTrimEffectiveness = g_rudderEffectiveness;
    } else {
        g_outerLeftEffectiveness = 1.0;
        g_innerLeftEffectiveness = 1.0;
        g_innerRightEffectiveness = 1.0;
        g_outerRightEffectiveness = 1.0;
        g_wingEffectiveness = 4.0;
        g_rudderEffectiveness = 1.0;
        g_leftElevatorEffectiveness = 1.0;
        g_rightElevatorEffectiveness = 1.0;
        g_leftAileronEffectiveness = 1.0;
        g_rightAileronEffectiveness = 1.0;
        g_aileronEffectiveness = 1.0;
        g_yawTrimEffectiveness = 1.0;
    }
}
