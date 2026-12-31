#include "module/linkage.h"

void ModuleInit(void);

// Temperatures use 1/256 degree C and pressure uses 1/16 millibar.
enum {
    NO_TEMPERATURE_LAYER = -9999,
    SURFACE_TEMPERATURE = 0x1400, // 20 degrees C
    INITIAL_PRESSURE = 0x3f50,    // 1013 millibars
    INITIAL_VISIBILITY = 2012     // 20.12 miles
};

// GLOBAL: GLOBAL 0x20913000
__declspec(dllexport) GLOBAL Linkage = {
    // FS6LINK header
    2,                      // ModuleID
    ModuleInit,             // ModuleInit
    ModuleInit,             // ModuleDeinit - Same empty callback as ModuleInit.
    0,                      // ModuleFlags
    0,                      // ModulePriority
    0,                      // DialogTable

    // Simulator and startup state
    0,                      // sysmode
    0,                      // sysmode_bitmap
    0,                      // scale_overflow
    0,                      // ground_alt
    { 0 },                  // startup_mode

    // Logbook
    0,                      // logflag
    { 0 },                  // logbook_filename
    0,                      // logbook_time_day
    0,                      // logbook_time_instrument
    0,                      // logbook_time_night
    0,                      // logbook_time_total

    // Local and UTC clocks
    12,                     // clock_hour - Noon until the clock is initialized.
    0,                      // clock_minute
    0,                      // clock_second
    0,                      // zulu_hour
    0,                      // zulu_minute
    0,                      // zulu_day
    0,                      // zulu_year
    TRUE,                   // sysclock_check - Initialize from the system clock.
    0,                      // dst_active_flag
    0,                      // time_zone_ofs
    0,                      // season_cycl

    // Event timing and simulation control
    0,                      // do_chain_18
    0,                      // do_chain_6
    0,                      // do_chain_1
    0,                      // elapsed_1hz_sync
    { 0 },                  // elapsed_seconds
    0,                      // pause_request
    0,                      // pause_flag
    0,                      // sim_disabled_request
    0,                      // sim_disabled
    0,                      // sim_frame_fract

    // Aircraft controls and lights
    TRUE,                   // auto_coord - Automatic rudder coordination.
    0,                      // panel_lights
    0,                      // strobe_lights
    0,                      // strobe_flash
    1,                      // regen_flg
    2,                      // seqsel - Panel selection 2.
    0,                      // landing_lights
    { 0 },                  // landing_lights_pbh
    0,                      // pitot_heat

    // Frame timing and instrument readings
    0,                      // magvar
    0,                      // oldtime
    0,                      // tick18
    0x1fff,                 // frame_fract - About 0.25 seconds at 0x7fff ticks per second.
    0,                      // frame_count
    0,                      // zoom_view
    0,                      // zoom_map
    0,                      // ground_velocity
    0,                      // airspeed_true
    0,                      // airspeed_indicated
    0,                      // airspeed_true_calibrate
    0,                      // barber_pole_aspd
    0,                      // vertical_speed
    0,                      // whiskey_compass_ind_deg

    // Display coordinates and rendering
    0,                      // atc_enabled
    0,                      // color_var
    0,                      // vcount
    0,                      // convex_surface
    0,                      // STUPID_UNUSED_xbiasf
    { 0 },                  // xbias
    0,                      // STUPID_UNUSED_ybiasf
    { 0 },                  // ybias
    0,                      // STUPID_UNUSED_zbiasf
    { 0 },                  // zbias
    0,                      // scale_factor
    0,                      // mipmap_enable
    0,                      // specular_value

    // Aircraft systems and failures
    0,                      // linear_controls
    0,                      // linear_controls_scale
    INITIAL_PRESSURE,       // altimeter_barom_pressure
    0,                      // mode_loaded_flag
    0,                      // amps
    0,                      // real_airframe
    0,                      // real_tank_sel
    0,                      // real_eng_stop
    0,                      // real_flameout
    0,                      // real_magnetos
    0,                      // real_mixture
    0,                      // repair_refuel
    0,                      // repair_refuel_counter

    // Radio tuning and messages
    0,                      // adf_freq
    // Packed decimal digits above 100 MHz.
    0x2485,                 // com_freq - 124.85 MHz
    0x1050,                 // nav1_freq - 110.50 MHz
    0x1390,                 // nav2_freq - 113.90 MHz
    0,                      // transponder_code
    0,                      // adf_ext_freq
    0,                      // radios_25_khz
    0,                      // adf_500_hz
    0,                      // com_freq_change
    7,                      // com_text_rate - WINMSG scrolls at 90 pixels per second.

    // Ground contact and warnings
    0,                      // emergency
    0,                      // fs_clamp
    TRUE,                   // sim_on_ground
    0x0fff,                 // sim_no_touchdown_detect - Suppress touchdown detection for 12 ground updates.
    0,                      // stall_warning
    0,                      // overspeed_warning
    0,                      // turn_coordinator_ball
    100,                    // reliability_sense
    0,                      // panel_light_burnout

    // Navigation receivers
    1,                      // navcur - Select NAV 1.
    1,                      // vorcur - Select VOR 1.
    1,                      // dmecur - Select DME 1.
    0,                      // delta_heading_rate
    0,                      // loc_conflict
    0,                      // loc_select
    0,                      // vor_info_ptr
    0x01,                   // get_vor
    0,                      // get_adf
    0,                      // get_com
    0,                      // get_magvar

    // Horizon, scenery and map colors
    0,                      // generate_horizon
    0,                      // sky_textured
    0,                      // ground_texture
    0,                      // building_texture
    0,                      // coord_set_method
    0,                      // gradient_horizon
    0,                      // unused_bool16
    32,                     // north_seasonal_lat - PREFS NORTH_SEASONAL_LAT
    32,                     // south_seasonal_lat - PREFS SOUTH_SEASONAL_LAT
    0,                      // view_alt
    0,                      // map_ground_textures
    0,                      // grass
    0,                      // sky
    0x7777,                 // skycol
    0xbbbb,                 // gndcol
    0,                      // scolor_var
    0,                      // citcol
    0,                      // watcol
    0,                      // mtncol
    0,                      // pkcol
    0,                      // c_water_map
    0,                      // c_ground_map
    10,                     // c_texture
    0,                      // fe_mode

    // Scenery database
    { 0 },                  // far_scan_bound
    { 0 },                  // near_scan_bound
    { 0 },                  // fe_mask_bound
    { 0 },                  // border_seed
    { 0 },                  // world_set_id
    0,                      // database_reinterrogate
    "scenery\\world.vis",   // world_file - Scenery library index.

    // View and smoke settings
    2,                      // fulltower_force - PREFS FULL_SCREEN
    0,                      // fulltower_cycl
    0,                      // window_titles
    0,                      // stars2
    1,                      // see_self_cycl - WINDOW copies ui_see_self_cycl here.
    0,                      // dummy_16
    0,                      // smoke_system_available
    0,                      // smoke_enable
    { 0 },                  // unused000

    // Aircraft positions
    { 0 },                  // plane0time
    { 0 },                  // plane1time
    { 0 },                  // visual_time

    // Slew controls
    0,                      // slew_active
    0,                      // slew_reset
    0,                      // slew_zero_pbh
    0,                      // slew_bank
    0,                      // slew_heading
    0,                      // slew_alt
    0,                      // slew_ahead
    0,                      // slew_sideways
    0,                      // slew_pitch
    0,                      // slew_ahead_log
    0,                      // slew_sideways_log
    0,                      // slew_scenery_edit
    INFO_GEN_LATLON,        // slew_dig_gen - Show coordinates in slew mode.
    0,                      // slew_vel
    0,                      // flight_dig_gen
    0,                      // axis_cycl

    // Aircraft configuration
    0,                      // ac_category
    0,                      // sim_airframe_type
    0,                      // engine_type
    0,                      // gear_type
    TRUE,                   // retractable_gear
    0,                      // indicated_aspd

    // Replay and demo recording
    0,                      // replay_loop
    0,                      // replay_loop_ptr
    0,                      // replay_loop_seconds
    0,                      // replay_play_ptr
    0,                      // replay_record_ptr
    0,                      // replay_run
    0,                      // replay_seconds
    0,                      // replay_seconds_available
    100,                    // replay_speed - Normal playback at 100 percent.
    { 0 },                  // startup_demo
    0,                      // demo_at_startup
    0,                      // demo_buf_ptr
    0,                      // demo_play_end
    0,                      // demo_play_inhibited
    0,                      // demo_play_keypress
    0,                      // demo_play_loop
    0,                      // demo_play_ptr
    0,                      // demo_play_run
    2,                      // demo_rec_interval - One sample per 18 ticks (one second).
    0,                      // demo_rec_run

    // Installed equipment
    0,                      // aircraft_autopilot_available
    0,                      // aircraft_vs_hold_available
    0,                      // auto_throttle_aspd_available
    0,                      // auto_throttle_mach_available
    0,                      // auto_throttle_rpm_available
    0,                      // aircraft_flaps_available
    0,                      // aircraft_stall_horn_available
    0,                      // aircraft_engine_mixture_available
    0,                      // aircraft_carb_heat_available
    0,                      // aircraft_pitot_heat_available
    0,                      // aircraft_spoiler_available
    0,                      // aircraft_is_tail_dragger
    0,                      // aircraft_strobes_available
    0,                      // aircraft_prop_type_available
    0,                      // aircraft_toe_brakes_available
    0,                      // aircraft_nav1_available
    0,                      // aircraft_nav2_available
    0,                      // aircraft_markers_available
    0,                      // aircraft_nav1_obs_available
    0,                      // aircraft_nav2_obs_available
    0,                      // aircraft_vor2_gauge_available
    0,                      // aircraft_gyro_drift_available

    // Autopilot
    0,                      // autop_master
    0,                      // wing_leveler
    0,                      // nav1_lock
    0,                      // heading_lock
    0,                      // heading_lock_dir
    0,                      // altit_lock
    0,                      // altit_lock_var
    0,                      // att_hold
    0,                      // airspeed_hold
    0,                      // airspeed_hold_var
    0,                      // mach_hold
    0,                      // mach_hold_var
    0,                      // vertical_hold
    0,                      // vertical_hold_var
    0,                      // rpm_hold
    0,                      // rpm_hold_var
    0,                      // gs_hold
    0,                      // apr_hold
    0,                      // bc_hold
    0,                      // yaw_damper
    0,                      // auto_takeoff_power_active
    0,                      // auto_throttle_arm

    // Flight analysis
    0,                      // analysis_mode
    0,                      // analysis_course_record
    0,                      // analysis_course_display
    0,                      // analysis_course_clear
    0,                      // analysis_course_resolution
    0,                      // analysis_course_depth

    // Crash detection
    0,                      // crash_model_available
    0,                      // crash_cycl
    0,                      // crash_flag
    0,                      // crash_type
    0,                      // crash_seq
    0,                      // crash_protector
    0,                      // crash_cracks
    0,                      // crash_vertical_speed
    0,                      // crash_airspeed_true
    0,                      // crash_aircraft_damage
    0,                      // crash_off_runway
    0,                      // crash_with_other

    // Automatic landing
    0,                      // land_me
    0,                      // land_me_available
    { 0 },                  // landme_vars

    // Engines and fuel
    0,                      // fuel_flow
    80,                     // prop_length
    0x5000,                 // oil_amount - SIM1 restores this value when refilling the tanks.
    0x01,                   // engine_control_select - Engine 1 only.
    { 0 },                  // unused001
    { 0 },                  // eng1
    { 0 },                  // eng2
    { 0 },                  // eng3
    { 0 },                  // eng4
    0,                      // number_of_engines
    0,                      // prop_adv_sel
    0,                      // fuel_wgt_per_gal
    1,                      // fuel_tank_selector - All tanks.
    0,                      // cross_feed
    0,                      // throttle_lower_limit

    // Instruments and sound
    0,                      // systems_available
    0,                      // instruments_available
    0,                      // gauge_update
    0,                      // gauge_style
    0,                      // mach_max_operate
    0,                      // autopilot_altitude_manually_tunable
    0,                      // autopilot_heading_manually_tunable
    0,                      // suction_pressure
    0,                      // sound_master_request
    0,                      // sound_master

    // Lighting and scenery
    0,                      // light_source_x
    0,                      // light_source_y
    0,                      // light_source_z
    0,                      // shadow_density
    { 0 },                  // seed8_lat
    { 0 },                  // seed8_lon
    { 0 },                  // seed8_alt
    0,                      // seed8_scale
    0,                      // moonlight_sky
    0,                      // show_stars
    0,                      // approach_lights
    0,                      // image_complexity

    // Instrument and system failures
    0,                      // pp_adf
    0,                      // pp_air
    0,                      // pp_altim
    0,                      // pp_attitude
    0,                      // pp_com
    0,                      // pp_compass
    0,                      // pp_elect
    0,                      // pp_engine
    0,                      // pp_fuel_ind
    0,                      // pp_heading
    0,                      // pp_vert_vel
    0,                      // pp_xpndr
    0,                      // pp_nav
    0,                      // pp_pitot
    0,                      // pp_turn_coord
    0,                      // pp_vacuum

    // Aircraft ground clearance
    0xca20,                 // static_cg_to_ground - About 0.79 m in 16.16 fixed point.

    // User preferences
    0,                      // demo_check
    2,                      // sound_check - Leave the sound master request unchanged.
    0,                      // weather_check
    0,                      // no_splash_screen
    0,                      // no_quicktips
    0,                      // no_panel_stretching
    0,                      // no_panel_masking
    TRUE,                   // ask_on_exit - Prompt before exiting.
    TRUE,                   // pause_on_lost_focus - Pause when the application loses focus.
    0,                      // advanced_weather_flag
    0,                      // lo_res_render
    0,                      // perf_mode
    0,                      // fullscreen_flag

    // Marker beacons
    0,                      // marker_beacon_inner
    0,                      // marker_beacon_middle
    0,                      // marker_beacon_outer

    // Flight control positions
    0,                      // yoke_pos_y
    0,                      // yoke_ind_y
    0,                      // yoke_pos_x
    0,                      // yoke_ind_x
    0,                      // rudped_pos
    0,                      // rudped_ind
    0,                      // v400_throtl_pos
    0,                      // elvtrm_pos
    0,                      // elvtrm_ind
    0,                      // lbrake_pos
    0,                      // rbrake_pos
    0,                      // parking_brk_pos
    0,                      // brake_ind
    0,                      // spoilers_armed
    0,                      // spoilers_handle_pos
    0,                      // spoilers_left_pos
    0,                      // spoilers_right_pos
    0,                      // flaps_handle_pos
    0,                      // flaps_left_pos
    0,                      // flaps_right_pos
    0,                      // gear_handle_pos
    0,                      // gear_pos1
    0,                      // gear_pos2
    0,                      // gear_pos3
    0,                      // gear_pump_pos
    0,                      // gear_failure

    // Keyboard and mouse controls
    0,                      // kbd_brakes
    64,                     // kbd_sensail - Aileron sensitivity.
    64,                     // kbd_senselev - Elevator sensitivity.
    64,                     // kbd_sensrud - Rudder sensitivity.
    35,                     // mouse_as_yoke_sens_y - Elevator sensitivity.
    25,                     // mouse_as_yoke_sens_x - Aileron sensitivity.
    64,                     // mouse_as_yoke_null - PREFS MOU_NUL

    // Display buffers
    0,                      // polygon_edge_list_base
    0,                      // polygon_edge_list_ptr

    // Simulation rate and instrument readouts
    0,                      // units_of_measure
    0x0100,                 // sim_speed - Normal speed with eight fractional bits.
    "1.0",                  // zoomd - Unit zoom.
    "12:00:00",             // clock_readout - Local time in HH:MM:SS.
    // The DME updates replace digits in place and preserve the periods.
    "00.0",                 // dme1_dst
    "111.",                 // dme1_spd
    "12.3",                 // dme2_dst
    "321.",                 // dme2_spd

    // Instrument state
    0,                      // gyro_drift_error
    0,                      // sound_action
    0,                      // dmespeed
    0,                      // dmespeed2
    0,                      // dme1_update
    0,                      // realism_sense
    0,                      // realism_systems

    // VOR, ADF and localizer indications
    0,                      // vor1_needle
    0,                      // vor1_gs_needle
    0,                      // vor1_back_course_flags
    0,                      // vor1_tf_flag
    0,                      // vor1_gs_flag
    0,                      // vor1_obi
    0,                      // nav1_vorrad
    0,                      // vor2_request
    0,                      // vor2_visible
    0,                      // vor2_needle
    0,                      // vor2_back_course_flags
    0,                      // vor2_tf_flag
    0,                      // vor2_gs_flag
    0,                      // vor2_obi
    0,                      // nav2_vorrad
    0,                      // adf_request
    0,                      // adf_visible
    0,                      // adf_needle
    0,                      // adf_card_degrees
    0,                      // logol_vor_active
    0,                      // logol_gs_ratio
    0,                      // logol_loc_dir
    { 0 },                  // logol_vor1_location
    { 0 },                  // logol_vor2_location
    0,                      // locdir2

    // Texture and image settings
    0,                      // txtr_seg
    0,                      // texture_flag
    0,                      // texture_quality
    0,                      // texture_ix
    0,                      // texture_iy
    0,                      // texture_iz
    0,                      // haze_factor
    0,                      // texture_lx
    0,                      // texture_lz
    0,                      // texture_ux
    0,                      // texture_uz
    0,                      // image_quality
    0,                      // texture_avail
    0,                      // load_all_textures
    0xffff,                 // brightness - Full daylight.
    0,                      // color_range
    0,                      // color_range_set
    20,                     // system_colors
    0xffff,                 // lcolor_intensity - Full intensity.
    0,                      // lcolor_reserved
    0xffff,                 // scolor_intensity - Full intensity.
    0,                      // scolor_reserved
    0,                      // anti_alias
    0,                      // image_smoothing
    0,                      // haze_table_available
    0,                      // haze_height
    0,                      // haze_flag

    // View transforms
    { 0 },                  // visual_position
    { 0 },                  // stupid_fucking_unused_space
    { 0 },                  // stupid_fucking_unused_space2
    0,                      // stupid_fucking_unused_space3
    0,                      // shadow_draw_enable
    0,                      // shadow_draw_enable_master
    0,                      // xfrm_zoom
    0,                      // xfrm_zoom_c
    0,                      // xfrm_zoom_f
    { 0 },                  // unused002

    // View position and orientation
    0,                      // gen_model
    0,                      // rbias
    { 0 },                  // tower_position
    { 0 },                  // track_position
    2,                      // hemisphere_NS - Default to north.
    1,                      // hemisphere_EW - Default to west.
    { 0 },                  // eyepoint
    0x2000,                 // pix_ratio - Unity with 13 fractional bits.
    0,                      // axr
    0,                      // ayr
    TRUE,                   // smooth_view_trans - Smooth view transitions.
    0,                      // track_plane1
    1,                      // oriair_flg
    2,                      // map_orientation - PREFS MAP_ORIENTATION
    0,                      // pixwait
    0,                      // shadow_flag
    0,                      // image_complex
    0,                      // map_view

    // Scenery variables
    0,                      // rootvar_free0
    0,                      // rootvar_free1
    0,                      // rootvar_free2
    0,                      // rootvar_free3
    0,                      // rootvar_free4
    0,                      // tp0
    0,                      // tp1
    0,                      // tp2
    0,                      // tp3
    0,                      // tp4
    0,                      // tp5
    0,                      // usrvar
    0,                      // usrvr2
    0,                      // usrvr3
    0,                      // usrvr4
    0,                      // usrvr5
    0,                      // bomhit
    0,                      // spar10
    0,                      // spar11
    0,                      // spar12
    0,                      // spar13
    0,                      // spar14
    0,                      // spar15
    0,                      // spar16
    0,                      // spar17
    0,                      // spar18

    // Scenery coordinates and colors
    0,                      // out_of_range
    0,                      // visual_lat_mirror
    0,                      // visual_lon_mirror
    0,                      // visual_alt_mirror
    0,                      // wngcol
    1,                      // clrgrs
    7,                      // clrsky
    1,                      // cldgrs
    10,                     // cld1bot
    10,                     // cld1top
    15,                     // cld2bot
    15,                     // cld2top
    6,                      // dsksky
    15,                     // incld1
    15,                     // incld2
    2,                      // water
    15,                     // mtnday
    15,                     // pkday
    10,                     // citday
    10,                     // citngt
    8,                      // cldmtn
    15,                     // spcp05
    0,                      // spcp06
    0,                      // spcp07
    0,                      // spcp08
    0,                      // spcp09
    0,                      // spcp10
    0,                      // pntr0
    0,                      // pntr1
    0,                      // pntr2
    0,                      // pntr3
    0,                      // altlim
    0,                      // clodb1
    0,                      // clodt1
    0,                      // clodb2
    0,                      // clodt2

    // Aircraft display state
    0,                      // apl_status1
    0,                      // apl_status2
    0,                      // apl_status3
    0,                      // apl_status4
    0,                      // apl_status5
    0,                      // body_col
    1,                      // image_complexity_cycl

    // Electronic flight instrument system
    0,                      // efis_active
    0,                      // efis_altit
    0,                      // efis_density
    0,                      // efis_depth
    0x01,                   // efis_init_flag - Refresh the EFIS station.
    2,                      // efis_mode - VOR
    0,                      // efis_navaid
    0,                      // efis_type

    // Cloud rendering and ambient conditions
    { 0 },                  // visual_cloud_1
    { 0 },                  // visual_cloud_2
    { 0, 0, 0, 1000 },      // visual_cloud_cumulus - Thickness 1000 m.
    0,                      // cloud_thickness
    0,                      // cloud_whisping
    0,                      // inside_clouds
    { INITIAL_VISIBILITY }, // average_visib_filtered
    { INITIAL_VISIBILITY }, // average_visib
    0x0f00,                 // ambient_temp_degC - 15 degrees C in units of 1/256 degree.
    INITIAL_PRESSURE,       // ambient_pres_mbar
    0,                      // ambient_wind_vel
    0,                      // ambient_wind_dir
    0,                      // ambient_winde
    0,                      // ambient_windn
    0,                      // ambient_winda

    // Averaged weather
    { 0 },                  // average_clouds
    // Only the surface layer is enabled in each temperature profile.
    { // average_temp_pres
        NO_TEMPERATURE_LAYER, 0, // upper altitude and temperature
        NO_TEMPERATURE_LAYER, 0, // middle altitude and temperature
        NO_TEMPERATURE_LAYER, 0, // lower altitude and temperature
        0, SURFACE_TEMPERATURE,  // surface altitude and temperature
        0, 0,                    // variation and range
        INITIAL_PRESSURE, 0     // pressure and drift
    },
    { 0 },                  // average_winds
    { 0 },                  // average_clouds_51
    0,                      // in_cloud_turb
    0,                      // in_cloud_type
    0,                      // in_cloud_charact
    0,                      // inside_a_cloud

    // Global weather
    0,                      // global_auto_clouds
    0,                      // global_auto_winds
    0,                      // global_auto_fronts
    0,                      // global_auto_turb
    0,                      // wea_indx
    { 0 },                  // global_clouds
    { // global_temp_pres
        NO_TEMPERATURE_LAYER, 0, // upper altitude and temperature
        NO_TEMPERATURE_LAYER, 0, // middle altitude and temperature
        NO_TEMPERATURE_LAYER, 0, // lower altitude and temperature
        0, SURFACE_TEMPERATURE,  // surface altitude and temperature
        0, 0,                    // variation and range
        INITIAL_PRESSURE, 0     // pressure and drift
    },
    { 0 },                  // global_winds
    { 0 },                  // global_clouds_51
    { INITIAL_VISIBILITY }, // global_visib

    // First local weather area
    { 0 },                  // local1_area_def
    { 0 },                  // local1_clouds
    { // local1_temp_pres
        NO_TEMPERATURE_LAYER, 0, // upper altitude and temperature
        NO_TEMPERATURE_LAYER, 0, // middle altitude and temperature
        NO_TEMPERATURE_LAYER, 0, // lower altitude and temperature
        0, SURFACE_TEMPERATURE,  // surface altitude and temperature
        0, 0,                    // variation and range
        INITIAL_PRESSURE, 0     // pressure and drift
    },
    { 0 },                  // local1_winds
    { 0 },                  // local1_clouds_51
    { INITIAL_VISIBILITY }, // local1_visib

    // Second local weather area
    { 0 },                  // local2_area_def
    { 0 },                  // local2_clouds
    { // local2_temp_pres
        NO_TEMPERATURE_LAYER, 0, // upper altitude and temperature
        NO_TEMPERATURE_LAYER, 0, // middle altitude and temperature
        NO_TEMPERATURE_LAYER, 0, // lower altitude and temperature
        0, SURFACE_TEMPERATURE,  // surface altitude and temperature
        0, 0,                    // variation and range
        INITIAL_PRESSURE, 0     // pressure and drift
    },
    { 0 },                  // local2_winds
    { 0 },                  // local2_clouds_51
    { INITIAL_VISIBILITY }, // local2_visib

    // Weather and time of day
    0,                      // tmpvar
    0,                      // cloud_dev_fract
    0,                      // weather_deviation
    0,                      // weather_ptr
    0,                      // weather_turb
    0,                      // weather_window
    0,                      // wind_updraft
    0,                      // synchronize_clouds
    0,                      // time_of_day_master
    0,                      // texture_synth
    0,                      // time_of_day
    0,                      // preferred_span

    // Beacon timing and dynamic scenery
    0x0001,                 // beacon_counter1 - One bit rotates left three times per second.
    0,                      // beacon_counter2
    0,                      // beacon_counter3
    0,                      // beacon_counter4
    0,                      // beacon_counter5
    0,                      // dyn_air_traffic
    0,                      // dyn_ground_traffic
    0,                      // dyn_service_traffic
    0,                      // dyn_other_traffic
    0,                      // dyn_scenery_density

    // Windows and views
    0,                      // pcurrent_awind
    0,                      // pcurrent_viewblock
    0,                      // pactive_awind
    0,                      // pactive_viewblock
    // WINDOW selects the active border color at a brightness threshold of 0x8000.
    0x691f,                 // c_border_active_day
    0x6910,                 // c_border_active_night
    0x6900,                 // c_border_inactive
    0,                      // enable_track_mode
    0,                      // ground_shadows
    0,                      // aircraft_shadows
    { 0 },                  // unused003

    // Aircraft rendering and flight state
    TRUE,                   // aircraft_texture
    TRUE,                   // propeller_visible
    0,                      // g_force
    TRUE,                   // water_texture
    0,                      // angle_of_attack_ind
    0,                      // ailer_pos
    0,                      // elev_pos
    0,                      // rudder_pos
    0,                      // mach
    0,                      // speed_of_sound
    0,                      // total_air_temp
    0,                      // sim_module_ptr
    0,                      // sim_state_ptr
    TRUE,                   // draw_user_aircraft
    { 0 },                  // acc_plane0
    0,                      // surface_type
    0,                      // surface_condition

    // Target altitude and heading
    0,                      // desired_altitude_set
    0,                      // desired_heading_set
    { 0 },                  // desired_altitude
    0,                      // desired_heading
    0,                      // old_second_flash
    0,                      // old_approach_flash
    0,                      // old_approach_flash_sync
    0,                      // gear_smoke

    // Fuel and situation loading
    { 0 },                  // fuel_tanks
    0,                      // stn_load_aircraft_flag
    0,                      // stn_load_dynamic_scenery_flag
    0,                      // stn_load_weather_flag
    0,                      // stn_load_window_positions_flag
    0,                      // continuous_scroll_enabled

    // Version and navigation state
    0x0600,                 // version_ident
    0,                      // gsrato
    0,                      // locdir
    0,                      // timzon
    0,                      // logol_safety
    0,                      // modcon
    0,                      // big_dot_flag
    0,                      // pntrow_save

    // Flash timers
    0,                      // second_flash
    0,                      // half_second_flash
    0,                      // approach_flash
    0,                      // half_second_timer
    0,                      // one_second_timer
    0,                      // two_second_timer
    0,                      // six_second_timer

    // Language and display settings
    0,                      // language_locale_id
    0,                      // foreign_translator
    0,                      // foreign_translator_available
    0,                      // alpha_blend
    0,                      // checklist_type
    0,                      // sky_redness
    0,                      // perspective_flag
    0,                      // g2d_flags
    0,                      // gyro_gunsight
    0,                      // gunsight_target

    // Combat realism
    { // realism
        FLIGHT_MODEL_EASY,             // FlightModel
        TRUE,                          // bUnlimitedFuel
        TRUE,                          // bUnlimitedAmmo
        FALSE,                         // bSunglare
        FALSE,                         // bGEffect
        WEAPON_EFFECTIVENESS_STRONGEST, // WeaponEffect
        FALSE,                         // bInvincible
        40,                            // uOverallRealismWeight
        TRUE                           // bIndicatedAirspeed
    },

    // Chase view and pause settings
    { 0 },                  // chase_position
    0,                      // never_pause
    TRUE                    // ui_see_self_cycl - Show the user's aircraft.
};

// GLOBAL: GLOBAL 0x20914318
__declspec(dllexport) ModuleImport ImportTable[3] = {
    { 1, 0 }, // FS6API
    { 2, 0 }, // GLOBAL
    { 0, 0 }
};

// Original: GLOBAL.DLL 0x20911020
// FUNCTION: GLOBAL 0x20911020
void ModuleInit(void)
{
}
