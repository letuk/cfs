#include "module/functions.h"
#include "display/hardware_dialog.h"

// The PREFS section of the configuration file holds the user settings kept in
// GLOBAL. Settings smaller than an int go through the helpers below.
static void LoadPreferenceWord(char* section, char* name, unsigned short* value);
static void LoadPreferenceByte(char* section, char* name, unsigned char* value);
static void SavePreferenceWord(char* section, char* name, unsigned short value);
static void SavePreferenceByte(char* section, char* name, unsigned char value);

// Original: MAIN.DLL 0x2093c0a0
// FUNCTION: MAIN 0x2093c0a0
int LoadPreferences(void)
{
    ImportTable.api.link->configuration_int_get("PREFS", "ADF_500_HZ", (unsigned long*)&ImportTable.global.state->adf_500_hz);
    ImportTable.api.link->configuration_int_get("PREFS", "ADVANCED_WEATHER", (unsigned long*)&ImportTable.global.state->advanced_weather_flag);
    LoadPreferenceWord("PREFS", "AIRCRAFT_TEXTURE", &ImportTable.global.state->aircraft_texture);
    LoadPreferenceWord("PREFS", "AIRCRAFT_SHADOWS", &ImportTable.global.state->aircraft_shadows);
    ImportTable.api.link->configuration_int_get("PREFS", "ASLAT", (unsigned long*)&ImportTable.global.state->hemisphere_NS);
    ImportTable.api.link->configuration_int_get("PREFS", "ASLON", (unsigned long*)&ImportTable.global.state->hemisphere_EW);
    LoadPreferenceWord("PREFS", "CLOUD_THICKNESS", &ImportTable.global.state->cloud_thickness);
    LoadPreferenceWord("PREFS", "CLOUD_WHISPING", &ImportTable.global.state->cloud_whisping);
    LoadPreferenceWord("PREFS", "COM_RATE", &ImportTable.global.state->com_text_rate);
    ImportTable.api.link->configuration_int_get("PREFS", "DEMO", (unsigned long*)&ImportTable.global.state->demo_check);
    ImportTable.api.link->configuration_int_get("PREFS", "FULL_SCREEN", (unsigned long*)&ImportTable.global.state->fulltower_force);
    ImportTable.api.link->configuration_int_get("PREFS", "FULL_640", (unsigned long*)&ImportTable.global.state->fullscreen_flag);
    ImportTable.api.link->configuration_int_get("PREFS", "GRADIENT_HORIZON", (unsigned long*)&ImportTable.global.state->gradient_horizon);
    LoadPreferenceWord("PREFS", "GROUND_SHADOWS", &ImportTable.global.state->ground_shadows);
    LoadPreferenceWord("PREFS", "GUGSPD", &ImportTable.global.state->gauge_update);
    ImportTable.api.link->configuration_int_get("PREFS", "HAZE_FLAG", (unsigned long*)&ImportTable.global.state->haze_flag);
    LoadPreferenceWord("PREFS", "IMAGE_QUALITY", &ImportTable.global.state->image_quality);
    LoadPreferenceWord("PREFS", "IMAGE_SMOOTHING", &ImportTable.global.state->image_smoothing);
    LoadPreferenceWord("PREFS", "INDASPD", &ImportTable.global.state->indicated_aspd);
    LoadPreferenceWord("PREFS", "KBDAIL", &ImportTable.global.state->kbd_sensail);
    LoadPreferenceWord("PREFS", "KBDELEV", &ImportTable.global.state->kbd_senselev);
    LoadPreferenceWord("PREFS", "KBDRUD", &ImportTable.global.state->kbd_sensrud);
    ImportTable.api.link->configuration_int_get("PREFS", "LOADDYNSCN", (unsigned long*)&ImportTable.global.state->stn_load_dynamic_scenery_flag);
    ImportTable.api.link->configuration_int_get("PREFS", "LOADSIM", (unsigned long*)&ImportTable.global.state->stn_load_aircraft_flag);
    ImportTable.api.link->configuration_int_get("PREFS", "LOADWEATHER", (unsigned long*)&ImportTable.global.state->stn_load_weather_flag);
    ImportTable.api.link->configuration_int_get("PREFS", "LOADWINDOW", (unsigned long*)&ImportTable.global.state->stn_load_window_positions_flag);
    ImportTable.api.link->configuration_string_get("PREFS", "LOG_FILE", ImportTable.global.state->logbook_filename,
        sizeof(ImportTable.global.state->logbook_filename));
    ImportTable.api.link->configuration_int_get("PREFS", "LOG_TIME", (unsigned long*)&ImportTable.global.state->logflag);
    ImportTable.api.link->configuration_int_get("PREFS", "LOW_RES_RENDERING", (unsigned long*)&ImportTable.global.state->lo_res_render);
    LoadPreferenceWord("PREFS", "MAP_GROUND_TEXTURE", &ImportTable.global.state->map_ground_textures);
    LoadPreferenceWord("PREFS", "MAP_ORIENTATION", &ImportTable.global.state->map_orientation);
    ImportTable.api.link->configuration_int_get("PREFS", "LINEAR_CONTROLS", &ImportTable.global.state->linear_controls);
    ImportTable.api.link->configuration_int_get("PREFS", "LINEAR_CONTROLS_SCALE", &ImportTable.global.state->linear_controls_scale);
    LoadPreferenceWord("PREFS", "MEASURE", &ImportTable.global.state->units_of_measure);
    LoadPreferenceWord("PREFS", "MOU_AIL", &ImportTable.global.state->mouse_as_yoke_sens_x);
    LoadPreferenceWord("PREFS", "MOU_ELEV", &ImportTable.global.state->mouse_as_yoke_sens_y);
    LoadPreferenceWord("PREFS", "MOU_NUL", &ImportTable.global.state->mouse_as_yoke_null);
    ImportTable.api.link->configuration_int_get("PREFS", "PAUSE_ON_LOST_FOCUS", (unsigned long*)&ImportTable.global.state->pause_on_lost_focus);
    ImportTable.api.link->configuration_int_get("PREFS", "PANEL_MASKING_OFF", (unsigned long*)&ImportTable.global.state->no_panel_masking);
    ImportTable.api.link->configuration_int_get("PREFS", "PANEL_STRETCHING_OFF", (unsigned long*)&ImportTable.global.state->no_panel_stretching);
    ImportTable.api.link->configuration_int_get("PREFS", "PERFORMANCE_MODE", (unsigned long*)&ImportTable.global.state->perf_mode);
    LoadPreferenceWord("PREFS", "PROPELLER_VISIBLE", &ImportTable.global.state->propeller_visible);
    ImportTable.api.link->configuration_int_get("PREFS", "QUICKTIPS_OFF", (unsigned long*)&ImportTable.global.state->no_quicktips);
    ImportTable.api.link->configuration_int_get("PREFS", "RADIOS_25_KHZ", (unsigned long*)&ImportTable.global.state->radios_25_khz);
    LoadPreferenceWord("PREFS", "SEE_SELF", &ImportTable.global.state->ui_see_self_cycl);
    ImportTable.api.link->configuration_string_get("PREFS", "SITUATION", ImportTable.global.state->startup_mode,
        sizeof(ImportTable.global.state->startup_mode));
    ImportTable.api.link->configuration_int_get("PREFS", "SKY_TYPE", (unsigned long*)&ImportTable.global.state->sky_textured);
    LoadPreferenceWord("PREFS", "SMOOTH_VIEW", &ImportTable.global.state->smooth_view_trans);
    ImportTable.api.link->configuration_int_get("PREFS", "SOUND", (unsigned long*)&ImportTable.global.state->sound_check);
    ImportTable.api.link->configuration_int_get("PREFS", "SPLASH_SCREEN_OFF", (unsigned long*)&ImportTable.global.state->no_splash_screen);
    ImportTable.api.link->configuration_int_get("PREFS", "PROMPT_ON_EXIT", (unsigned long*)&ImportTable.global.state->ask_on_exit);
    ImportTable.api.link->configuration_string_get("PREFS", "STARTUP_DEMO", ImportTable.global.state->startup_demo,
        sizeof(ImportTable.global.state->startup_demo));
    LoadPreferenceWord("PREFS", "SYSCLOCK", &ImportTable.global.state->sysclock_check);
    LoadPreferenceWord("PREFS", "TEXTURE_BLDG", &ImportTable.global.state->building_texture);
    LoadPreferenceWord("PREFS", "TEXTURE_GND", &ImportTable.global.state->ground_texture);
    LoadPreferenceWord("PREFS", "TEXTURE_WATER", &ImportTable.global.state->water_texture);
    ImportTable.api.link->configuration_int_get("PREFS", "TEXT_SCROLL", (unsigned long*)&ImportTable.global.state->continuous_scroll_enabled);
    ImportTable.api.link->configuration_int_get("PREFS", "WEATHER", (unsigned long*)&ImportTable.global.state->weather_check);
    LoadPreferenceByte("PREFS", "NORTH_SEASONAL_LAT", &ImportTable.global.state->north_seasonal_lat);
    LoadPreferenceByte("PREFS", "SOUTH_SEASONAL_LAT", &ImportTable.global.state->south_seasonal_lat);
    ImportTable.api.link->configuration_int_get("PREFS", "FOREIGN_TRANSLATOR", (unsigned long*)&ImportTable.global.state->foreign_translator);
    ImportTable.api.link->configuration_int_get("PREFS", "AUTO_RUDDER", (unsigned long*)&ImportTable.global.state->auto_coord);
    ImportTable.api.link->configuration_int_get("PREFS", "ImageComplexity", (unsigned long*)&ImportTable.global.state->image_complexity);
    ImportTable.api.link->configuration_int_get("PREFS", "FLIGHT_MODEL", (unsigned long*)&ImportTable.global.state->realism.FlightModel);
    ImportTable.api.link->configuration_int_get("PREFS", "UNLIMITED_FUEL", (unsigned long*)&ImportTable.global.state->realism.bUnlimitedFuel);
    ImportTable.api.link->configuration_int_get("PREFS", "UNLIMITED_AMMO", (unsigned long*)&ImportTable.global.state->realism.bUnlimitedAmmo);
    ImportTable.api.link->configuration_int_get("PREFS", "SUNGLARE", (unsigned long*)&ImportTable.global.state->realism.bSunglare);
    ImportTable.api.link->configuration_int_get("PREFS", "GEFFECTS", (unsigned long*)&ImportTable.global.state->realism.bGEffect);
    ImportTable.api.link->configuration_int_get("PREFS", "WEAPON_EFFECT", (unsigned long*)&ImportTable.global.state->realism.WeaponEffect);
    ImportTable.api.link->configuration_int_get("PREFS", "INVINCIBLE", (unsigned long*)&ImportTable.global.state->realism.bInvincible);
    ImportTable.api.link->configuration_int_get("PREFS", "AIRSPEED", (unsigned long*)&ImportTable.global.state->realism.bIndicatedAirspeed);
    LoadPreferenceWord("PREFS", "REAL_MIXTURE", &ImportTable.global.state->real_mixture);
    LoadPreferenceWord("PREFS", "REALISM_SENSE", &ImportTable.global.state->realism_sense);
    LoadPreferenceWord("PREFS", "REAL_ENG_STOP", &ImportTable.global.state->real_eng_stop);
    ImportTable.api.link->configuration_int_get("PREFS", "OVERALL_REALISM", (unsigned long*)&ImportTable.global.state->realism.uOverallRealismWeight);
    ApplyPerformanceMode(ImportTable.global.state->perf_mode);
    ImportTable.api.link->mouse_sense_help_set(ImportTable.global.state->no_quicktips == 0);
    return 0;
}

