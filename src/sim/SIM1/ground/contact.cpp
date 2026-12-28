#include <math.h>
#include "module/state.h"
#include "dynamics/motion.h"
#include "contact.h"

extern double g_angleUnitsPerRadian, g_radiansPerAngleUnit, g_inverse16384;
extern double g_scale32767, g_scale65535, g_feetToMeters, g_feetToPosition;
extern double g_contactX, g_contactY, g_contactZ, g_contactPitch, g_contactBank, g_contactHeading;

// GLOBAL: SIM1 0x22022ce0
ContactPoint g_centerWheel;
// GLOBAL: SIM1 0x220226e0
ContactPoint g_leftWheel;
// GLOBAL: SIM1 0x22022b00
ContactPoint g_rightWheel;
// GLOBAL: SIM1 0x220218e0
unsigned g_wheelContacts;
// GLOBAL: SIM1 0x22021730
double g_forwardGroundSpeed;
// GLOBAL: SIM1 0x220237b8
double g_maxSteering;
// GLOBAL: SIM1 0x22022cd0
int g_steeringEnabled;
// GLOBAL: SIM1 0x22027868
unsigned g_contactIndex;
// GLOBAL: SIM1 0x22027878
int g_touchdownOffset;
// GLOBAL: SIM1 0x22027890
double g_brakeFriction;
// GLOBAL: SIM1 0x220278a0
double g_pitchCorrection;
// GLOBAL: SIM1 0x22021458
double g_groundMatrix[3][3];

// GLOBAL: SIM1 0x2202786c
short g_steeringSin;
// GLOBAL: SIM1 0x22027888
short g_steeringCos;

// Original: SIM1.sim 0x22008c40
// FUNCTION: SIM1 0x22008c40
void CheckContact(ContactPoint* point)
{
    if (point->enabled) {
        double extension;
        if (point == &g_centerWheel)
            extension = g_gearPosition[0];
        else if (point == &g_leftWheel)
            extension = g_gearPosition[1];
        else if (point == &g_rightWheel)
            extension = g_gearPosition[2];
        else
            extension = 1.0;
        point->clearance = extension * point->y * g_cosGroundBank * g_cosGroundPitch +
                           point->x * g_sinGroundBank * g_cosGroundPitch -
                           point->z * g_sinGroundPitch + point->heightOffset + g_heightAboveGround;
    } else {
        point->clearance = 4.0;
    }

    point->wasTouching = point->touching;
    if (point->clearance <= 0.0) {
        point->touching = 1;
        ++g_groundContacts;
        ImportTable.global->sim_on_ground = 1;
        if (point->type == 0) {
            ++g_wheelContacts;
            if (point->x != 0.0)
                ++g_contactState;
        } else if (point->type == 1) {
            ++g_loadedContacts;
        }
    } else {
        point->touching = 0;
    }
}

// Original: SIM1.sim 0x22008d50
// FUNCTION: SIM1 0x22008d50
void ComputeGroundSpeed()
{
    g_forwardGroundSpeed = g_cosPitch * g_bodyZ + g_sinPitch * g_bodyY;
}

// Original: SIM1.sim 0x22008d80
// FUNCTION: SIM1 0x22008d80
void ComputeContactVelocity(ContactPoint* point)
{
    point->forwardSpeed = g_cosGroundPitch * g_bodyZ + g_sinGroundPitch * g_bodyY -
                          g_bodyHeadingRate * point->x;
    point->lateralSpeed = g_bodyHeadingRate * point->z +
                          (g_cosGroundBank * g_bodyX - g_sinGroundBank * g_bodyY);
    double sink = g_sinGroundPitch * g_bodyZ -
                  (g_cosGroundBank * g_cosGroundPitch * g_bodyY + g_sinGroundBank * g_bodyX);
    point->sinkSpeed = g_bodyPitchRate * point->z + sink - g_bodyBankRate * point->x;
}

// Original: SIM1.sim 0x22008e50
// FUNCTION: SIM1 0x22008e50
void UpdateSteering(ContactPoint* point, unsigned index, short* sine, short* cosine)
{
    // The retail branch reads the global index even though the caller
    // passes the same index as its second argument.
    if (g_contactIndex || g_steeringEnabled != 1) {
        point->steering = 0;
        *sine = 0;
        *cosine = 32767;
        return;
    }

    double speed = point->forwardSpeed;
    double angle = 0.0;
    if ((speed >= 1.0 || speed <= -1.0) && g_gearPosition[0] == 1.0) {
        double yoke = ImportTable.global->yoke_pos_x * g_inverse16384;
        double input = ImportTable.global->rudped_pos * g_inverse16384;
        if (ImportTable.global->auto_coord == 1) {
            double combined = sqrt((input * input + yoke * yoke) * g_half);
            input = yoke + input < 0.0 ? -combined : combined;
        }
        if (g_feetToMeters * g_scale65535 * fabs(speed) < 15.0)
            angle = input * g_maxSteering * g_feetToMeters * g_scale65535 * fabs(speed) * (1.0 / 15.0);
        else
            angle = input * g_maxSteering;
    }
    if (point->z < 0.0)
        angle = -angle;
    point->steering = (short)(angle * g_angleUnitsPerRadian);
    *sine = (short)(sin(angle) * g_scale32767);
    *cosine = (short)(cos(angle) * g_scale32767);
}

