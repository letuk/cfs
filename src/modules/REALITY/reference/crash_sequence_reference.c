// Readable C version of crash/crash_sequence.asm. The register arguments of the assembler are
// explicit parameters. The retail defects are kept.
#include "module/linkage.h"
#include "dialogs/crash_dialog.h"
#include <fs6/view_block.h>

// Chains of CHAIN.DLL
enum {
    CHAIN_FRAME = 1,
    CHAIN_1_HZ = 3,
    CHAIN_NOTIFICATION = 20
};

enum {
    NOTIFY_CRASH = 0x82,
    EVENT_SLEW_OFF = 0x100c2,
    EVENT_SLEW_ON = 0x100c3
};

// Failures
enum {
    LAMP_FAILURES = 8, // GLOBAL::realism_systems
    LAMP_THRESHOLD = 0xd1b71, // 0.0002 of 2^32
    FAILURE_INTERVAL = 120, // Seconds
    RELIABILITY_MAX = 100,
    FAILED = 1,
    MAX_REPAIR_SPEED = 0x7fff
};

// Messages of WINMSG.DLL
enum {
    TEXT_CRASH = 600,
    TEXT_SYSTEM_FAILURE = 630,
    MESSAGE_CLASS = 5,
    FAILURE_TICKS = 108,
    CRASH_TICKS = 60,
    MESSAGE_SIZE = 64
};

// GLOBAL::crash_flag and GLOBAL::crash_type. The names follow the texts 602 to 620.
enum {
    CRASH_GENERIC = 4,
    CRASH_BUILDING = 6,
    CRASH_WATER = 8,
    CRASH_BUILDING_ALTERNATIVE = 14,
    CRASH_AIRCRAFT = 16,
    CRASH_FUEL_TRUCK = 18,
    CRASH_OBJECT = 20
};

// GLOBAL::crash_seq counts down to zero, one stage per second.
enum {
    STAGE_FINISH = 1,
    STAGE_WAIT_SOUND = 3,
    STAGE_RELEASE_CONTROL = 4,
    STAGE_START = 5,
    STAGE_WAIT_MODEL = 6,
    STAGE_START_OUTSIDE = 7
};

enum {
    DEMO_MODE = 5, // GLOBAL::sysmode
    CRASH_CONTROL = 8,
    CRASH_SOUND = 13,
    VIEW_WINDOW = 3 // AWIND::window_type
};

// The limit is 32767 feet per minute in units of 1/256 m/s.
#define SPEED_LIMIT 0xa674

// The snapshot of GLOBAL::crash_cycl at 0x20a64024 has no effect in retail and is left out.
static unsigned short g_savedDamage;
static int g_failureTimer = FAILURE_INTERVAL;
static int g_waitingForSound;

static void ShowText(int id, unsigned ticks)
{
    char text[MESSAGE_SIZE];

    ImportTable.api.link->resource_string_get(id, text, sizeof(text));
    ImportTable.messages.link->show(text, MESSAGE_CLASS, ticks, 0);
}

// Original: REALITY.DLL 0x20a612bd
static void MarkFailed(unsigned char* instrument)
{
    if (*instrument == 0)
        *instrument = FAILED;
}

// Shows the message and breaks one of eight systems, selected by the clock.
// Original: REALITY.DLL 0x20a611f1. The cases are the handlers 0x20a61265, 0x20a61271, 0x20a61279,
// 0x20a61285, 0x20a61291, 0x20a61299, 0x20a612a5 and 0x20a612b1.
static void ReportFailure(GLOBAL* state)
{
    ShowText(TEXT_SYSTEM_FAILURE, FAILURE_TICKS);
    switch (state->elapsed_1hz_sync >> 1 & 7) {
    case 0:
        MarkFailed(&state->pp_air);
        break;
    case 1:
        state->emergency |= 0x03;
        break;
    case 2:
        MarkFailed(&state->pp_heading);
        break;
    case 3:
        MarkFailed(&state->pp_altim);
        break;
    case 4:
        state->emergency |= 0x0c;
        break;
    case 5:
        MarkFailed(&state->pp_nav);
        break;
    case 6:
        MarkFailed(&state->pp_pitot);
        break;
    case 7:
        MarkFailed(&state->pp_vacuum);
        break;
    }
}