// Original: MAIN.DLL 0x2093ca10
// FUNCTION: MAIN 0x2093ca10
static void LoadPreferenceWord(char* section, char* name, unsigned short* value)
{
    unsigned long number = *value;
    if (ImportTable.api.link->configuration_int_get(section, name, &number) == 0)
        *value = (unsigned short)number;
}

// Original: MAIN.DLL 0x2093ca50
// FUNCTION: MAIN 0x2093ca50
static void LoadPreferenceByte(char* section, char* name, unsigned char* value)
{
    unsigned long number = *value;
    if (ImportTable.api.link->configuration_int_get(section, name, &number) == 0)
        *value = (unsigned char)number;
}

// Original: MAIN.DLL 0x2093ca90
// FUNCTION: MAIN 0x2093ca90
int SavePreferences(void)
{
    ImportTable.api.link->configuration_int_set("PREFS", "ADF_500_HZ", ImportTable.global.state->adf_500_hz);
    ImportTable.api.link->configuration_int_set("PREFS", "ADVANCED_WEATHER", ImportTable.global.state->advanced_weather_flag);
    SavePreferenceWord("PREFS", "AIRCRAFT_TEXTURE", ImportTable.global.state->aircraft_texture);
    SavePreferenceWord("PREFS", "AIRCRAFT_SHADOWS", ImportTable.global.state->aircraft_shadows);
    ImportTable.api.link->configuration_int_set("PREFS", "ASLAT", ImportTable.global.state->hemisphere_NS);
    ImportTable.api.link->configuration_int_set("PREFS", "ASLON", ImportTable.global.state->hemisphere_EW);
    SavePreferenceWord("PREFS", "CLOUD_THICKNESS", ImportTable.global.state->cloud_thickness);
    SavePreferenceWord("PREFS", "CLOUD_WHISPING", ImportTable.global.state->cloud_whisping);
    SavePreferenceWord("PREFS", "COM_RATE", ImportTable.global.state->com_text_rate);
    ImportTable.api.link->configuration_int_set("PREFS", "DEMO", ImportTable.global.state->demo_check);
    ImportTable.api.link->configuration_int_set("PREFS", "FULL_SCREEN", ImportTable.global.state->fulltower_force);
    ImportTable.api.link->configuration_int_set("PREFS", "FULL_640", ImportTable.global.state->fullscreen_flag);
    ImportTable.api.link->configuration_int_set("PREFS", "GRADIENT_HORIZON", ImportTable.global.state->gradient_horizon);
    SavePreferenceWord("PREFS", "GROUND_SHADOWS", ImportTable.global.state->ground_shadows);
    SavePreferenceWord("PREFS", "GUGSPD", ImportTable.global.state->gauge_update);
    ImportTable.api.link->configuration_int_set("PREFS", "HAZE_FLAG", ImportTable.global.state->haze_flag);
    SavePreferenceWord("PREFS", "IMAGE_QUALITY", ImportTable.global.state->image_quality);
    SavePreferenceWord("PREFS", "IMAGE_SMOOTHING", ImportTable.global.state->image_smoothing);
    SavePreferenceWord("PREFS", "KBDAIL", ImportTable.global.state->kbd_sensail);
    SavePreferenceWord("PREFS", "KBDELEV", ImportTable.global.state->kbd_senselev);
    SavePreferenceWord("PREFS", "KBDRUD", ImportTable.global.state->kbd_sensrud);
    ImportTable.api.link->configuration_int_set("PREFS", "LOADDYNSCN", ImportTable.global.state->stn_load_dynamic_scenery_flag);
    ImportTable.api.link->configuration_int_set("PREFS", "LOADSIM", ImportTable.global.state->stn_load_aircraft_flag);
    ImportTable.api.link->configuration_int_set("PREFS", "LOADWEATHER", ImportTable.global.state->stn_load_weather_flag);
    ImportTable.api.link->configuration_int_set("PREFS", "LOADWINDOW", ImportTable.global.state->stn_load_window_positions_flag);
    ImportTable.api.link->configuration_string_set("PREFS", "LOG_FILE", ImportTable.global.state->logbook_filename);
    ImportTable.api.link->configuration_int_set("PREFS", "LOG_TIME", ImportTable.global.state->logflag);
    ImportTable.api.link->configuration_int_set("PREFS", "LOW_RES_RENDERING", ImportTable.global.state->lo_res_render);
    SavePreferenceWord("PREFS", "MAP_GROUND_TEXTURE", ImportTable.global.state->map_ground_textures);
    SavePreferenceWord("PREFS", "MAP_ORIENTATION", ImportTable.global.state->map_orientation);
    ImportTable.api.link->configuration_int_set("PREFS", "LINEAR_CONTROLS", ImportTable.global.state->linear_controls);
    SavePreferenceWord("PREFS", "MEASURE", ImportTable.global.state->units_of_measure);
    SavePreferenceWord("PREFS", "MOU_AIL", ImportTable.global.state->mouse_as_yoke_sens_x);
    SavePreferenceWord("PREFS", "MOU_ELEV", ImportTable.global.state->mouse_as_yoke_sens_y);
    SavePreferenceWord("PREFS", "MOU_NUL", ImportTable.global.state->mouse_as_yoke_null);
    ImportTable.api.link->configuration_int_set("PREFS", "PAUSE_ON_LOST_FOCUS", ImportTable.global.state->pause_on_lost_focus);
    ImportTable.api.link->configuration_int_set("PREFS", "PANEL_MASKING_OFF", ImportTable.global.state->no_panel_masking);
    ImportTable.api.link->configuration_int_set("PREFS", "PANEL_STRETCHING_OFF", ImportTable.global.state->no_panel_stretching);
    ImportTable.api.link->configuration_int_set("PREFS", "PERFORMANCE_MODE", ImportTable.global.state->perf_mode);
    SavePreferenceWord("PREFS", "PROPELLER_VISIBLE", ImportTable.global.state->propeller_visible);
    ImportTable.api.link->configuration_int_set("PREFS", "QUICKTIPS_OFF", ImportTable.global.state->no_quicktips);
    ImportTable.api.link->configuration_int_set("PREFS", "RADIOS_25_KHZ", ImportTable.global.state->radios_25_khz);
    SavePreferenceWord("PREFS", "SEE_SELF", ImportTable.global.state->ui_see_self_cycl);
    ImportTable.api.link->configuration_string_set("PREFS", "SITUATION", ImportTable.global.state->startup_mode);
    ImportTable.api.link->configuration_int_set("PREFS", "SKY_TYPE", ImportTable.global.state->sky_textured);
    SavePreferenceWord("PREFS", "SMOOTH_VIEW", ImportTable.global.state->smooth_view_trans);
    ImportTable.api.link->configuration_int_set("PREFS", "SOUND", ImportTable.global.state->sound_check);
    ImportTable.api.link->configuration_int_set("PREFS", "SPLASH_SCREEN_OFF", ImportTable.global.state->no_splash_screen);
    ImportTable.api.link->configuration_int_set("PREFS", "PROMPT_ON_EXIT", ImportTable.global.state->ask_on_exit);
    ImportTable.api.link->configuration_string_set("PREFS", "STARTUP_DEMO", ImportTable.global.state->startup_demo);
    SavePreferenceWord("PREFS", "SYSCLOCK", ImportTable.global.state->sysclock_check);
    SavePreferenceWord("PREFS", "TEXTURE_BLDG", ImportTable.global.state->building_texture);
    SavePreferenceWord("PREFS", "TEXTURE_GND", ImportTable.global.state->ground_texture);
    SavePreferenceWord("PREFS", "TEXTURE_WATER", ImportTable.global.state->water_texture);
    ImportTable.api.link->configuration_int_set("PREFS", "TEXT_SCROLL", ImportTable.global.state->continuous_scroll_enabled);
    ImportTable.api.link->configuration_int_set("PREFS", "WEATHER", ImportTable.global.state->weather_check);
    SavePreferenceByte("PREFS", "NORTH_SEASONAL_LAT", ImportTable.global.state->north_seasonal_lat);
    SavePreferenceByte("PREFS", "SOUTH_SEASONAL_LAT", ImportTable.global.state->south_seasonal_lat);
    ImportTable.api.link->configuration_int_set("PREFS", "FOREIGN_TRANSLATOR", ImportTable.global.state->foreign_translator);
    ImportTable.api.link->configuration_int_set("PREFS", "AUTO_RUDDER", ImportTable.global.state->auto_coord);
    ImportTable.api.link->configuration_int_set("PREFS", "ImageComplexity", ImportTable.global.state->image_complexity);
    SavePreferenceWord("PREFS", "INDASPD", ImportTable.global.state->indicated_aspd);
    ImportTable.api.link->configuration_int_set("PREFS", "FLIGHT_MODEL", ImportTable.global.state->realism.FlightModel);
    ImportTable.api.link->configuration_int_set("PREFS", "UNLIMITED_FUEL", ImportTable.global.state->realism.bUnlimitedFuel);
    ImportTable.api.link->configuration_int_set("PREFS", "UNLIMITED_AMMO", ImportTable.global.state->realism.bUnlimitedAmmo);
    ImportTable.api.link->configuration_int_set("PREFS", "SUNGLARE", ImportTable.global.state->realism.bSunglare);
    ImportTable.api.link->configuration_int_set("PREFS", "GEFFECTS", ImportTable.global.state->realism.bGEffect);
    ImportTable.api.link->configuration_int_set("PREFS", "WEAPON_EFFECT", ImportTable.global.state->realism.WeaponEffect);
    ImportTable.api.link->configuration_int_set("PREFS", "INVINCIBLE", ImportTable.global.state->realism.bInvincible);
    ImportTable.api.link->configuration_int_set("PREFS", "AIRSPEED", ImportTable.global.state->realism.bIndicatedAirspeed);
    SavePreferenceWord("PREFS", "REAL_MIXTURE", ImportTable.global.state->real_mixture);
    SavePreferenceWord("PREFS", "REALISM_SENSE", ImportTable.global.state->realism_sense);
    SavePreferenceWord("PREFS", "REAL_ENG_STOP", ImportTable.global.state->real_eng_stop);
    ImportTable.api.link->configuration_int_set("PREFS", "OVERALL_REALISM", ImportTable.global.state->realism.uOverallRealismWeight);
    return 0;
}

