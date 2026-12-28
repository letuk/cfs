#ifndef SIM1_CONTACT_H
#define SIM1_CONTACT_H

#include <stddef.h>

// Private record shared by wheel and non-wheel contact routines.
#pragma pack(push, 4)
struct ContactOffset {
    int x, y, z;
};

struct ContactPoint {
    int type, enabled, touching, wasTouching;
    double clearance;
    short steering, slipAngle;
    int stiffness, damping;
    unsigned impactLimit;
    ContactOffset inches;
    double x, y, z;
    double lateralSpeed, sinkSpeed, forwardSpeed;
    double bodyX, bodyY, bodyZ;
    double sideForce, normalForce, rollingForce, suspensionForce;
    double groundZ, groundX, groundY;
    double heightOffset;
};
#pragma pack(pop)

typedef char CheckContactLayout[offsetof(ContactPoint, x) == 0x34 &&
    offsetof(ContactPoint, bodyX) == 0x64 && offsetof(ContactPoint, heightOffset) == 0xb4 ? 1 : -1];

extern ContactPoint g_centerWheel, g_leftWheel, g_rightWheel;
extern ContactPoint g_contact2, g_propellerContact, g_contact6, g_contact7, g_contact8, g_contact9, g_contact10;
extern double g_cosGroundPitch, g_sinGroundPitch, g_cosGroundBank, g_sinGroundBank;
extern double g_heightAboveGround, g_gearPosition[3];
extern unsigned g_groundContacts, g_loadedContacts, g_wheelContacts;
extern int g_contactState, g_surfaceType;
extern unsigned g_contactIndex;

void CheckFlightLimits();
void UpdateGroundContacts();
void UpdateSurfaceOffsets();
void CheckRepairRefuel();
unsigned UpdateGroundAttitude();
void UpdateWheelBrakes();
extern double g_brakeFriction;

void UpdateContact(ContactPoint* point);
void SelectSurfaceFriction(ContactPoint* point);
void ComputeSideFriction(ContactPoint* point);
void ComputeRollingFriction(ContactPoint* point);
void CheckContact(ContactPoint* point);
void ComputeGroundSpeed();
void ComputeContactVelocity(ContactPoint* point);
void ComputeSuspensionForce(ContactPoint* point);
void UpdateSteering(ContactPoint* point, unsigned index, short* sine, short* cosine);
void ComputeSlipAngle(ContactPoint* point);
void ResolveNormalForce(ContactPoint* point);
void RotateWheelForces(ContactPoint* point);
void BuildGroundMatrix();
void TransformContactForce(ContactPoint* point);
void ClearContactForces();
void AddContactForce(ContactPoint* point);
void RecordTouchdown(ContactPoint* point);

#endif
