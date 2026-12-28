#include "aircraft/parameters.h"
#include <math.h>
#include "module/state.h"
#include "dynamics/units.h"
#include "controls.h"
#include "dynamics/payload.h"
#include "dynamics/airdata.h"
#include "dynamics/aerodynamics.h"
#include "dynamics/coefficients.h"
#include "actuators.h"

extern double g_fullFlap;

// GLOBAL: SIM1 0x22022e20
ActuatorSource* g_actuatorSources[4];
// GLOBAL: SIM1 0x22025a40
ActuatorParameters g_actuatorParameters;
// GLOBAL: SIM1 0x2201d108
double g_actuatorSupply = 1.0;
// GLOBAL: SIM1 0x22023864
int g_autoSpoilers;
// GLOBAL: SIM1 0x220212b0
unsigned long g_previousArmed;
// GLOBAL: SIM1 0x220212ac
int g_autoDeployed;
// GLOBAL: SIM1 0x220218dc
int g_contactState;
// GLOBAL: SIM1 0x22021930
double g_leftSpoilerTarget;
// GLOBAL: SIM1 0x22021938
double g_rightSpoilerTarget;
// GLOBAL: SIM1 0x22024dd8
double g_fullSpoiler;
// GLOBAL: SIM1 0x220266a4
int g_spoilerons;
// GLOBAL: SIM1 0x22025a90
double g_spoilerFlapThreshold;
// GLOBAL: SIM1 0x220267c0
double g_spoilerDeadband;
// GLOBAL: SIM1 0x22026490
double g_spoilerGain;
// GLOBAL: SIM1 0x22027488
double g_spoilerSeconds;
// GLOBAL: SIM1 0x220241f4
int g_flapDrive;
// GLOBAL: SIM1 0x22021950
double g_leftFlapTarget;
// GLOBAL: SIM1 0x22021958
double g_rightFlapTarget;
// GLOBAL: SIM1 0x22027638
double g_flapSeconds;
// GLOBAL: SIM1 0x220212b4
int g_flapMoving;

// Original: SIM1.sim 0x220018c0
// FUNCTION: SIM1 0x220018c0
void UpdateActuatorSupply()
{
    if (g_actuatorParameters.sourceCount > 0) {
        g_actuatorSupply = 0.0;
        for (unsigned i = 0; i < g_actuatorParameters.sourceCount; ++i)
            g_actuatorSupply += g_actuatorSources[i]->output / g_actuatorParameters.nominalOutput;
        if (g_actuatorSupply >= 1.0)
            g_actuatorSupply = 1.0;
    } else {
        g_actuatorSupply = 1.0;
    }
}

// Original: SIM1.sim 0x22001930
// FUNCTION: SIM1 0x22001930
void UpdateSpoilers()
{
    const unsigned armedPosition = 4800, fullPosition = 16383;
    if (g_autoSpoilers == 1) {
        if (ImportTable.global->spoilers_armed == 1 && g_previousArmed == 0)
            ImportTable.global->spoilers_handle_pos = armedPosition;
        if (ImportTable.global->spoilers_armed == 0 && g_previousArmed == 1 &&
            ImportTable.global->spoilers_handle_pos == armedPosition)
            ImportTable.global->spoilers_handle_pos = 0;
        g_previousArmed = ImportTable.global->spoilers_armed;
    }

    if (g_autoSpoilers == 1 && ImportTable.global->spoilers_armed == 1 && g_contactState == 2) {
        if (ImportTable.global->eng1.throttle_lvr_pos <= 0 && ImportTable.global->eng2.throttle_lvr_pos <= 0 &&
            ImportTable.global->eng3.throttle_lvr_pos <= 0 && ImportTable.global->eng4.throttle_lvr_pos <= 0) {
            ImportTable.global->spoilers_handle_pos = fullPosition;
            g_autoDeployed = 1;
        } else if (g_autoDeployed == 1) {
            ImportTable.global->spoilers_handle_pos = 0;
            ImportTable.global->spoilers_armed = 0;
            g_autoDeployed = 0;
        }
    }

    unsigned handle;
    if (g_autoSpoilers == 1) {
        unsigned position = ImportTable.global->spoilers_handle_pos;
        handle = position > armedPosition ?
                 (position - armedPosition) * fullPosition / (fullPosition - armedPosition) : 0;
    } else {
        handle = ImportTable.global->spoilers_handle_pos;
    }
    g_leftSpoilerTarget = handle * g_fullSpoiler * g_inverse16384;
    g_rightSpoilerTarget = g_leftSpoilerTarget;
    if (g_spoilerons && (g_leftFlap >= g_spoilerFlapThreshold || g_rightFlap >= g_spoilerFlapThreshold)) {
        if (g_rightAileron > g_spoilerDeadband) {
            g_rightSpoilerTarget += (g_rightAileron - g_spoilerDeadband) * g_spoilerGain;
            if (g_rightSpoilerTarget >= g_fullSpoiler) {
                g_leftSpoilerTarget -= g_rightSpoilerTarget - g_fullSpoiler;
                g_rightSpoilerTarget = g_fullSpoiler;
                if (g_leftSpoilerTarget <= 0.0)
                    g_leftSpoilerTarget = 0.0;
            }
        }
        if (g_leftAileron < -g_spoilerDeadband) {
            g_leftSpoilerTarget += (-g_leftAileron - g_spoilerDeadband) * g_spoilerGain;
            if (g_leftSpoilerTarget >= g_fullSpoiler) {
                g_rightSpoilerTarget -= g_leftSpoilerTarget - g_fullSpoiler;
                g_leftSpoilerTarget = g_fullSpoiler;
                if (g_rightSpoilerTarget <= 0.0)
                    g_rightSpoilerTarget = 0.0;
            }
        }
    }

    g_leftSpoiler = MoveActuator(g_leftSpoiler, g_leftSpoilerTarget, g_spoilerSeconds, 1.0, g_fullSpoiler);
    g_rightSpoiler = MoveActuator(g_rightSpoiler, g_rightSpoilerTarget, g_spoilerSeconds, 1.0, g_fullSpoiler);
    ImportTable.global->spoilers_left_pos = (unsigned long)(g_leftSpoiler * g_scale16383 / g_fullSpoiler);
    ImportTable.global->spoilers_right_pos = (unsigned long)(g_rightSpoiler * g_scale16383 / g_fullSpoiler);
}