// Original: SIM1.sim 0x22009000
// FUNCTION: SIM1 0x22009000
void ComputeSlipAngle(ContactPoint* point)
{
    double direction;
    if (point->forwardSpeed > 1.0e-7)
        direction = atan2(point->lateralSpeed, point->forwardSpeed);
    else
        direction = g_half * (point->lateralSpeed < 0.0 ? -3.14159265359 : 3.14159265359);
    point->slipAngle = (short)((point->steering * g_radiansPerAngleUnit - direction) * g_angleUnitsPerRadian);
}

// Original: SIM1.sim 0x22009080
// FUNCTION: SIM1 0x22009080
void ComputeSuspensionForce(ContactPoint* point)
{
    double spring = -(point->stiffness * g_feetToPosition * point->clearance);
    point->suspensionForce = point->damping * g_feetToMeters * point->sinkSpeed + spring;
    point->suspensionForce = max(point->suspensionForce, 0.0);
    point->normalForce = point->suspensionForce;
}

// Original: SIM1.sim 0x220090e0
// FUNCTION: SIM1 0x220090e0
void ResolveNormalForce(ContactPoint* point)
{
    point->groundY = point->normalForce;
    point->groundY -= point->groundZ * g_cosGroundBank * g_sinGroundPitch;
    point->groundY += point->groundX * g_sinGroundBank;
    point->groundY /= g_cosGroundBank * g_cosGroundPitch;
}

// Original: SIM1.sim 0x22009160
// FUNCTION: SIM1 0x22009160
void RotateWheelForces(ContactPoint* point)
{
    double angle = point->steering * g_radiansPerAngleUnit;
    double s = sin(angle), c = cos(angle);
    point->groundZ = c * point->rollingForce - s * point->sideForce;
    point->groundX = s * point->rollingForce + c * point->sideForce;
}

// Original: SIM1.sim 0x2200a6c0
// FUNCTION: SIM1 0x2200a6c0
void BuildGroundMatrix()
{
    g_groundMatrix[0][0] = g_cosGroundPitch;
    g_groundMatrix[0][1] = 0.0;
    g_groundMatrix[0][2] = -g_sinGroundPitch;
    g_groundMatrix[1][0] = g_sinGroundBank * g_sinGroundPitch;
    g_groundMatrix[1][1] = g_cosGroundBank;
    g_groundMatrix[1][2] = g_sinGroundBank * g_cosGroundPitch;
    g_groundMatrix[2][0] = g_cosGroundBank * g_sinGroundPitch;
    g_groundMatrix[2][1] = -g_sinGroundBank;
    g_groundMatrix[2][2] = g_cosGroundBank * g_cosGroundPitch;
}

// Original: SIM1.sim 0x2200a490
// FUNCTION: SIM1 0x2200a490
void TransformContactForce(ContactPoint* point)
{
    point->bodyZ = g_groundMatrix[0][0] * point->groundZ + g_groundMatrix[0][1] * point->groundX +
                   g_groundMatrix[0][2] * point->groundY;
    point->bodyX = g_groundMatrix[1][2] * point->groundY + g_groundMatrix[1][1] * point->groundX +
                   g_groundMatrix[1][0] * point->groundZ;
    point->bodyY = g_groundMatrix[2][2] * point->groundY + g_groundMatrix[2][0] * point->groundZ +
                   g_groundMatrix[2][1] * point->groundX;
}

// Original: SIM1.sim 0x2200a530
// FUNCTION: SIM1 0x2200a530
void ClearContactForces()
{
    g_contactX = 0.0;
    g_contactY = 0.0;
    g_contactZ = 0.0;
    g_contactPitch = 0.0;
    g_contactBank = 0.0;
    g_contactHeading = 0.0;
}

// Original: SIM1.sim 0x2200a5b0
// FUNCTION: SIM1 0x2200a5b0
void AddContactForce(ContactPoint* point)
{
    g_contactX += point->bodyX;
    g_contactY += point->bodyY;
    g_contactZ += point->bodyZ;
    g_contactPitch += point->y * point->bodyZ - point->z * point->bodyY;
    g_contactBank += point->x * point->bodyY - point->y * point->bodyX;
    g_contactHeading += point->z * point->bodyX - point->x * point->bodyZ;
    if (g_centerWheel.z < 0.0 && g_bodyZ > 1.0) {
        g_pitchCorrection = -(point->groundY * g_brakeFriction * g_cosPitch);
        g_contactPitch -= (1.0 - ImportTable.global->realism_sense * 0.01) * g_pitchCorrection * point->y;
    }
}

// Original: SIM1.sim 0x2200a770
// FUNCTION: SIM1 0x2200a770
void RecordTouchdown(ContactPoint* point)
{
    if (!ImportTable.global->sim_no_touchdown_detect && point->touching == 1 && !point->wasTouching) {
        ImportTable.global->gear_smoke = 1;
        ImportTable.global->gear_smoke <<= g_contactIndex;
        g_touchdownOffset = (int)point->x;
    }
}

// Original: SIM1.sim 0x22008bb0
// FUNCTION: SIM1 0x22008bb0
void UpdateContact(ContactPoint* point)
{
    if (point->enabled) {
        CheckContact(point);
        if (point->touching) {
            ComputeContactVelocity(point);
            ComputeSuspensionForce(point);
            UpdateSteering(point, g_contactIndex, &g_steeringSin, &g_steeringCos);
            ComputeSlipAngle(point);
            SelectSurfaceFriction(point);
            ResolveNormalForce(point);
            ComputeRollingFriction(point);
            ComputeSideFriction(point);
            RotateWheelForces(point);
            TransformContactForce(point);
            AddContactForce(point);
            if (point->type == 0)
                RecordTouchdown(point);
        }
    }
    ++g_contactIndex;
}
