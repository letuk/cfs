#include <fs6/fs6api.h>
#include "module/linkage.h"
#include "dynamics/units.h"
#include "dynamics/motion.h"
#include "contact.h"

extern int g_engineCopyDisabled, g_stepTicks, g_gearInhibited[3];
extern unsigned g_overspeedExposure;
extern short g_cleanLoadLimit, g_negativeLoadLimit, g_flapLoadLimit, g_flapNegativeLoadLimit;

// GLOBAL: SIM1 0x22021be0
unsigned g_overloadExposure;
// GLOBAL: SIM1 0x2201d888
double g_percentScale = 0.01;

// GLOBAL: SIM1 0x22021a28
FlightSnapshot g_lastFlightState;

void CheckImpact(ContactPoint* point);
void SaveFlightState();

// Original: SIM1.sim 0x220143b0
// FUNCTION: SIM1 0x220143b0
void CheckFlightLimits()
{
    if (g_groundContacts && ImportTable.global->crash_cycl && !g_engineCopyDisabled) {
        CheckImpact(&g_centerWheel);
        CheckImpact(&g_contact2);
        CheckImpact(&g_rightWheel);
        CheckImpact(&g_leftWheel);
        CheckImpact(&g_contact6);
        CheckImpact(&g_contact7);
        CheckImpact(&g_contact10);
        CheckImpact(&g_propellerContact);
        CheckImpact(&g_contact8);
        CheckImpact(&g_contact9);
    }

    if (ImportTable.global->crash_flag || ImportTable.global->crash_seq)
        return;

    if (ImportTable.global->real_airframe == 1) {
        short load = ImportTable.global->g_force;
        if ((!ImportTable.global->flaps_left_pos && load > g_cleanLoadLimit) ||
            load < g_negativeLoadLimit)
            g_overloadExposure += g_stepTicks;
        else if ((ImportTable.global->flaps_left_pos && load > g_flapLoadLimit) ||
                 load < g_flapNegativeLoadLimit)
            g_overloadExposure += g_stepTicks;

        if (g_overspeedExposure > 0xbb7e890 ||
            g_overloadExposure > 0x9ffecU / (ImportTable.global->realism_sense / 5 + 1))
            ImportTable.global->crash_flag = 12;
    } else if (g_groundContacts) {
        if (g_surfaceType == 2)
            ImportTable.global->crash_flag = 8;
        if (!ImportTable.global->realism.bInvincible) {
            if (g_gearPosition[0] < 0.98)
                g_gearInhibited[0] = 1;
            if (g_gearPosition[1] < 0.98)
                g_gearInhibited[1] = 1;
            // The third check in retail also reads the center leg at 0x22021960.
            if (g_gearPosition[0] < 0.98)
                g_gearInhibited[2] = 1;
        } else {
            g_gearInhibited[0] = 0;
            g_gearInhibited[1] = 0;
            g_gearInhibited[2] = 0;
        }
    }

    if (!ImportTable.global->crash_flag)
        SaveFlightState();
}

// Original: SIM1.sim 0x220145d0
// FUNCTION: SIM1 0x220145d0
void CheckImpact(ContactPoint* point)
{
    if (point->enabled == 1 && !point->wasTouching && point->touching == 1) {
        double limit = (200 - ImportTable.global->realism_sense) * (double)point->impactLimit *
                       g_half * g_positionToFeet * g_percentScale * g_inverse65535;
        if (limit < point->sinkSpeed && !ImportTable.global->crash_flag)
            ImportTable.global->crash_flag = 4;
    }
}

// Original: SIM1.sim 0x22014660
// FUNCTION: SIM1 0x22014660
void SaveFlightState()
{
    ((FS6API*)ImportTable.api.linkage)->memory_copy(&g_lastFlightState.position,
        ImportTable.state->position, sizeof(LATLONALTPBH));
    g_lastFlightState.worldX = (short)(g_worldX * g_feetToMeters);
    g_lastFlightState.worldY = (short)(g_worldY * g_feetToMeters);
    g_lastFlightState.worldZ = (short)(g_worldZ * g_feetToMeters);
    g_lastFlightState.forward = (short)(g_bodyZ * g_feetToMeters);
}

// Original: SIM1.sim 0x2200f38e
// FUNCTION: SIM1 0x2200f38e
void GetLastFlightState(FlightSnapshot* destination)
{
    *destination = g_lastFlightState;
}

// Original: SIM1.sim 0x2200f3b6
// FUNCTION: SIM1 0x2200f3b6
void GetAlphaUnits(short* destination)
{
    extern short g_alphaUnits;
    *destination = g_alphaUnits;
}
