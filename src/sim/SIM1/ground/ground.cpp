#include <math.h>
#include "module/state.h"
#include "dynamics/payload.h"
#include "dynamics/motion.h"
#include "dynamics/airdata.h"
#include "contact.h"
#include "fuel/tanks.h"
#include "engine/runtime.h"
#include "module/services.h"

extern double g_forceY, g_gravityY, g_loadFactor;
extern unsigned g_weight;
extern double g_leftBrake, g_rightBrake;
extern double g_pitch, g_bank, g_positionToFeet, g_inverse65535, g_heightAboveGround;

// Module 14, slot +0x58 writes an elevation, a three-double normal
// and a surface code for the supplied position.
struct TerrainLinkage {
    FS6LINK header;
    void* other[16];
    // ABI view for the disabled simulation path. Only EAX is the G3D
    // status. The upper 32 bits of the VC5 EDX:EAX return capture residual
    // EDX from G3D.dll 0x2089602a, still live at SIM1.sim 0x2200f46b.
    unsigned __int64 (*query)(const PositionComponent*, double*, double*, int*, unsigned);
};
typedef char CheckTerrainSlot[offsetof(TerrainLinkage, query) == 0x58 ? 1 : -1];

// GLOBAL: SIM1 0x220237b0
short g_cleanLoadLimit;
// GLOBAL: SIM1 0x22024cfc
short g_negativeLoadLimit;
// GLOBAL: SIM1 0x22024c38
short g_flapLoadLimit;
// GLOBAL: SIM1 0x22024cb0
short g_flapNegativeLoadLimit;
// GLOBAL: SIM1 0x22021fb0
int g_surfaceType;
// GLOBAL: SIM1 0x22027950
double g_terrainFeet;
// GLOBAL: SIM1 0x22021430
double g_groundPitch;
// GLOBAL: SIM1 0x22021450
double g_groundBank;
// GLOBAL: SIM1 0x22022ae0
double g_cosGroundPitch;
// GLOBAL: SIM1 0x22023160
double g_sinGroundPitch;
// GLOBAL: SIM1 0x22023168
double g_cosGroundBank;
// GLOBAL: SIM1 0x220235e8
double g_sinGroundBank;

// Original: SIM1.sim 0x22007fd0
// FUNCTION: SIM1 0x22007fd0
void UpdateLoadFactor()
{
    g_loadFactor = (g_forceY - g_gravityY) / g_weight;
    ImportTable.global->g_force = (short)(g_loadFactor * 624.0);
    short load = (short)(ImportTable.global->g_force * 3 / 2);
    if ((!ImportTable.global->flaps_left_pos && load > g_cleanLoadLimit) ||
        load < g_negativeLoadLimit) {
        ((WarningNotifications*)ImportTable.remaining[7].linkage)->set(3, 0);
    } else if ((ImportTable.global->flaps_left_pos && load > g_flapLoadLimit) ||
               load < g_flapNegativeLoadLimit) {
        ((WarningNotifications*)ImportTable.remaining[7].linkage)->set(3, 0);
    }
}

// Original: SIM1.sim 0x22008860
// FUNCTION: SIM1 0x22008860
void ApplyWheelBrake(double* brake)
{
    ImportTable.global->parking_brk_pos = 0;
    *brake -= -0.15;
    *brake = min(*brake, 1.0);
}

// Original: SIM1.sim 0x220088a0
// FUNCTION: SIM1 0x220088a0
void ToggleParkingBrake()
{
    if (!ImportTable.global->parking_brk_pos) {
        g_leftBrake = 1.0;
        g_rightBrake = 1.0;
        ImportTable.global->parking_brk_pos = 32767;
    } else {
        g_leftBrake = 0.0;
        g_rightBrake = 0.0;
        ImportTable.global->parking_brk_pos = 0;
    }
}

// Original: SIM1.sim 0x22008910
// FUNCTION: SIM1 0x22008910
void UpdateWheelBrakes()
{
    if (!ImportTable.global->parking_brk_pos) {
        double decay = g_stepSeconds + g_stepSeconds;
        g_leftBrake += -g_leftBrake * decay;
        g_rightBrake += -g_rightBrake * decay;
    } else {
        g_leftBrake = 1.0;
        g_rightBrake = 1.0;
    }
    if (g_leftBrake <= 0.0)
        g_leftBrake = 0.0;
    if (g_rightBrake <= 0.0)
        g_rightBrake = 0.0;
    if (g_leftBrake <= 0.1 && g_rightBrake <= 0.1)
        ImportTable.global->brake_ind = 0;
    else
        ImportTable.global->brake_ind = 16383;
}

