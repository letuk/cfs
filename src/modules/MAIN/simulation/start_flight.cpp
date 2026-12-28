#include "module/events.h"
#include "module/functions.h"

// ACONTAIN allocates the header. Only the collision radius is used here.
struct AIRCRAFT_VISUAL_MODEL_HDR {
    int unknown00[3];
    int radius; // +0x0c
};

// 2^32 / 500 ms. The blink timers wrap around once per period.
const unsigned long halfSecondStep = 0x83126e;

// Largest latitude of the user's aircraft, close to a pole.
const long maximumLatitude = 0x97c449;

// GLOBAL: MAIN 0x209521f8
int g_firstFrameDone;

// GLOBAL: MAIN 0x209521fc
unsigned long g_lastClampFrame;

static void RunOneSecondTasks();
static int UpdatePause();
static void UpdateWindows();
static void UpdateFlightClamp();

// Runs one frame of the simulation. The main loop calls it repeatedly.
// Original: MAIN.DLL 0x2093ba50
// FUNCTION: MAIN 0x2093ba50
void RunFrame()
{
    ImportTable.global.state->shadow_draw_enable = ImportTable.global.state->shadow_draw_enable_master;
    RunOneSecondTasks();
    ImportTable.events.link->post(CHAIN_FRAME, ImportTable.global.state->frame_count, 0);
    if (ImportTable.global.state->demo_play_run) {
        if (UpdatePause() == 0)
            ImportTable.demo.link->playFrame();
        ImportTable.global.state->sim_disabled = 1;
    } else if (UpdatePause() == 0) {
        if (ImportTable.global.state->replay_run) {
            ImportTable.global.state->sim_disabled = 1;
        } else if (ImportTable.global.state->slew_active) {
            ImportTable.slew.link->update();
            ImportTable.global.state->sim_disabled = 1;
        } else {
            ImportTable.global.state->slew_reset = 1;
            ImportTable.global.state->sim_disabled = ImportTable.global.state->sim_disabled_request;
        }
    }
    LimitLatitude();
    if (ImportTable.global.state->crash_flag == 0) {
        int radius = 0;
        if (ImportTable.global.state->acc_plane0.visual_model_hdr)
            radius = ImportTable.global.state->acc_plane0.visual_model_hdr->radius;
        ImportTable.global.state->crash_flag = (unsigned short)ImportTable.graphics3d.link->testCrash(
            &ImportTable.global.state->plane0time.lla, radius);
    }
    UpdateWindows();
    ImportTable.graphics2d.link->updatePalette();
    ++ImportTable.global.state->frame_count;
    ImportTable.global.state->oldtime = ImportTable.api.link->application_timer_get();
    ImportTable.global.state->half_second_timer += ImportTable.global.state->oldtime * halfSecondStep;
    ImportTable.global.state->one_second_timer += ImportTable.global.state->oldtime * halfSecondStep / 2;
    ImportTable.global.state->two_second_timer += ImportTable.global.state->oldtime * halfSecondStep / 4;
    ImportTable.global.state->six_second_timer += ImportTable.global.state->oldtime * halfSecondStep / 2 / 6;
    ImportTable.global.state->half_second_flash =
        ImportTable.global.state->half_second_timer < ImportTable.global.state->oldtime * halfSecondStep;
    ImportTable.global.state->second_flash =
        ImportTable.global.state->one_second_timer < ImportTable.global.state->oldtime * halfSecondStep / 2;
    if (ImportTable.global.state->oldtime < 1000) {
        ImportTable.global.state->frame_fract = (short)(ImportTable.global.state->oldtime * 0x7fff / 1000);
        ImportTable.global.state->sim_frame_fract = ImportTable.global.state->frame_fract;
    } else {
        ImportTable.global.state->frame_fract = 0x7fff;
    }
    while (ImportTable.global.state->do_chain_18) {
        InterlockedDecrement((LONG*)&ImportTable.global.state->do_chain_18);
        ImportTable.events.link->post(CHAIN_18_HZ, 0, 0);
    }
    while (ImportTable.global.state->do_chain_6) {
        InterlockedDecrement((LONG*)&ImportTable.global.state->do_chain_6);
        ImportTable.events.link->post(CHAIN_6_HZ, 0, 0);
    }
    if (!g_firstFrameDone)
        g_firstFrameDone = 1;
    ImportTable.sound.link->update();
}

