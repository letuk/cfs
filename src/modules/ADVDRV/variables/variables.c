#include <stddef.h>
#include "variables/variables.h"
#include "adventure/program.h"
#include "interpreter/interpreter.h"
#include "module/events.h"
#include "module/imports.h"
#include "triggers/triggers.h"
#include "variables/variable_access.h"

#define FIELD(member) offsetof(GLOBAL, member)

// Offsets of the receivers in the structure behind GLOBAL::vor_info_ptr
#define RECEIVER1 0
#define RECEIVER2 4

// The compiler of the programs translates the names to these numbers. Unused ones are empty.
// GLOBAL: ADVDRV 0x2061a3a8
Variable g_variables[] = {
    { GetRadioFrequency, SetComFrequency, FIELD(com_freq) }, // 0
    { GetRadioFrequency, SetNavFrequency, FIELD(nav1_freq), 1 },
    { GetDmeDistance, 0, RECEIVER1, 1 },
    { GetObi, SetObi, FIELD(vor1_obi), 1 },
    { GetRadioFrequency, SetNavFrequency, FIELD(nav2_freq), 2 },
    { GetDmeDistance, 0, RECEIVER2, 2 },
    { GetObi, SetObi, FIELD(vor2_obi), 2 },
    { GetAdfFrequency, SetAdfFrequency, 0 },
    { GetTransponderCode, SetTransponderCode, FIELD(transponder_code) },
    { GetShortFlag, 0, FIELD(marker_beacon_outer), 1 },
    { GetShortFlag, 0, FIELD(marker_beacon_middle), 1 }, // 10
    { GetShortFlag, 0, FIELD(marker_beacon_inner), 1 },
    { GetProgramValue, 0, (int)&g_lastKey },
    { GetRandom, 0, 0 },
    { GetPositionLatitude, 0, FIELD(plane0time.lat) },
    { GetPositionLongitude, 0, FIELD(plane0time.lon) },
    { GetAltitude, 0, FIELD(plane0time.alt) },
    { GetPitch, 0, FIELD(plane0time.pitch) },
    { GetBank, 0, FIELD(plane0time.bank) },
    { GetMagneticHeading, 0, FIELD(plane0time.heading) },
    { GetShort, SetShort, FIELD(season_cycl), 0, 3 }, // 20
    { GetByte, SetHour, FIELD(clock_hour) },
    { GetByte, SetMinute, FIELD(clock_minute) },
    { GetByte, SetSecond, FIELD(clock_second) },
    { GetByteBits, 0, FIELD(vor1_back_course_flags), 0x80 },
    { GetVorLatitude, 0, RECEIVER1, FIELD(vor1_back_course_flags) },
    { GetVorLongitude, 0, RECEIVER1, FIELD(vor1_back_course_flags) },
    { GetVorAltitude, 0, RECEIVER1, FIELD(vor1_back_course_flags) },
    { GetVorBearing, 0, RECEIVER1, FIELD(vor1_back_course_flags) },
    { GetStationBits, 0, RECEIVER1, 0x01 },
    { GetStationBits, 0, RECEIVER1, 0x80 }, // 30
    { GetStationBits, 0, RECEIVER1, 0x40 },
    { GetLocalizerDirection, 0, RECEIVER1 },
    { GetGlideSlope, 0, RECEIVER1 },
    { GetByteBits, 0, FIELD(vor2_back_course_flags), 0x80 },
    { GetVorLatitude, 0, RECEIVER2, FIELD(vor2_back_course_flags) },
    { GetVorLongitude, 0, RECEIVER2, FIELD(vor2_back_course_flags) },
    { GetVorAltitude, 0, RECEIVER2, FIELD(vor2_back_course_flags) },
    { GetVorBearing, 0, RECEIVER2, FIELD(vor2_back_course_flags) },
    { GetStationBits, 0, RECEIVER2, 0x01 },
    { IsAdfReceived, 0, 0 }, // 40
    { GetAdfLatitude, 0, 0 },
    { GetAdfLongitude, 0, 0 },
    { GetAdfAltitude, 0, 0 },
    { 0 }, // 44
    { GetShortFlag, 0, FIELD(visual_cloud_1.active) },
    { GetWeatherAltitude, 0, FIELD(average_clouds.low_cloud_bot) },
    { GetWeatherAltitude, 0, FIELD(average_clouds.low_cloud_top) },
    { GetShortFraction, 0, FIELD(average_clouds.low_cloud_cover) },
    { GetShort, 0, FIELD(average_clouds_51.low_cloud_type) },
    { GetShort, 0, FIELD(average_clouds_51.low_turb) }, // 50
    { GetShortFlag, 0, FIELD(visual_cloud_2.active) },
    { GetWeatherAltitude, 0, FIELD(average_clouds.up_cloud_bot) },
    { GetWeatherAltitude, 0, FIELD(average_clouds.up_cloud_top) },
    { GetShortFraction, 0, FIELD(average_clouds.up_cloud_cover) },
    { GetShort, 0, FIELD(average_clouds_51.up_cloud_type) },
    { GetShort, 0, FIELD(average_clouds_51.up_turb) },
    { GetShortFlag, 0, FIELD(visual_cloud_cumulus.active) },
    { GetWeatherAltitude, 0, FIELD(average_clouds.thunder_bot) },
    { GetWeatherAltitude, 0, FIELD(average_clouds.thunder_top) },
    { GetShortFraction, 0, FIELD(average_clouds.thunder_cover) }, // 60
    { GetShort, 0, FIELD(average_clouds_51.thunder_cloud_type) },
    { GetShort, 0, FIELD(average_clouds_51.thunder_turb) },
    { GetWeatherAltitude, 0, FIELD(average_winds.wnd_surf_depth) },
    { GetShort, 0, FIELD(average_winds.wnd_surf_vel) },
    { GetMagneticDirection, 0, FIELD(average_winds.wnd_surf_dir) },
    { GetShort, 0, FIELD(average_winds.wnd_surf_turb) },
    { GetShort, 0, FIELD(average_winds.wnd_surf_type) },
    { GetWeatherAltitude, 0, FIELD(average_winds.wnd_low_bot) },
    { GetWeatherAltitude, 0, FIELD(average_winds.wnd_low_top) },
    { GetShort, 0, FIELD(average_winds.wnd_low_vel) }, // 70
    { GetAngle, 0, FIELD(average_winds.wnd_low_dir) },
    { GetShort, 0, FIELD(average_winds.wnd_low_turb) },
    { GetShort, 0, FIELD(average_winds.wnd_low_type) },
    { GetWeatherAltitude, 0, FIELD(average_winds.wnd_mid_bot) },
    { GetWeatherAltitude, 0, FIELD(average_winds.wnd_mid_top) },
    { GetShort, 0, FIELD(average_winds.wnd_mid_vel) },
    { GetAngle, 0, FIELD(average_winds.wnd_mid_dir) },
    { GetShort, 0, FIELD(average_winds.wnd_mid_turb) },
    { GetShort, 0, FIELD(average_winds.wnd_mid_type) },
    { GetWeatherAltitude, 0, FIELD(average_winds.wnd_up_bot) }, // 80
    { GetWeatherAltitude, 0, FIELD(average_winds.wnd_up_top) },
    { GetShort, 0, FIELD(average_winds.wnd_up_vel) },
    { GetAngle, 0, FIELD(average_winds.wnd_up_dir) },
    { GetShort, 0, FIELD(average_winds.wnd_up_turb) },
    { GetShort, 0, FIELD(average_winds.wnd_up_type) },
    { GetWeatherAltitude, 0, FIELD(average_temp_pres.tmp_surf_alt) },
    { GetTemperature, 0, FIELD(average_temp_pres.tmp_surf_temp) },
    { GetWeatherAltitude, 0, FIELD(average_temp_pres.tmp_low_alt) },
    { GetTemperature, 0, FIELD(average_temp_pres.tmp_low_temp) },
    { GetWeatherAltitude, 0, FIELD(average_temp_pres.tmp_mid_alt) }, // 90
    { GetTemperature, 0, FIELD(average_temp_pres.tmp_mid_temp) },
    { GetWeatherAltitude, 0, FIELD(average_temp_pres.tmp_up_alt) },
    { GetTemperature, 0, FIELD(average_temp_pres.tmp_up_temp) },
    { GetPressure, 0, FIELD(average_temp_pres.barom_pressure) },
    { GetShortFlag, 0, FIELD(average_temp_pres.barom_drift), 1 },
    { GetShortFlag, 0, FIELD(slew_active), 1 },
    { GetByteFlag, 0, FIELD(stall_warning), 1 },
    { GetByteFlag, 0, FIELD(overspeed_warning), 1 },
    { GetShortFlag, SendSwitchEvent, FIELD(parking_brk_pos), EVENT_PARKING_BRAKES_ON, EVENT_PARKING_BRAKES_OFF },
    { GetIntegerRatio, 0, FIELD(flaps_left_pos), 16383 }, // 100
    { GetIntegerRatio, 0, FIELD(flaps_right_pos), 16383 },
    { GetShortRatio, 0, FIELD(yoke_pos_x), 16384 },
    { GetShortRatio, 0, FIELD(yoke_pos_y), -16384 },
    { GetShortRatio, 0, FIELD(rudped_pos), 16384 },
    { GetShortRatio, SetElevatorTrim, FIELD(elvtrm_pos), 16384 },
    { GetShortRatio, 0, FIELD(lbrake_pos), 32767 },
    { GetShortRatio, 0, FIELD(rbrake_pos), 32767 },
    { GetIntegerRatio, 0, FIELD(gear_pos1), 16383 },
    { GetIntegerRatio, 0, FIELD(gear_pos2), 16383 },
    { GetIntegerRatio, 0, FIELD(gear_pos3), 16383 }, // 110
    { GetFuel, 0, FIELD(fuel_tanks.left_main) },
    { GetFuel, 0, FIELD(fuel_tanks.right_main) },
    { GetFuel, 0, FIELD(fuel_tanks.left_aux) },
    { GetFuel, 0, FIELD(fuel_tanks.right_aux) },
    { GetGroundAltitude, 0, FIELD(ground_alt) },
    { GetVerticalSpeed, 0, FIELD(vertical_speed) },
    { GetIntegerRatio, 0, FIELD(airspeed_true), 128 },
    { GetIntegerRatio, 0, FIELD(airspeed_indicated), 128 },
    { GetSignedAngle, 0, FIELD(magvar) },
    { GetGroundTrack, 0, 0 }, // 120
    { GetIntegerFlag, SendSwitchEvent, FIELD(autop_master), EVENT_AUTOPILOT_ON, EVENT_AUTOPILOT_OFF },
    { GetIntegerFlag, SendSwitchEvent, FIELD(heading_lock), EVENT_HEADING_LOCK_ON, EVENT_HEADING_LOCK_OFF },
    { GetAngle, SetAngle, FIELD(heading_lock_dir) },
    { GetIntegerFlag, SendSwitchEvent, FIELD(altit_lock), EVENT_ALTITUDE_LOCK_ON, EVENT_ALTITUDE_LOCK_OFF },
    { GetAutopilotAltitude, SetAutopilotAltitude, FIELD(altit_lock_var) },
    { GetIntegerFlag, SendSwitchEvent, FIELD(wing_leveler), EVENT_WING_LEVELER_ON, EVENT_WING_LEVELER_OFF },
    { GetIntegerFlag, SendSwitchEvent, FIELD(att_hold), EVENT_ATTITUDE_HOLD_ON, EVENT_ATTITUDE_HOLD_OFF },
    { GetIntegerFlag, SendSwitchEvent, FIELD(gs_hold), EVENT_GLIDE_SLOPE_HOLD_ON, EVENT_GLIDE_SLOPE_HOLD_OFF },
    { GetIntegerFlag, SendSwitchEvent, FIELD(nav1_lock), EVENT_NAV1_LOCK_ON, EVENT_NAV1_LOCK_OFF },
    { GetIntegerFlag, SendSwitchEvent, FIELD(apr_hold), EVENT_APPROACH_HOLD_ON, EVENT_APPROACH_HOLD_OFF }, // 130
    { GetIntegerFlag, SendSwitchEvent, FIELD(bc_hold), EVENT_BACK_COURSE_HOLD_ON, EVENT_BACK_COURSE_HOLD_OFF },
    { GetByte, SetByte, FIELD(emergency), 0, 15 },
    { GetByteFlag, 0, FIELD(retractable_gear), 1 },
    { GetByte, 0, FIELD(engine_type) },
    { GetIntegerFlag, SetIntegerFlag, FIELD(smoke_enable), 1 },
    { GetShortBits, 0, FIELD(average_clouds_51.up_charact), 1 },
    { GetShortBits, 0, FIELD(average_clouds_51.low_charact), 1 },
    { GetShortBits, 0, FIELD(average_clouds_51.thunder_charact), 1 },
    { GetByteFlag, 0, FIELD(sim_on_ground), 1 },
    { IsInstrumentWorking, SetInstrumentWorking, FIELD(pp_air) }, // 140
    { GetInvertedShortFlag, SetShortFlag, FIELD(indicated_aspd), 0, 1 },
    { IsInstrumentWorking, SetInstrumentWorking, FIELD(pp_altim) },
    { GetAngleOfAttack, 0, FIELD(angle_of_attack_ind) },
    { IsInstrumentWorking, SetInstrumentWorking, FIELD(pp_attitude) },
    { GetIntegerFlag, SetIntegerFlag, FIELD(auto_coord), 1 },
    { GetIntegerRatio, SetFlaps, FIELD(flaps_handle_pos), 16383 },
    { GetShortRatio, 0, FIELD(g_force), 624 },
    { GetIntegerFlag, SetIntegerFlag, FIELD(gear_failure), 1 },
    { 0 }, // 149
    { 0 }, // 150
    { GetIntegerFlag, SetGear, FIELD(gear_handle_pos) },
    { IsInstrumentWorking, SetInstrumentWorking, FIELD(pp_heading) },
    { GetByteFlag, SetByteFlag, FIELD(panel_lights), 1 },
    { 0 }, // 154
    { 0 }, // 155
    { 0 }, // 156
    { IsInstrumentWorking, SetInstrumentWorking, FIELD(pp_turn_coord) },
    { GetByteRatio, 0, FIELD(turn_coordinator_ball), 127 },
    { IsInstrumentWorking, SetInstrumentWorking, FIELD(pp_vert_vel) },
    { GetByteRatio, 0, FIELD(vor1_needle), 127 }, // 160
    { GetByteRatio, 0, FIELD(vor1_gs_needle), -127 },
    { GetByteRatio, 0, FIELD(vor2_needle), 127 },
    { GetProgramValue, SetProgramFlag, (int)&g_soundEnabled },
    { GetProgramValue, SetProgramFlag, (int)&g_messagesEnabled },
    { GetProgramValue, 0, (int)&g_selectedLesson },
    { GetThrottle, SetThrottle, FIELD(eng1.throttle_lvr_pos), 1 },
    { GetThrottle, SetThrottle, FIELD(eng2.throttle_lvr_pos), 2 },
    { GetThrottle, SetThrottle, FIELD(eng3.throttle_lvr_pos), 3 },
    { GetThrottle, SetThrottle, FIELD(eng4.throttle_lvr_pos), 4 },
    { GetElapsedTime, 0, 0 }, // 170
    { GetByte, 0, FIELD(vor1_tf_flag) },
    { GetByte, 0, FIELD(vor2_tf_flag) },
    { GetAdfBearing, 0, 0 },
    { GetInteger, SetInteger, FIELD(engine_control_select), 0, 15 },
    { GetProgramValue, 0, (int)&g_triggerCount },
    { GetSoundPlaying, 0, 0 },
    { GetAxisKeyPressed, 0, 0 },
    { GetMissionFlagB0, SetMissionFlagB0, 0 },
    { GetMissionFlagB4, SetMissionFlagB4, 0 },
    { GetMissionValueBC, SetMissionValueBC, 0 }, // 180
    { GetMissionValue7C, 0, 0 },
};

#define LAST_VARIABLE 181

// Original: ADVDRV.DLL 0x20613de0
// FUNCTION: ADVDRV 0x20613de0
double GetVariable(int index)
{
    double (*get)(const Variable* variable);

    if (index >= 0 && index <= LAST_VARIABLE) {
        get = g_variables[index].get;
        if (get)
            return get(&g_variables[index]);
    }
    InvalidProgram();
    return 0.0;
}

// Original: ADVDRV.DLL 0x20613e20
// FUNCTION: ADVDRV 0x20613e20
void SetVariable(int index, double value)
{
    void (*set)(const Variable* variable, double value);

    if (index >= 0 && index <= LAST_VARIABLE) {
        set = g_variables[index].set;
        if (set) {
            set(&g_variables[index], value);
            return;
        }
    }
    InvalidProgram();
}

// Original: ADVDRV.DLL 0x20613e60
// FUNCTION: ADVDRV 0x20613e60
int IsReadOnly(int index)
{
    if (index >= 0 && index <= LAST_VARIABLE)
        return g_variables[index].set == 0;
    InvalidProgram();
    return TRUE;
}