// Original: SIM1.sim 0x22008a20
// FUNCTION: SIM1 0x22008a20
unsigned UpdateGroundAttitude()
{
    double elevation, normal[3];
    TerrainLinkage* terrain = (TerrainLinkage*)ImportTable.remaining[4].linkage;
    unsigned __int64 result = terrain->query(ImportTable.state->position, &elevation,
                                            normal, &g_surfaceType, 15);
    if ((unsigned)result) {
        g_aircraft.terrainElevation = elevation;
        g_terrainFeet = elevation * g_positionToFeet;
    }

    const PositionComponent& altitude = ImportTable.state->position[2];
    g_heightAboveGround = ((long)altitude.whole + altitude.fraction * g_inverse65535) *
                          g_positionToFeet - g_terrainFeet;
    double forward, lateral;
    if (normal[1] > 1.0e-7) {
        forward = atan(normal[2] / normal[1]);
        lateral = atan(normal[0] / normal[1]);
    } else {
        forward = g_half * (normal[2] >= 0.0 ? 3.14159265359 : -3.14159265359);
        lateral = g_half * (normal[0] < 0.0 ? 3.14159265359 : -3.14159265359);
    }
    g_groundPitch = forward * g_cosHeading + lateral * g_sinHeading;
    g_groundBank = forward * g_sinHeading - lateral * g_cosHeading;
    g_cosGroundPitch = cos(g_pitch - g_groundPitch);
    g_sinGroundPitch = sin(g_pitch - g_groundPitch);
    g_cosGroundBank = cos(g_bank - g_groundBank);
    g_sinGroundBank = sin(g_bank - g_groundBank);
    return (unsigned)(result >> 32);
}

extern double g_speedToFeet;
extern int g_systemFlag, g_useLocalEngines, g_touchdownOffset;

// GLOBAL: SIM1 0x22021420
unsigned char g_previousSurface;
// GLOBAL: SIM1 0x22021448
double g_centerBumpRate;
// GLOBAL: SIM1 0x22021438
double g_leftBumpRate;
// GLOBAL: SIM1 0x22021428
double g_rightBumpRate;
// GLOBAL: SIM1 0x22021440
double g_bumpLimit;
// GLOBAL: SIM1 0x22023600
ContactPoint g_contact2;
// GLOBAL: SIM1 0x22022a20
ContactPoint g_propellerContact;
// GLOBAL: SIM1 0x22022bc0
ContactPoint g_contact6;
// GLOBAL: SIM1 0x22023240
ContactPoint g_contact7;
// GLOBAL: SIM1 0x220220a0
ContactPoint g_contact8;
// GLOBAL: SIM1 0x22023180
ContactPoint g_contact9;
// GLOBAL: SIM1 0x22022820
ContactPoint g_contact10;

// Module callback invoked before restoring the shared oil and fuel levels.
struct RepairLinkage {
    FS6LINK header;
    void (*repair)();
};
typedef char CheckRepairSlot[offsetof(RepairLinkage, repair) == 0x18 ? 1 : -1];

// Original: SIM1.sim 0x220086d0
// FUNCTION: SIM1 0x220086d0
void UpdateGroundContacts()
{
    ImportTable.global->sim_on_ground = 0;
    g_groundContacts = 0;
    g_wheelContacts = 0;
    g_contactState = 0;
    g_loadedContacts = 0;
    g_contactIndex = 0;
    if (!ImportTable.global->aircraft_toe_brakes_available) {
        g_leftBrake = 0.0;
        g_rightBrake = 0.0;
        ImportTable.global->parking_brk_pos = 0;
    }
    UpdateGroundAttitude();
    UpdateSurfaceOffsets();
    BuildGroundMatrix();
    ComputeGroundSpeed();
    ClearContactForces();
    UpdateWheelBrakes();

    UpdateContact(&g_centerWheel);
    UpdateContact(&g_contact2);
    UpdateContact(&g_leftWheel);
    UpdateContact(&g_rightWheel);
    UpdateContact(&g_propellerContact);
    UpdateContact(&g_contact6);
    UpdateContact(&g_contact7);
    UpdateContact(&g_contact8);
    UpdateContact(&g_contact9);
    if (g_centerWheel.z >= 0.0 || g_gearPosition[0] < 1.0)
        UpdateContact(&g_contact10);

    if (ImportTable.global->gear_smoke)
        ((WarningNotifications*)ImportTable.remaining[7].linkage)->set(18, g_touchdownOffset);
    ImportTable.global->sim_no_touchdown_detect >>= 1;
    if (g_propellerContact.touching && !ImportTable.global->engine_type &&
        g_engine1.rpm > 0.0 && !ImportTable.global->realism.bInvincible && g_useLocalEngines) {
        g_systemFlag = 1;
        ((EngineMessages*)ImportTable.remaining[1].linkage)->notify(20, 0x92, 0);
    }
    CheckRepairRefuel();
}