// Every 121 seconds a random byte below 100 decides against the reliability.
// Original: REALITY.DLL 0x20a611a8
static void CheckInstruments(GLOBAL* state)
{
    unsigned char chance;

    if (--g_failureTimer >= 0)
        return;
    g_failureTimer = FAILURE_INTERVAL;
    chance = (unsigned char)ImportTable.utility.link->random();
    if (chance < RELIABILITY_MAX && chance >= state->reliability_sense)
        ReportFailure(state);
}

// Original: REALITY.DLL 0x20a61144
static void CheckFailures(GLOBAL* state)
{
    if (state->slew_active)
        return;
    CheckInstruments(state);
    if ((state->realism_systems & LAMP_FAILURES) && state->panel_lights &&
        (unsigned)ImportTable.utility.link->random32() <= LAMP_THRESHOLD)
        state->panel_light_burnout = FAILED;
}

// Keeps the last speeds before a crash for the dialog.
static void SampleSpeed(GLOBAL* state)
{
    long speed = state->vertical_speed;

    if (state->crash_seq)
        return;
    // Retail replaces only the lower word of a speed above the limit.
    if (speed > SPEED_LIMIT)
        speed = (speed & 0xffff0000) | SPEED_LIMIT;
    if (speed < -SPEED_LIMIT)
        speed = -SPEED_LIMIT;
    // The factor for feet per minute is 0.769, but the multiplication takes it as 0.769 - 1.
    state->crash_vertical_speed = (short)((__int64)speed * (long)0xc4d9b366 >> 32);
    state->crash_airspeed_true = (short)(state->airspeed_true >> 7);
}

// Original: REALITY.DLL 0x20a612f7
static void CheckCrash(void)
{
    GLOBAL* state = ImportTable.global.state;

    if ((unsigned char)state->crash_flag == 0) {
        SampleSpeed(state);
        return;
    }
    if ((!state->demo_rec_run && state->sysmode == DEMO_MODE) || state->fs_clamp || state->sim_disabled ||
        state->crash_seq) {
        state->crash_flag = 0;
        return;
    }
    if (state->crash_protector)
        SampleSpeed(state);
    else
        ImportTable.aiPlayer.link->handleCrash();
}

// Original: REALITY.DLL 0x20a612c6
static void SoundFinished(void)
{
    g_waitingForSound = 0;
    ImportTable.controls.link->setControl(CRASH_CONTROL, 0);
}

// Handles a crash without AI_PLAYR. Retail contains this code in CheckCrash behind the call of
// AI_PLAYR, but jumps over it.
// Original: REALITY.DLL 0x20a61383
void StartCrash(GLOBAL* state)
{
    CrashSound sound;
    unsigned char type = (unsigned char)state->crash_flag;
    int collision;

    state->crash_flag = 0;
    if (!state->crash_cycl)
        return;

    if (type == CRASH_BUILDING_ALTERNATIVE)
        type = CRASH_BUILDING;
    collision = type == CRASH_AIRCRAFT || type == CRASH_FUEL_TRUCK || type == CRASH_OBJECT;
    if (collision && !state->crash_with_other)
        return;
    if ((type & 1) || type > CRASH_OBJECT)
        type = CRASH_GENERIC;

    state->crash_type = type;
    ShowText(TEXT_CRASH + type, CRASH_TICKS);
    ImportTable.controls.link->setControl(CRASH_CONTROL, 1);

    sound.type = type;
    sound.finished = 0;
    if (state->sound_master) {
        g_waitingForSound = 1;
        sound.finished = SoundFinished;
    }
    if (ImportTable.sound.link->control(CRASH_SOUND, &sound))
        g_waitingForSound = 0;

    state->crash_seq = STAGE_START;
    state->crash_cracks = 1;
    if (state->crash_aircraft_damage && state->crash_model_available && state->pcurrent_awind &&
        state->pcurrent_awind->window_type == VIEW_WINDOW && state->pcurrent_viewblock->view_type == VIEW_TYPE_NORMAL) {
        ImportTable.windows.link->setViewMode(state->pcurrent_awind, VIEW_MODE_SPOT);
        state->crash_seq = STAGE_START_OUTSIDE;
    }
    ImportTable.main.link->disableMenus();
}