// Writes the default settings for a performance mode. The values reach GLOBAL
// with the next LoadPreferences, except the mode itself.
// Original: MAIN.DLL 0x2093d3d0
// FUNCTION: MAIN 0x2093d3d0
int ResetPreferences(int mode)
{
    HARDWARE_SETTINGS settings;

    if (ImportTable.global.state)
        ImportTable.global.state->perf_mode = mode;
    ImportTable.api.link->configuration_int_set("PREFS", "ADF_500_HZ", 0);
    ImportTable.api.link->configuration_int_set("PREFS", "ADVANCED_WEATHER", 0);
    ImportTable.api.link->configuration_int_set("PREFS", "ASLAT", 2);
    ImportTable.api.link->configuration_int_set("PREFS", "ASLON", 1);
    ImportTable.api.link->configuration_int_set("PREFS", "COM_RATE", 7);
    ImportTable.api.link->configuration_int_set("PREFS", "DEMO", 0);
    ImportTable.api.link->configuration_int_set("PREFS", "FULL_SCREEN", 2);
    ImportTable.api.link->configuration_int_set("PREFS", "FULL_640", 1);
    ImportTable.api.link->configuration_int_set("PREFS", "HAZE_FLAG", 0);
    ImportTable.api.link->configuration_int_set("PREFS", "HEAR_COCKPIT", 1);
    ImportTable.api.link->configuration_int_set("PREFS", "HEAR_ENGINE", 1);
    ImportTable.api.link->configuration_int_set("PREFS", "HEAR_NAVIGATION", 1);
    ImportTable.api.link->configuration_int_set("PREFS", "INDASPD", 0);
    ImportTable.api.link->configuration_int_set("PREFS", "KBDAIL", 64);
    ImportTable.api.link->configuration_int_set("PREFS", "KBDELEV", 64);
    ImportTable.api.link->configuration_int_set("PREFS", "KBDRUD", 64);
    ImportTable.api.link->configuration_int_set("PREFS", "LOADDYNSCN", 1);
    ImportTable.api.link->configuration_int_set("PREFS", "LOADSIM", 1);
    ImportTable.api.link->configuration_int_set("PREFS", "LOADWEATHER", 1);
    ImportTable.api.link->configuration_int_set("PREFS", "LOADWINDOW", 1);
    ImportTable.api.link->configuration_int_set("PREFS", "LOG_TIME", 0);
    ImportTable.api.link->configuration_int_set("PREFS", "MAP_ORIENTATION", 2);
    ImportTable.api.link->configuration_int_set("PREFS", "LINEAR_CONTROLS", 0);
    ImportTable.api.link->configuration_int_set("PREFS", "MEASURE", 0);
    ImportTable.api.link->configuration_int_set("PREFS", "MOU_AIL", 25);
    ImportTable.api.link->configuration_int_set("PREFS", "MOU_ELEV", 35);
    ImportTable.api.link->configuration_int_set("PREFS", "MOU_NUL", 64);
    ImportTable.api.link->configuration_int_set("PREFS", "PAUSE_ON_LOST_FOCUS", 1);
    ImportTable.api.link->configuration_int_set("PREFS", "QUICKTIPS_OFF", 0);
    ImportTable.api.link->configuration_int_set("PREFS", "RADIOS_25_KHZ", 0);
    ImportTable.api.link->configuration_int_set("PREFS", "SMOOTH_VIEW", 1);
    ImportTable.api.link->configuration_int_set("PREFS", "SOUND", 1);
    ImportTable.api.link->configuration_int_set("PREFS", "SPLASH_SCREEN_OFF", 0);
    ImportTable.api.link->configuration_int_set("PREFS", "PROMPT_ON_EXIT", 1);
    ImportTable.api.link->configuration_int_set("PREFS", "SYSCLOCK", 1);
    ImportTable.api.link->configuration_int_set("PREFS", "WEATHER", 0);
    ImportTable.api.link->configuration_int_set("PREFS", "NORTH_SEASONAL_LAT", 32);
    ImportTable.api.link->configuration_int_set("PREFS", "SOUTH_SEASONAL_LAT", 32);
    ImportTable.api.link->configuration_int_set("PREFS", "FOREIGN_TRANSLATOR", 0);
    ImportTable.api.link->configuration_int_set("PREFS", "PERFORMANCE_MODE", mode);
    ImportTable.api.link->configuration_int_set("PREFS", "DEF_PERF_MODE", mode);
    if (mode <= 3) {
        ImportTable.api.link->configuration_int_set("PREFS", "GUGSPD", 0);
        ImportTable.api.link->configuration_int_set("PREFS", "MAP_GROUND_TEXTURE", 0);
        ImportTable.api.link->configuration_int_set("PREFS", "PANEL_MASKING_OFF", 1);
        ImportTable.api.link->configuration_int_set("PREFS", "PANEL_STRETCHING_OFF", 1);
        ImportTable.api.link->configuration_int_set("PREFS", "TEXT_SCROLL", 0);
    } else {
        ImportTable.api.link->configuration_int_set("PREFS", "GUGSPD", 2);
        ImportTable.api.link->configuration_int_set("PREFS", "MAP_GROUND_TEXTURE", 1);
        ImportTable.api.link->configuration_int_set("PREFS", "PANEL_MASKING_OFF", 0);
        ImportTable.api.link->configuration_int_set("PREFS", "PANEL_STRETCHING_OFF", 0);
        ImportTable.api.link->configuration_int_set("PREFS", "TEXT_SCROLL", 1);
    }
    ImportTable.api.link->hardware_settings(HARDWARE_SETTINGS_LOAD_DEFAULTS, &settings, sizeof(settings));
    ImportTable.api.link->hardware_settings(HARDWARE_SETTINGS_SAVE, &settings, sizeof(settings));
    switch (mode) {
    case 1:
    case 2:
    case 3:
        ImportTable.api.link->configuration_int_set("PREFS", "ImageComplexity", 0);
        break;
    case 4:
    case 5:
        ImportTable.api.link->configuration_int_set("PREFS", "ImageComplexity", 2);
        break;
    case 6:
        ImportTable.api.link->configuration_int_set("PREFS", "ImageComplexity", 3);
        break;
    }
    ImportTable.api.link->configuration_string_set("AIRtoCONTAINER", "SIM1", "Cessna Skylane 182R RG");
    ImportTable.api.link->configuration_string_set("AIRtoCONTAINER", "SIM2", "Learjet 45");
    ImportTable.api.link->configuration_string_set("AIRtoCONTAINER", "SIM3", "Schweizer 2-32 Sailplane");
    ImportTable.api.link->configuration_string_set("AIRtoCONTAINER", "SIM4", "Sopwith Camel");
    ImportTable.api.link->configuration_string_set("AIRtoCONTAINER", "SIM5", "Extra 300S");
    ImportTable.api.link->configuration_string_set("AIRtoCONTAINER", "SIM6", "Boeing 737-400");
    ImportTable.api.link->configuration_int_set("APL", "CACHE_WAV_FILES", 1);
    ImportTable.api.link->configuration_int_set("APL", "CACHE_WAV_FILES", 1);
    ImportTable.api.link->configuration_int_set("APL", "CACHE_WAV_FILES", 1);
    ImportTable.api.link->configuration_int_set("APL", "CACHE_WAV_FILES", 1);
    ImportTable.api.link->configuration_int_set("PREFS", "AUTO_RUDDER", 1);
    ImportTable.api.link->configuration_int_set("PREFS", "REAL_MIXTURE", 0);
    return 0;
}

// Original: MAIN.DLL 0x2093da90
// FUNCTION: MAIN 0x2093da90
static void SavePreferenceWord(char* section, char* name, unsigned short value)
{
    ImportTable.api.link->configuration_int_set(section, name, value);
}

// Original: MAIN.DLL 0x2093dac0
// FUNCTION: MAIN 0x2093dac0
static void SavePreferenceByte(char* section, char* name, unsigned char value)
{
    ImportTable.api.link->configuration_int_set(section, name, value);
}
