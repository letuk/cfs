#include <fs6/fs6api.h>
#include "module/state.h"
#include "dynamics/motion.h"

extern double g_pitch, g_bank, g_heading, g_radiansPerAngleUnit, g_dynamicPressure;
extern double g_leftFlap, g_rightFlap, g_leftFlapTarget, g_rightFlapTarget;
extern int g_initialPitchUnits;

// Original: SIM1.sim 0x22013210
// FUNCTION: SIM1 0x22013210
void ResetGroundPosition()
{
    g_pitch = g_bank = g_heading = 0.0;
    g_bodyX = g_bodyY = g_bodyZ = 0.0;
    g_worldX = g_worldY = g_worldZ = 0.0;
    g_previousWorldX = g_previousWorldY = g_previousWorldZ = 0.0;
    g_bodyPitchRate = g_bodyBankRate = g_bodyHeadingRate = 0.0;
    g_leftFlap = g_rightFlap = g_leftFlapTarget = g_rightFlapTarget = 0.0;
    g_accelX = g_accelY = g_accelZ = 0.0;
    g_pitchAccel = g_bankAccel = g_headingAccel = 0.0;
    g_dynamicPressure = 0.0;

    GLOBAL* state = ImportTable.global;
    state->eng1.n1_rpm = state->eng2.n1_rpm = state->eng3.n1_rpm = state->eng4.n1_rpm = 0;
    state->eng1.n2_rpm = state->eng2.n2_rpm = state->eng3.n2_rpm = state->eng4.n2_rpm = 0;
    state->fs_clamp = 7;
    state->crash_protector = 6;
    state->sim_no_touchdown_detect = 0xfff;

    SIF48& altitude = state->plane0time.alt;
    unsigned offset = state->static_cg_to_ground;
    unsigned fraction = altitude.f + (unsigned short)offset;
    altitude.f = (unsigned short)fraction;
    altitude.i += (offset >> 16) + (fraction >> 16);
    state->desired_altitude.f = altitude.f;
    state->desired_altitude.i = altitude.i;
    state->desired_altitude_set = 1;

    // At 0x22013348 EAX still contains the original high word of the
    // ground offset and the updated low word from the fractional addition.
    state->plane0time.pitch = (offset & 0xffff0000) | altitude.f;
    g_pitch = g_initialPitchUnits * g_radiansPerAngleUnit;
    state->plane0time.bank = 0;
    g_bank = 0.0;
    state->desired_heading = state->plane0time.heading;
    state->desired_heading_set = 2;

    ((FS6API*)ImportTable.api.linkage)->application_event_immediate(0x10044, 0);
    ((FS6API*)ImportTable.api.linkage)->application_event_immediate(0x1003b, 0);
    if (state->gear_handle_pos != 16383)
        ((FS6API*)ImportTable.api.linkage)->application_event_immediate(0x100a4, 1);
    ((FS6API*)ImportTable.api.linkage)->application_event_immediate(0x100fa, 0);
}