// Original: SIM1.sim 0x22001cb0
// FUNCTION: SIM1 0x22001cb0
void UpdateFlaps()
{
    const LoadConfiguration* config = g_aircraft.data->loads;
    bool leftLocked = false, rightLocked = false;
    double factor = 1.0, leftLimit = 1.0, rightLimit = 1.0;
    if (g_aircraft.surfaces && config) {
        const SurfaceState& left = g_aircraft.surfaces[config->leftFlap];
        const SurfaceState& right = g_aircraft.surfaces[config->rightFlap];
        double leftLoss = left.lossPercent * 0.01;
        double rightLoss = right.lossPercent * 0.01;
        leftLimit = 1.0 - leftLoss;
        rightLimit = 1.0 - rightLoss;
        factor = 1.0 - (g_actuatorLimit - 1.0) * (rightLoss + leftLoss) * -0.5;
        leftLocked = (left.flags & 2) != 0;
        rightLocked = (right.flags & 2) != 0;
    }
    if (g_flapDrive == 1 || g_flapDrive == 2)
        factor = (1.0 - g_actuatorLimit) * g_actuatorSupply + g_actuatorLimit;
    else if (g_flapDrive == 0 && ImportTable.global->pp_elect == 1)
        leftLocked = rightLocked = true;

    if (leftLocked) {
        g_leftFlapTarget = g_leftFlap;
    } else {
        g_leftFlapTarget = ImportTable.global->flaps_handle_pos * g_fullFlap * g_inverse16384;
        if (g_leftFlapTarget > g_leftFlap + 0.01)
            g_leftFlapTarget = min(g_leftFlapTarget, leftLimit * g_fullFlap);
    }
    if (rightLocked) {
        g_rightFlapTarget = g_rightFlap;
    } else {
        g_rightFlapTarget = ImportTable.global->flaps_handle_pos * g_fullFlap * g_inverse16384;
        if (g_rightFlapTarget > g_rightFlap + 0.01)
            g_rightFlapTarget = min(g_rightFlapTarget, rightLimit * g_fullFlap);
    }
    g_leftFlap = MoveActuator(g_leftFlap, g_leftFlapTarget, g_flapSeconds, factor, g_fullFlap);
    g_rightFlap = MoveActuator(g_rightFlap, g_rightFlapTarget, g_flapSeconds, factor, g_fullFlap);

    WarningNotifications* audio = (WarningNotifications*)ImportTable.remaining[7].linkage;
    if (factor == g_actuatorLimit ||
        (fabs(g_leftFlap - g_leftFlapTarget) < 0.0001 && fabs(g_rightFlap - g_rightFlapTarget) < 0.0001)) {
        if (g_flapMoving) {
            audio->set(21, 0);
            g_flapMoving = 0;
        }
    } else if (!g_flapMoving) {
        audio->set(21, 1);
        g_flapMoving = 1;
    }
    ImportTable.global->flaps_left_pos = (unsigned long)(g_leftFlap * g_scale16383 / g_fullFlap);
    ImportTable.global->flaps_right_pos = (unsigned long)(g_rightFlap * g_scale16383 / g_fullFlap);
}