// Ignores crashes for some seconds. A crash into water in the last second turns the detection off.
// Original: REALITY.DLL 0x20a61595
static void CountProtection(GLOBAL* state)
{
    if (state->crash_protector <= 0)
        return;
    if (--state->crash_protector != 0)
        state->crash_flag = 0;
    else if (state->crash_flag == CRASH_WATER)
        state->crash_cycl = 0;
}

// Original: REALITY.DLL 0x20a615c5
static void AdvanceCrash(GLOBAL* state)
{
    unsigned char stage = state->crash_seq;

    // Retail tests the sign of stage - 1 and stops at values above 128 as well.
    if (stage == 0 || stage > 128)
        return;
    if (stage == STAGE_WAIT_MODEL && state->crash_aircraft_damage)
        return;
    if (stage == STAGE_WAIT_SOUND && g_waitingForSound)
        return;

    state->crash_seq = (unsigned char)(stage - 1);
    switch (stage) {
    case STAGE_RELEASE_CONTROL:
        ImportTable.controls.link->setControl(CRASH_CONTROL, 0);
        break;
    case STAGE_WAIT_SOUND:
        state->crash_cracks = 0;
        g_savedDamage = state->crash_aircraft_damage;
        break;
    case STAGE_FINISH:
        state->crash_flag = 0;
        state->crash_aircraft_damage = g_savedDamage;
        ImportTable.main.link->enableMenus();
        ImportTable.api.link->application_event(state->slew_active ? EVENT_SLEW_ON : EVENT_SLEW_OFF, 0);
        ImportTable.events.link->post(CHAIN_NOTIFICATION, NOTIFY_CRASH, 0);
        break;
    }
}

// Original: REALITY.DLL 0x20a610d2
static void OnFrame(unsigned value, unsigned data)
{
    CheckCrash();
}

// Original: REALITY.DLL 0x20a610ea
static void OnSecond(unsigned value, unsigned data)
{
    GLOBAL* state = ImportTable.global.state;

    CountProtection(state);
    AdvanceCrash(state);
    CheckFailures(state);
    // Seconds that the aircraft has been slow enough for repair and refueling
    if (state->repair_refuel && state->ground_velocity <= MAX_REPAIR_SPEED && !state->slew_active)
        ++state->repair_refuel_counter;
    else
        state->repair_refuel_counter = 0;
}

// Original: REALITY.DLL 0x20a61020
void ModuleInit(void)
{
    ImportTable.events.link->add(CHAIN_FRAME, OnFrame);
    ImportTable.events.link->add(CHAIN_1_HZ, OnSecond);
}

// Original: REALITY.DLL 0x20a61079
void ModuleDeinit(void)
{
    ImportTable.events.link->remove(CHAIN_FRAME, OnFrame);
    ImportTable.events.link->remove(CHAIN_1_HZ, OnSecond);
}

// Nothing calls this function in retail.
// Original: REALITY.DLL 0x20a61745
int OpenCrashDialog(void)
{
    return ShowCrashDialog();
}

// Repairs random failures. Other values of the instruments stay.
// Original: REALITY.DLL 0x20a61752
void ResetFailures(void)
{
    GLOBAL* state = ImportTable.global.state;
    unsigned char* instruments[16];
    int i;

    instruments[0] = &state->pp_adf;
    instruments[1] = &state->pp_air;
    instruments[2] = &state->pp_altim;
    instruments[3] = &state->pp_attitude;
    instruments[4] = &state->pp_com;
    instruments[5] = &state->pp_compass;
    instruments[6] = &state->pp_elect;
    instruments[7] = &state->pp_engine;
    instruments[8] = &state->pp_fuel_ind;
    instruments[9] = &state->pp_heading;
    instruments[10] = &state->pp_nav;
    instruments[11] = &state->pp_pitot;
    instruments[12] = &state->pp_turn_coord;
    instruments[13] = &state->pp_vacuum;
    instruments[14] = &state->pp_vert_vel;
    instruments[15] = &state->pp_xpndr;

    state->panel_light_burnout = 0;
    state->emergency = 0;
    for (i = 0; i < 16; ++i) {
        if (*instruments[i] == FAILED)
            *instruments[i] = 0;
    }
}