// Original: SIM1.sim 0x2200a7c0
// FUNCTION: SIM1 0x2200a7c0
void UpdateSurfaceOffsets()
{
    if (g_surfaceType == 0 || g_surfaceType == 4 || g_surfaceType == 2) {
        g_centerWheel.heightOffset = g_leftWheel.heightOffset = g_rightWheel.heightOffset = 0.0;
    } else {
        if (g_surfaceType != g_previousSurface) {
            switch (g_surfaceType) {
            case 7:
                g_centerBumpRate = g_rightBumpRate = g_leftBumpRate = 0.02;
                g_bumpLimit = 0.05;
                break;
            case 5:
                g_centerBumpRate = g_rightBumpRate = g_leftBumpRate = 0.04;
                g_bumpLimit = 0.07;
                break;
            case 1:
                g_centerBumpRate = g_rightBumpRate = g_leftBumpRate = 0.06;
                g_bumpLimit = 0.10;
                break;
            case 6:
                g_centerBumpRate = g_rightBumpRate = g_leftBumpRate = 0.08;
                g_bumpLimit = 0.12;
                break;
            case 3:
                g_centerBumpRate = g_rightBumpRate = g_leftBumpRate = 0.10;
                g_bumpLimit = 0.15;
                break;
            default:
                g_centerBumpRate = g_rightBumpRate = g_leftBumpRate = 0.00;
                g_bumpLimit = 0.00;
                break;
            }
        }

        g_centerWheel.heightOffset += ((SampleLinkage*)ImportTable.remaining[8].linkage)->sample() *
            (ImportTable.global->ground_velocity * g_speedToFeet * g_inverse65535) *
            g_centerBumpRate * g_stepSeconds;
        g_leftWheel.heightOffset += ((SampleLinkage*)ImportTable.remaining[8].linkage)->sample() *
            (ImportTable.global->ground_velocity * g_speedToFeet * g_inverse65535) *
            g_leftBumpRate * g_stepSeconds;
        g_rightWheel.heightOffset += ((SampleLinkage*)ImportTable.remaining[8].linkage)->sample() *
            (ImportTable.global->ground_velocity * g_speedToFeet * g_inverse65535) *
            g_rightBumpRate * g_stepSeconds;

        if (g_rightWheel.heightOffset > g_bumpLimit) {
            g_rightBumpRate = -g_rightBumpRate;
            g_rightWheel.heightOffset = g_bumpLimit;
        }
        if (g_rightWheel.heightOffset < 0.0) {
            g_rightBumpRate = -g_rightBumpRate;
            g_rightWheel.heightOffset = 0.0;
        }
        if (g_leftWheel.heightOffset > g_bumpLimit) {
            g_leftBumpRate = -g_leftBumpRate;
            g_leftWheel.heightOffset = g_bumpLimit;
        }
        if (g_leftWheel.heightOffset < 0.0) {
            g_leftBumpRate = -g_leftBumpRate;
            g_leftWheel.heightOffset = 0.0;
        }
        if (g_centerWheel.heightOffset > g_bumpLimit) {
            g_centerBumpRate = -g_centerBumpRate;
            g_centerWheel.heightOffset = g_bumpLimit;
        }
        if (g_centerWheel.heightOffset < 0.0) {
            g_centerBumpRate = -g_centerBumpRate;
            g_centerWheel.heightOffset = 0.0;
        }
    }
    g_previousSurface = (unsigned char)g_surfaceType;
}

// Original: SIM1.sim 0x2200acb0
// FUNCTION: SIM1 0x2200acb0
void CheckRepairRefuel()
{
    if (ImportTable.global->repair_refuel_counter >= 5) {
        ImportTable.global->repair_refuel = 0;
        ImportTable.global->repair_refuel_counter = 0;
        if (g_bodyZ <= 0.01) {
            ((RepairLinkage*)ImportTable.remaining[6].linkage)->repair();
            RefillTanks();
        }
    }
}

