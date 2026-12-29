#include "flights/flight_sections.h"

// Variables in the sections of a flight file.

// GLOBAL: FLIGHT 0x2075ca90
FlightVariable g_mainVariables[] = {
    { "Title", (void*)offsetof(FlightFile, title), VARIABLE_RECORD, VARIABLE_TEXT, (void*)sizeof(((FlightFile*)0)->title) },
    { "Description", (void*)offsetof(FlightFile, description), VARIABLE_RECORD, VARIABLE_TEXT, (void*)sizeof(((FlightFile*)0)->description) },
    { "AppVersion", (void*)offsetof(FlightFile, applicationVersion), VARIABLE_RECORD, VARIABLE_CALLBACK, ConvertApplicationVersion },
    { "FlightVersion", (void*)offsetof(FlightFile, flightVersion), VARIABLE_RECORD, VARIABLE_INT },
    { 0 }
};

// GLOBAL: FLIGHT 0x2075cb08
FlightVariable g_towerVariables[] = {
    { "Latitude", (void*)offsetof(GLOBAL, tower_position.lat), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_LATITUDE_SECONDS },
    { "Longitude", (void*)offsetof(GLOBAL, tower_position.lon), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_LONGITUDE_SECONDS },
    { "Altitude", (void*)offsetof(GLOBAL, tower_position.alt), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_POSITION_FEET },
    { 0 }
};

// GLOBAL: FLIGHT 0x2075cb68
FlightVariable g_trackVariables[] = {
    { "Latitude", (void*)offsetof(GLOBAL, track_position.lat), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_LATITUDE_SECONDS },
    { "Longitude", (void*)offsetof(GLOBAL, track_position.lon), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_LONGITUDE_SECONDS },
    { "Altitude", (void*)offsetof(GLOBAL, track_position.alt), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_POSITION_FEET },
    { 0 }
};