// Original: MAIN.DLL 0x2093bd40
// FUNCTION: MAIN 0x2093bd40
static void RunOneSecondTasks()
{
    if (ImportTable.global.state->do_chain_1) {
        InterlockedExchange((LONG*)&ImportTable.global.state->do_chain_1, 0);
        ImportTable.utilities.link->random32();
        ImportTable.events.link->post(CHAIN_1_HZ, ImportTable.global.state->elapsed_1hz_sync, 0);
        if (!(ImportTable.global.state->elapsed_1hz_sync & 1)) {
            if (!(ImportTable.global.state->elapsed_1hz_sync & 2)) {
                ImportTable.events.link->post(CHAIN_4_SECONDS, 0, 0);
                ImportTable.weather.link->update();
                if (ImportTable.global.state->elapsed_1hz_sync & 4)
                    ImportTable.events.link->post(CHAIN_8_SECONDS, 0, 0);
            }
        } else if (ImportTable.global.state->aircraft_strobes_available && !ImportTable.global.state->pp_elect) {
            ImportTable.global.state->strobe_flash = ImportTable.global.state->strobe_lights;
        }
        UpdateFlightClamp();
        if (ImportTable.global.state->land_me && ImportTable.global.state->land_me_available)
            ImportTable.landMe.link->update();
        else
            ImportTable.global.state->land_me = 0;
        ++ImportTable.global.state->elapsed_1hz_sync;
    }
}

// Applies pause_request to pause_flag, announces the change and mutes the sound.
// Returns the new pause_flag.
// Original: MAIN.DLL 0x2093be40
// FUNCTION: MAIN 0x2093be40
static int UpdatePause()
{
    if (!ImportTable.global.state->never_pause) {
        if (ImportTable.global.state->pause_request == 0 && ImportTable.global.state->pause_flag != 0)
            ImportTable.events.link->post(CHAIN_NOTIFICATION, NOTIFY_RESUMED, 0);
        else if ((ImportTable.global.state->pause_request == 1 || ImportTable.global.state->pause_request == 2) &&
            ImportTable.global.state->pause_flag == 0)
            ImportTable.events.link->post(CHAIN_NOTIFICATION, NOTIFY_PAUSED, 0);
        if (ImportTable.global.state->pause_request)
            ImportTable.global.state->pause_flag = 1;
        else
            ImportTable.global.state->pause_flag = 0;
    } else {
        ImportTable.global.state->pause_flag = 0;
    }
    if (ImportTable.global.state->pause_flag) {
        ImportTable.events.link->post(CHAIN_PAUSED_FRAME, 0, 0);
        if (ImportTable.global.state->pause_request != 2)
            ImportTable.global.state->sound_master = 0;
    } else {
        int previous = ImportTable.global.state->sound_master;
        ImportTable.global.state->sound_master =
            ImportTable.global.state->sound_master_request && !ImportTable.global.state->slew_active;
        if (ImportTable.global.state->sound_master != previous)
            ImportTable.sound.link->update();
    }
    return ImportTable.global.state->pause_flag;
}

// Original: MAIN.DLL 0x2093bf50
// FUNCTION: MAIN 0x2093bf50
static void UpdateWindows()
{
    ImportTable.windows.link->update();
    ImportTable.global.state->strobe_flash = 0;
}

// fs_clamp holds the aircraft for a few seconds after a flight was loaded. The
// requested altitude and heading take effect during the last of them.
// Original: MAIN.DLL 0x2093bf70
// FUNCTION: MAIN 0x2093bf70
static void UpdateFlightClamp()
{
    if (ImportTable.global.state->fs_clamp && ImportTable.global.state->frame_count != g_lastClampFrame) {
        g_lastClampFrame = ImportTable.global.state->frame_count;
        if (!ImportTable.global.state->pause_flag && !ImportTable.global.state->crash_seq) {
            ImportTable.global.state->fs_clamp >>= 1;
            if (ImportTable.global.state->fs_clamp == 1) {
                if (ImportTable.global.state->desired_altitude_set == 1) {
                    ImportTable.global.state->desired_altitude_set = 0;
                    ImportTable.global.state->plane0time.lla.alt.f = ImportTable.global.state->desired_altitude.f;
                    ImportTable.global.state->plane0time.lla.alt.i = ImportTable.global.state->desired_altitude.i;
                }
                if (ImportTable.global.state->desired_heading_set) {
                    if (ImportTable.global.state->desired_heading_set & 2)
                        ImportTable.global.state->plane0time.pbh.heading = ImportTable.global.state->desired_heading;
                    else if (ImportTable.global.state->desired_heading_set & 1)
                        ImportTable.global.state->plane0time.pbh.heading =
                            ImportTable.global.state->desired_heading + (ImportTable.global.state->magvar << 16);
                    ImportTable.global.state->desired_heading_set = 0;
                }
            }
        }
    }
}

// Keeps the user's aircraft away from the poles.
// Original: MAIN.DLL 0x2093c060
// FUNCTION: MAIN 0x2093c060
void LimitLatitude()
{
    if (ImportTable.global.state->plane0time.lla.lat.i > maximumLatitude)
        ImportTable.global.state->plane0time.lla.lat.i = maximumLatitude;
    if (ImportTable.global.state->plane0time.lla.lat.i < -maximumLatitude)
        ImportTable.global.state->plane0time.lla.lat.i = -maximumLatitude;
}