// GLOBAL: FLIGHT 0x2075cbc8
FlightVariable g_controlVariables[] = {
    { "SpoilersHandle", (void*)offsetof(GLOBAL, spoilers_handle_pos), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
    { "LeftSpoiler", (void*)offsetof(GLOBAL, spoilers_left_pos), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
    { "RightSpoiler", (void*)offsetof(GLOBAL, spoilers_right_pos), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
    { "FlapsHandle", (void*)offsetof(GLOBAL, flaps_handle_pos), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
    { "LeftFlap", (void*)offsetof(GLOBAL, flaps_left_pos), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
    { "RightFlap", (void*)offsetof(GLOBAL, flaps_right_pos), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
    { "GearsHandle", (void*)offsetof(GLOBAL, gear_handle_pos), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
    { "Gear1", (void*)offsetof(GLOBAL, gear_pos1), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
    { "Gear2", (void*)offsetof(GLOBAL, gear_pos2), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
    { "Gear3", (void*)offsetof(GLOBAL, gear_pos3), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_PERCENT14 },
    { "YokeY", (void*)offsetof(GLOBAL, yoke_pos_y), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_PERCENT_SIGNED14 },
    { "YokeX", (void*)offsetof(GLOBAL, yoke_pos_x), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_PERCENT_SIGNED14 },
    { "Rudder", (void*)offsetof(GLOBAL, rudped_pos), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_PERCENT_SIGNED14 },
    { "ElevatorTrim", (void*)offsetof(GLOBAL, elvtrm_pos), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_PERCENT_SIGNED14 },
    { "LeftBrake", (void*)offsetof(GLOBAL, lbrake_pos), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_PERCENT15 },
    { "RightBrake", (void*)offsetof(GLOBAL, rbrake_pos), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_PERCENT15 },
    { "ParkingBrake", (void*)offsetof(GLOBAL, parking_brk_pos), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_PERCENT15 },
    { 0 }
};

// GLOBAL: FLIGHT 0x2075cd78
static VariableName g_axisIndicators[] = {
    { 0, "Off" },
    { 1, "4 Dots" },
    { 2, "Small V" },
    { 3, "Large V" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075cda0
static VariableName g_propAdvance[] = {
    { 0, "Fixed" },
    { 1, "Auto" },
    { 2, "Manual" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075cdc0
static VariableName g_complexity[] = {
    { 0, "Very Sparse" },
    { 1, "Sparse" },
    { 2, "Normal" },
    { 3, "Dense" },
    { 4, "Very Dense" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075cdf0
static VariableName g_displays[] = {
    { 0, "Off" },
    { 1, "Coordinates" },
    { 2, "FrameRate" },
    { 3, "Coordinates And FrameRate" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075ce18
FlightVariable g_optionVariables[] = {
    { "Titles", (void*)offsetof(GLOBAL, window_titles), VARIABLE_GLOBAL, VARIABLE_BOOL_SHORT },
    { "Sound", (void*)offsetof(GLOBAL, sound_master_request), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { "Pause", (void*)offsetof(GLOBAL, pause_request), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { "AxisIndicator", (void*)offsetof(GLOBAL, axis_cycl), VARIABLE_GLOBAL, VARIABLE_NAME_SHORT, g_axisIndicators },
    { "SmokeSystem", (void*)offsetof(GLOBAL, smoke_enable), VARIABLE_GLOBAL, VARIABLE_BOOL_SHORT },
    { "ATC", (void*)offsetof(GLOBAL, atc_enabled), VARIABLE_GLOBAL, VARIABLE_BOOL_SHORT },
    { "LandMe", (void*)offsetof(GLOBAL, land_me), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { "StrobeLights", (void*)offsetof(GLOBAL, strobe_lights), VARIABLE_GLOBAL, VARIABLE_BOOL_CHAR },
    { "PropAdvanceSelect", (void*)offsetof(GLOBAL, prop_adv_sel), VARIABLE_GLOBAL, VARIABLE_NAME_INT, g_propAdvance },
    { "Moonlight", (void*)offsetof(GLOBAL, moonlight_sky), VARIABLE_GLOBAL, VARIABLE_BOOL_SHORT },
    { "SimSpeed", (void*)offsetof(GLOBAL, sim_speed), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_FIXED3X2_WORD },
    { "ShowStars", (void*)offsetof(GLOBAL, show_stars), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { "ApproachLights", (void*)offsetof(GLOBAL, approach_lights), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { "SceneryComplexity", (void*)offsetof(GLOBAL, image_complexity), VARIABLE_GLOBAL, VARIABLE_NAME_INT, g_complexity },
    { "PitotHeat", (void*)offsetof(GLOBAL, pitot_heat), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { "FlightDisplay", (void*)offsetof(GLOBAL, flight_dig_gen), VARIABLE_GLOBAL, VARIABLE_NAME_INT, g_displays },
    { "SlewDisplay", (void*)offsetof(GLOBAL, slew_dig_gen), VARIABLE_GLOBAL, VARIABLE_NAME_INT, g_displays },
    { "LandingLights", (void*)offsetof(GLOBAL, landing_lights), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { 0 }
};

// GLOBAL: FLIGHT 0x2075cfe0
static VariableName g_trafficDensities[] = {
    { 0, "Very Sparse" },
    { 1, "Sparse" },
    { 2, "Normal" },
    { 3, "Dense" },
    { 4, "Very Dense" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075d010
FlightVariable g_dynamicVariables[] = {
    { "AirTraffic", (void*)offsetof(GLOBAL, dyn_air_traffic), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { "GroundTraffic", (void*)offsetof(GLOBAL, dyn_ground_traffic), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { "ServiceTraffic", (void*)offsetof(GLOBAL, dyn_service_traffic), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { "OtherTraffic", (void*)offsetof(GLOBAL, dyn_other_traffic), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { "Density", (void*)offsetof(GLOBAL, dyn_scenery_density), VARIABLE_GLOBAL, VARIABLE_NAME_INT, g_trafficDensities },
    { 0 }
};

// GLOBAL: FLIGHT 0x2075d0a0
static VariableName g_efisModes[] = {
    { 2, "VOR" },
    { 4, "ILS" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075d0b8
static VariableName g_efisTypes[] = {
    { 0, "Rectangles" },
    { 1, "Telephone Poles" },
    { 2, "Yellow Brick Road" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075d0d8
static VariableName g_efisDensities[] = {
    { 0, "Thin" },
    { 1, "Medium" },
    { 2, "Thick" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075d0f8
static VariableName g_efisRanges[] = {
    { 0, "Short" },
    { 1, "Medium" },
    { 2, "Long" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075d118
static VariableName g_efisNavAids[] = {
    { 0, "VOR 1" },
    { 1, "VOR 2" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075d130
FlightVariable g_efisVariables[] = {
    { "Active", (void*)offsetof(GLOBAL, efis_active), VARIABLE_GLOBAL, VARIABLE_BOOL_SHORT },
    { "Mode", (void*)offsetof(GLOBAL, efis_mode), VARIABLE_GLOBAL, VARIABLE_NAME_SHORT, g_efisModes },
    { "Type", (void*)offsetof(GLOBAL, efis_type), VARIABLE_GLOBAL, VARIABLE_NAME_SHORT, g_efisTypes },
    { "Density", (void*)offsetof(GLOBAL, efis_density), VARIABLE_GLOBAL, VARIABLE_NAME_SHORT, g_efisDensities },
    { "Range", (void*)offsetof(GLOBAL, efis_depth), VARIABLE_GLOBAL, VARIABLE_NAME_SHORT, g_efisRanges },
    { "NavAid", (void*)offsetof(GLOBAL, efis_navaid), VARIABLE_GLOBAL, VARIABLE_NAME_SHORT, g_efisNavAids },
    { "Altitude", (void*)offsetof(GLOBAL, efis_altit), VARIABLE_GLOBAL, VARIABLE_SHORT },
    { 0 }
};

// GLOBAL: FLIGHT 0x2075d1f0
static VariableName g_localizers[] = {
    { 0, "Auto Select" },
    { 1, "Localizer 1" },
    { 2, "Localizer 2" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075d210
FlightVariable g_avionicsVariables[] = {
    { "ADFActive", (void*)offsetof(GLOBAL, adf_freq), VARIABLE_GLOBAL, VARIABLE_CALLBACK, ConvertAdfFrequency },
    { "Comm1Active", (void*)offsetof(GLOBAL, com_freq), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_COM_FREQUENCY },
    { "Nav1Active", (void*)offsetof(GLOBAL, nav1_freq), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_NAV_FREQUENCY },
    { "Nav2Active", (void*)offsetof(GLOBAL, nav2_freq), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_NAV_FREQUENCY },
    { "Transponder", (void*)offsetof(GLOBAL, transponder_code), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_TRANSPONDER },
    { "OBS1", (void*)offsetof(GLOBAL, vor1_obi), VARIABLE_GLOBAL, VARIABLE_SHORT },
    { "OBS2", (void*)offsetof(GLOBAL, vor2_obi), VARIABLE_GLOBAL, VARIABLE_SHORT },
    { "LocalizerSelect", (void*)offsetof(GLOBAL, loc_select), VARIABLE_GLOBAL, VARIABLE_NAME_SHORT, g_localizers },
    { 0 }
};

// GLOBAL: FLIGHT 0x2075d2e8
FlightVariable g_autopilotVariables[] = {
    { "MasterSwitch", (void*)offsetof(GLOBAL, autop_master), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { "WingLeveler", (void*)offsetof(GLOBAL, wing_leveler), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { "Nav1Lock", (void*)offsetof(GLOBAL, nav1_lock), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { "HeadingLock", (void*)offsetof(GLOBAL, heading_lock), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { "HeadingValue", (void*)offsetof(GLOBAL, heading_lock_dir), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_TRUE_COURSE },
    { "AltitudeLock", (void*)offsetof(GLOBAL, altit_lock), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { "AltitudeValue", (void*)offsetof(GLOBAL, altit_lock_var), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_LENGTH_FEET },
    { "AttitudeHold", (void*)offsetof(GLOBAL, att_hold), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { "AirspeedHold", (void*)offsetof(GLOBAL, airspeed_hold), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { "AirspeedValue", (void*)offsetof(GLOBAL, airspeed_hold_var), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_DISTANCE_METERS },
    { "MachHold", (void*)offsetof(GLOBAL, mach_hold), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { "MachValue", (void*)offsetof(GLOBAL, mach_hold_var), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_SMALL_FIXED32 },
    { "VerticalSpeedHold", (void*)offsetof(GLOBAL, vertical_hold), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { "VerticalSpeedValue", (void*)offsetof(GLOBAL, vertical_hold_var), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_LENGTH_METERS },
    { "RPMHold", (void*)offsetof(GLOBAL, rpm_hold), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { "RPMValue", (void*)offsetof(GLOBAL, rpm_hold_var), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_DISTANCE_METERS },
    { "GlideslopeHold", (void*)offsetof(GLOBAL, gs_hold), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { "ApproachHold", (void*)offsetof(GLOBAL, apr_hold), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { "BackCourseHold", (void*)offsetof(GLOBAL, bc_hold), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { "YawDamper", (void*)offsetof(GLOBAL, yaw_damper), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { "ToGa", (void*)offsetof(GLOBAL, auto_takeoff_power_active), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { "AutoThrottleArm", (void*)offsetof(GLOBAL, auto_throttle_arm), VARIABLE_GLOBAL, VARIABLE_BOOL_INT },
    { 0 }
};

// GLOBAL: FLIGHT 0x2075d510
FlightVariable g_slewVariables[] = {
    { "Active", (void*)offsetof(GLOBAL, slew_active), VARIABLE_GLOBAL, VARIABLE_BOOL_SHORT },
    { "BankIncrement", (void*)offsetof(GLOBAL, slew_bank), VARIABLE_GLOBAL, VARIABLE_SHORT },
    { "HeadingIncrement", (void*)offsetof(GLOBAL, slew_heading), VARIABLE_GLOBAL, VARIABLE_SHORT },
    { "AltitudeIncrement", (void*)offsetof(GLOBAL, slew_alt), VARIABLE_GLOBAL, VARIABLE_SHORT },
    { "ForewardIncrement", (void*)offsetof(GLOBAL, slew_ahead), VARIABLE_GLOBAL, VARIABLE_SHORT },
    { "SideIncrement", (void*)offsetof(GLOBAL, slew_sideways), VARIABLE_GLOBAL, VARIABLE_SHORT },
    { "PitchIncrement", (void*)offsetof(GLOBAL, slew_pitch), VARIABLE_GLOBAL, VARIABLE_SHORT },
    { 0 }
};

// GLOBAL: FLIGHT 0x2075d5d0
FlightVariable g_realismVariables[] = {
    { "ElevatorTrim", (void*)offsetof(GLOBAL, realism_systems), VARIABLE_GLOBAL, VARIABLE_FLAG_CHAR, (void*)0x2 },
    { "GyroDrift", (void*)offsetof(GLOBAL, realism_systems), VARIABLE_GLOBAL, VARIABLE_FLAG_CHAR, (void*)0x4 },
    { "LightsBurnout", (void*)offsetof(GLOBAL, realism_systems), VARIABLE_GLOBAL, VARIABLE_FLAG_CHAR, (void*)0x8 },
    { "FastThrottleKill", (void*)offsetof(GLOBAL, realism_systems), VARIABLE_GLOBAL, VARIABLE_FLAG_CHAR, (void*)0x10 },
    { "InstrumentLights", (void*)offsetof(GLOBAL, realism_systems), VARIABLE_GLOBAL, VARIABLE_FLAG_CHAR, (void*)0x20 },
    { "BarometricDrift", (void*)offsetof(GLOBAL, realism_systems), VARIABLE_GLOBAL, VARIABLE_FLAG_CHAR, (void*)0x40 },
    { "AirframeStress", (void*)offsetof(GLOBAL, real_airframe), VARIABLE_GLOBAL, VARIABLE_BOOL_SHORT },
    { "TankSelection", (void*)offsetof(GLOBAL, real_tank_sel), VARIABLE_GLOBAL, VARIABLE_BOOL_SHORT },
    { "EnginesFlameout", (void*)offsetof(GLOBAL, real_flameout), VARIABLE_GLOBAL, VARIABLE_BOOL_SHORT },
    { "MagnetosEnabled", (void*)offsetof(GLOBAL, real_magnetos), VARIABLE_GLOBAL, VARIABLE_BOOL_SHORT },
    { "ReliabilityLevel", (void*)offsetof(GLOBAL, reliability_sense), VARIABLE_GLOBAL, VARIABLE_SHORT },
    { 0 }
};

// GLOBAL: FLIGHT 0x2075d6f0
static VariableName g_crashDetections[] = {
    { 0, "Off" },
    { 1, "Detect" },
    { 2, "Analysis" },
    { -1, NULL }
};

// GLOBAL: FLIGHT 0x2075d710
FlightVariable g_crashVariables[] = {
    { "CrashDetection", (void*)offsetof(GLOBAL, crash_cycl), VARIABLE_GLOBAL, VARIABLE_NAME_CHAR, g_crashDetections },
    { "AircraftDamage", (void*)offsetof(GLOBAL, crash_aircraft_damage), VARIABLE_GLOBAL, VARIABLE_BOOL_SHORT },
    { "OffRunway", (void*)offsetof(GLOBAL, crash_off_runway), VARIABLE_GLOBAL, VARIABLE_BOOL_SHORT },
    { "WithOthers", (void*)offsetof(GLOBAL, crash_with_other), VARIABLE_GLOBAL, VARIABLE_BOOL_SHORT },
    { 0 }
};

// GLOBAL: FLIGHT 0x2075d788
FlightVariable g_planeVariables[] = {
    { "Aircraft", g_aircraftTitle, VARIABLE_DIRECT, VARIABLE_TEXT, (void*)sizeof(g_aircraftTitle) },
    { "Latitude", (void*)offsetof(GLOBAL, plane0time.lat), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_LATITUDE_SECONDS },
    { "Longitude", (void*)offsetof(GLOBAL, plane0time.lon), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_LONGITUDE_SECONDS },
    { "Altitude", (void*)offsetof(GLOBAL, plane0time.alt), VARIABLE_GLOBAL, VARIABLE_NUMBER, (void*)NUMBER_POSITION_FEET },
    { "Pitch", &g_pitch, VARIABLE_DIRECT, VARIABLE_DOUBLE },
    { "Bank", &g_bank, VARIABLE_DIRECT, VARIABLE_DOUBLE },
    { "Heading", &g_heading, VARIABLE_DIRECT, VARIABLE_DOUBLE },
    { 0 }
};
