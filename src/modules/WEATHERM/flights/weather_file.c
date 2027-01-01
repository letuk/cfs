#include "flights/weather_file.h"
#include "module/imports.h"

#include <stddef.h>

// Notifications of CHAIN_NOTIFICATION understood by this module.
#define NOTIFY_FLIGHT_LOAD 0x25
#define NOTIFY_FLIGHT_SAVE 0x26

// VariableFormat::VARIABLE_NAME tables. The first entry supplies the default
// of ConvertName, the terminator has a null name.
// GLOBAL: WEATHERM 0x20ac51d8
VariableName g_cloudCoverages[] = {
    { 0, "Haze Only" },
    { 1, "Few 1/8" },
    { 2, "Few 2/8" },
    { 3, "Scattered 3/8" },
    { 4, "Scattered 4/8" },
    { 5, "Broken 5/8" },
    { 6, "Broken 6/8" },
    { 7, "Broken 7/8" },
    { 8, "Overcast" },
    { -1, NULL }
};

// GLOBAL: WEATHERM 0x20ac5228
VariableName g_thunderCoverages[] = {
    { 0, "Widely Scattered" },
    { 1, "Scattered" },
    { 2, "Dense" },
    { -1, NULL }
};

// GLOBAL: WEATHERM 0x20ac5248
VariableName g_cloudTypes[] = {
    { 0, "User Defined" },
    { 1, "Cirrus" },
    { 2, "Cirrostratus" },
    { 3, "Cirrocumulus" },
    { 4, "Altostratus" },
    { 5, "Altocumulus" },
    { 6, "Stratocumulus" },
    { 7, "Nimbostratus" },
    { 8, "Stratus" },
    { 9, "Cumulus" },
    { 10, "Cumulonimbus" },
    { -1, NULL }
};

// The variables of the Weather.Global section that are not part of the
// weather structures.
// GLOBAL: WEATHERM 0x20ac52a8
FlightVariable g_globalVariables[] = {
    { "AutoClouds", offsetof(GLOBAL, global_auto_clouds), VARIABLE_GLOBAL, VARIABLE_BOOL_CHAR },
    { "AutoWinds", offsetof(GLOBAL, global_auto_winds), VARIABLE_GLOBAL, VARIABLE_BOOL_CHAR },
    { "AutoFronts", offsetof(GLOBAL, global_auto_fronts), VARIABLE_GLOBAL, VARIABLE_BOOL_CHAR },
    { "AutoTurb", offsetof(GLOBAL, global_auto_turb), VARIABLE_GLOBAL, VARIABLE_BOOL_CHAR },
    { "TemperatureVariance", offsetof(GLOBAL, tmpvar), VARIABLE_GLOBAL, VARIABLE_SHORT },
    { "CloudDeviation", offsetof(GLOBAL, cloud_dev_fract), VARIABLE_GLOBAL, VARIABLE_SHORT },
    { 0 }
};

// The local weather front of Weather.Local1 and Weather.Local2.
// GLOBAL: WEATHERM 0x20ac5350
FlightVariable g_areaVariables[] = {
    { "Active", offsetof(LOCAL_AREA_DESCRIPT, local_active), VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
    { "BeginLatitude", offsetof(LOCAL_AREA_DESCRIPT, local_begin_lat), VARIABLE_RECORD, VARIABLE_NUMBER, NUMBER_LATITUDE_SECONDS },
    { "BeginLongitude", offsetof(LOCAL_AREA_DESCRIPT, local_begin_lon), VARIABLE_RECORD, VARIABLE_NUMBER, NUMBER_LONGITUDE_SECONDS },
    { "EndLatitude", offsetof(LOCAL_AREA_DESCRIPT, local_end_lat), VARIABLE_RECORD, VARIABLE_NUMBER, NUMBER_LATITUDE_SECONDS },
    { "EndLongitude", offsetof(LOCAL_AREA_DESCRIPT, local_end_lon), VARIABLE_RECORD, VARIABLE_NUMBER, NUMBER_LONGITUDE_SECONDS },
    { "Width", offsetof(LOCAL_AREA_DESCRIPT, local_width), VARIABLE_RECORD, VARIABLE_NUMBER, NUMBER_NAUTICAL_MILES },
    { "Transition", offsetof(LOCAL_AREA_DESCRIPT, local_transition), VARIABLE_RECORD, VARIABLE_NUMBER, NUMBER_NAUTICAL_MILES },
    { "Course", offsetof(LOCAL_AREA_DESCRIPT, local_course), VARIABLE_RECORD, VARIABLE_NUMBER, NUMBER_TRUE_HEADING },
    { "Speed", offsetof(LOCAL_AREA_DESCRIPT, local_speed), VARIABLE_RECORD, VARIABLE_SHORT },
    { "AutoClouds", offsetof(LOCAL_AREA_DESCRIPT, local_auto_clouds), VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
    { "AutoWinds", offsetof(LOCAL_AREA_DESCRIPT, local_auto_winds), VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
    { "AutoFronts", offsetof(LOCAL_AREA_DESCRIPT, local_auto_fronts), VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
    { "AutoTurb", offsetof(LOCAL_AREA_DESCRIPT, local_auto_turb), VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
    { "CenterLatitude", offsetof(LOCAL_AREA_DESCRIPT, local_center_lat), VARIABLE_RECORD, VARIABLE_NUMBER, NUMBER_LATITUDE_SECONDS },
    { "CenterLongitude", offsetof(LOCAL_AREA_DESCRIPT, local_center_lon), VARIABLE_RECORD, VARIABLE_NUMBER, NUMBER_LONGITUDE_SECONDS },
    { "Angle", offsetof(LOCAL_AREA_DESCRIPT, local_angle), VARIABLE_RECORD, VARIABLE_NUMBER, NUMBER_TRUE_HEADING },
    { "NorthDZ", offsetof(LOCAL_AREA_DESCRIPT, local_north_dz), VARIABLE_RECORD, VARIABLE_NUMBER, NUMBER_FIXED32 },
    { "GlobalMix", offsetof(LOCAL_AREA_DESCRIPT, local_global_mix), VARIABLE_RECORD, VARIABLE_NUMBER, NUMBER_PERCENT14 },
    { "Name", offsetof(LOCAL_AREA_DESCRIPT, local_name), VARIABLE_RECORD, VARIABLE_TEXT, 32 },
    { 0 }
};

// GLOBAL: WEATHERM 0x20ac5530
FlightVariable g_cloudVariables[] = {
    { "Cloud.Layer2.Top", offsetof(CLOUDS_DEF, up_cloud_top), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Cloud.Layer2.Bottom", offsetof(CLOUDS_DEF, up_cloud_bot), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Cloud.Layer2.Coverage", offsetof(CLOUDS_DEF, up_cloud_cover), VARIABLE_RECORD, VARIABLE_CALLBACK,
        (unsigned)ConvertCloudCoverage },
    { "Cloud.Layer2.Deviation", offsetof(CLOUDS_DEF, up_cloud_dev), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Cloud.Layer1.Top", offsetof(CLOUDS_DEF, low_cloud_top), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Cloud.Layer1.Bottom", offsetof(CLOUDS_DEF, low_cloud_bot), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Cloud.Layer1.Coverage", offsetof(CLOUDS_DEF, low_cloud_cover), VARIABLE_RECORD, VARIABLE_CALLBACK,
        (unsigned)ConvertCloudCoverage },
    { "Cloud.Layer1.Deviation", offsetof(CLOUDS_DEF, low_cloud_dev), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Cloud.ThunderLayer.Top", offsetof(CLOUDS_DEF, thunder_top), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Cloud.ThunderLayer.Bottom", offsetof(CLOUDS_DEF, thunder_bot), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Cloud.ThunderLayer.Coverage", offsetof(CLOUDS_DEF, thunder_cover), VARIABLE_RECORD, VARIABLE_CALLBACK,
        (unsigned)ConvertThunderCoverage },
    { "Cloud.ThunderLayer.Deviation", offsetof(CLOUDS_DEF, thunder_dev), VARIABLE_RECORD, VARIABLE_SHORT },
    { 0 }
};

// GLOBAL: WEATHERM 0x20ac5668
FlightVariable g_cloud51Variables[] = {
    { "Cloud.Layer2.CloudType", offsetof(CLOUDS51_DEF, up_cloud_type), VARIABLE_RECORD, VARIABLE_NAME_SHORT,
        (unsigned)g_cloudTypes },
    { "Cloud.Layer2.Icing", offsetof(CLOUDS51_DEF, up_charact), VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
    { "Cloud.Layer2.Turbulence", offsetof(CLOUDS51_DEF, up_turb), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Cloud.Layer1.CloudType", offsetof(CLOUDS51_DEF, low_cloud_type), VARIABLE_RECORD, VARIABLE_NAME_SHORT,
        (unsigned)g_cloudTypes },
    { "Cloud.Layer1.Icing", offsetof(CLOUDS51_DEF, low_charact), VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
    { "Cloud.Layer1.Turbulence", offsetof(CLOUDS51_DEF, low_turb), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Cloud.ThunderLayer.CloudType", offsetof(CLOUDS51_DEF, thunder_cloud_type), VARIABLE_RECORD, VARIABLE_NAME_SHORT,
        (unsigned)g_cloudTypes },
    { "Cloud.ThunderLayer.Icing", offsetof(CLOUDS51_DEF, thunder_charact), VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
    { "Cloud.ThunderLayer.Turbulence", offsetof(CLOUDS51_DEF, thunder_turb), VARIABLE_RECORD, VARIABLE_SHORT },
    { 0 }
};

// GLOBAL: WEATHERM 0x20ac5758
FlightVariable g_visibilityVariables[] = {
    { "Visibility", offsetof(VISIBDEF, visib), VARIABLE_RECORD, VARIABLE_SHORT },
    { 0 }
};

// GLOBAL: WEATHERM 0x20ac5788
FlightVariable g_temperatureVariables[] = {
    { "Temperature.Layer2.Altitude", offsetof(TEMP_PRES_DEF, tmp_up_alt), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Temperature.Layer2.Temperature", offsetof(TEMP_PRES_DEF, tmp_up_temp), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Temperature.Layer1.Altitude", offsetof(TEMP_PRES_DEF, tmp_mid_alt), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Temperature.Layer1.Temperature", offsetof(TEMP_PRES_DEF, tmp_mid_temp), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Temperature.LowLayer.Altitude", offsetof(TEMP_PRES_DEF, tmp_low_alt), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Temperature.LowLayer.Temperature", offsetof(TEMP_PRES_DEF, tmp_low_temp), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Temperature.SurfaceLayer.Altitude", offsetof(TEMP_PRES_DEF, tmp_surf_alt), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Temperature.SurfaceLayer.Temperature", offsetof(TEMP_PRES_DEF, tmp_surf_temp), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Temperature.Variation", offsetof(TEMP_PRES_DEF, tmp_variation), VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
    { "Temperature.VariationRange", offsetof(TEMP_PRES_DEF, tmp_range), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Pressure.BarometricPressure", offsetof(TEMP_PRES_DEF, barom_pressure), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Pressure.BarometricDrift", offsetof(TEMP_PRES_DEF, barom_drift), VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
    { 0 }
};

// GLOBAL: WEATHERM 0x20ac58c0
FlightVariable g_windVariables[] = {
    { "Wind.Layer2.Top", offsetof(WINDS_DEF, wnd_up_top), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Wind.Layer2.Bottom", offsetof(WINDS_DEF, wnd_up_bot), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Wind.Layer2.Velocity", offsetof(WINDS_DEF, wnd_up_vel), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Wind.Layer2.Direction", offsetof(WINDS_DEF, wnd_up_dir), VARIABLE_RECORD, VARIABLE_NUMBER, NUMBER_TRUE_HEADING },
    { "Wind.Layer2.Turbulence", offsetof(WINDS_DEF, wnd_up_turb), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Wind.Layer2.Gusting", offsetof(WINDS_DEF, wnd_up_type), VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
    { "Wind.Layer1.Top", offsetof(WINDS_DEF, wnd_mid_top), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Wind.Layer1.Bottom", offsetof(WINDS_DEF, wnd_mid_bot), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Wind.Layer1.Velocity", offsetof(WINDS_DEF, wnd_mid_vel), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Wind.Layer1.Direction", offsetof(WINDS_DEF, wnd_mid_dir), VARIABLE_RECORD, VARIABLE_NUMBER, NUMBER_TRUE_HEADING },
    { "Wind.Layer1.Turbulence", offsetof(WINDS_DEF, wnd_mid_turb), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Wind.Layer1.Gusting", offsetof(WINDS_DEF, wnd_mid_type), VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
    { "Wind.LowLayer.Top", offsetof(WINDS_DEF, wnd_low_top), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Wind.LowLayer.Bottom", offsetof(WINDS_DEF, wnd_low_bot), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Wind.LowLayer.Velocity", offsetof(WINDS_DEF, wnd_low_vel), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Wind.LowLayer.Direction", offsetof(WINDS_DEF, wnd_low_dir), VARIABLE_RECORD, VARIABLE_NUMBER, NUMBER_TRUE_HEADING },
    { "Wind.LowLayer.Turbulence", offsetof(WINDS_DEF, wnd_low_turb), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Wind.LowLayer.Gusting", offsetof(WINDS_DEF, wnd_low_type), VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
    { "Wind.SurfaceLayer.Depth", offsetof(WINDS_DEF, wnd_surf_depth), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Wind.SurfaceLayer.Velocity", offsetof(WINDS_DEF, wnd_surf_vel), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Wind.SurfaceLayer.Direction", offsetof(WINDS_DEF, wnd_surf_dir), VARIABLE_RECORD, VARIABLE_NUMBER, NUMBER_TRUE_HEADING },
    { "Wind.SurfaceLayer.Turbulence", offsetof(WINDS_DEF, wnd_surf_turb), VARIABLE_RECORD, VARIABLE_SHORT },
    { "Wind.SurfaceLayer.Gusting", offsetof(WINDS_DEF, wnd_surf_type), VARIABLE_RECORD, VARIABLE_BOOL_SHORT },
    { 0 }
};

// Notification handler of CHAIN_NOTIFICATION. The data of both notifications
// is the flight file that is being loaded or saved.
// Original: WEATHERM.DLL 0x20ac32a0
// FUNCTION: WEATHERM 0x20ac32a0
void HandleNotification(unsigned notification, unsigned data)
{
    switch (notification) {
    case NOTIFY_FLIGHT_LOAD:
        LoadWeather((const FlightFile*)data);
        break;
    case NOTIFY_FLIGHT_SAVE:
        SaveWeather((const FlightFile*)data);
        break;
    }
}

// Reads the three weather sections of a flight file.
// Original: WEATHERM.DLL 0x20ac32d0
// FUNCTION: WEATHERM 0x20ac32d0
void LoadWeather(const FlightFile* file)
{
    ImportTable.flights.link->loadVariables("Weather.Global", g_globalVariables, NULL, file);
    ImportTable.flights.link->loadVariables("Weather.Global", g_cloudVariables,
        &ImportTable.global.state->global_clouds, file);
    ImportTable.flights.link->loadVariables("Weather.Global", g_cloud51Variables,
        &ImportTable.global.state->global_clouds_51, file);
    ImportTable.flights.link->loadVariables("Weather.Global", g_temperatureVariables,
        &ImportTable.global.state->global_temp_pres, file);
    ImportTable.flights.link->loadVariables("Weather.Global", g_windVariables,
        &ImportTable.global.state->global_winds, file);
    ImportTable.flights.link->loadVariables("Weather.Global", g_visibilityVariables,
        &ImportTable.global.state->global_visib, file);

    ImportTable.flights.link->loadVariables("Weather.Local1", g_areaVariables,
        &ImportTable.global.state->local1_area_def, file);
    ImportTable.flights.link->loadVariables("Weather.Local1", g_cloudVariables,
        &ImportTable.global.state->local1_clouds, file);
    ImportTable.flights.link->loadVariables("Weather.Local1", g_cloud51Variables,
        &ImportTable.global.state->local1_clouds_51, file);
    ImportTable.flights.link->loadVariables("Weather.Local1", g_temperatureVariables,
        &ImportTable.global.state->local1_temp_pres, file);
    ImportTable.flights.link->loadVariables("Weather.Local1", g_windVariables,
        &ImportTable.global.state->local1_winds, file);
    ImportTable.flights.link->loadVariables("Weather.Local1", g_visibilityVariables,
        &ImportTable.global.state->local1_visib, file);

    ImportTable.flights.link->loadVariables("Weather.Local2", g_areaVariables,
        &ImportTable.global.state->local2_area_def, file);
    ImportTable.flights.link->loadVariables("Weather.Local2", g_cloudVariables,
        &ImportTable.global.state->local2_clouds, file);
    ImportTable.flights.link->loadVariables("Weather.Local2", g_cloud51Variables,
        &ImportTable.global.state->local2_clouds_51, file);
    ImportTable.flights.link->loadVariables("Weather.Local2", g_temperatureVariables,
        &ImportTable.global.state->local2_temp_pres, file);
    ImportTable.flights.link->loadVariables("Weather.Local2", g_windVariables,
        &ImportTable.global.state->local2_winds, file);
    ImportTable.flights.link->loadVariables("Weather.Local2", g_visibilityVariables,
        &ImportTable.global.state->local2_visib, file);
}

// Writes the three weather sections of a flight file.
// Original: WEATHERM.DLL 0x20ac3510
// FUNCTION: WEATHERM 0x20ac3510
void SaveWeather(const FlightFile* file)
{
    ImportTable.flights.link->saveVariables("Weather.Global", g_globalVariables, NULL, file);
    ImportTable.flights.link->saveVariables("Weather.Global", g_cloudVariables,
        &ImportTable.global.state->global_clouds, file);
    ImportTable.flights.link->saveVariables("Weather.Global", g_cloud51Variables,
        &ImportTable.global.state->global_clouds_51, file);
    ImportTable.flights.link->saveVariables("Weather.Global", g_temperatureVariables,
        &ImportTable.global.state->global_temp_pres, file);
    ImportTable.flights.link->saveVariables("Weather.Global", g_windVariables,
        &ImportTable.global.state->global_winds, file);
    ImportTable.flights.link->saveVariables("Weather.Global", g_visibilityVariables,
        &ImportTable.global.state->global_visib, file);

    ImportTable.flights.link->saveVariables("Weather.Local1", g_areaVariables,
        &ImportTable.global.state->local1_area_def, file);
    ImportTable.flights.link->saveVariables("Weather.Local1", g_cloudVariables,
        &ImportTable.global.state->local1_clouds, file);
    ImportTable.flights.link->saveVariables("Weather.Local1", g_cloud51Variables,
        &ImportTable.global.state->local1_clouds_51, file);
    ImportTable.flights.link->saveVariables("Weather.Local1", g_temperatureVariables,
        &ImportTable.global.state->local1_temp_pres, file);
    ImportTable.flights.link->saveVariables("Weather.Local1", g_windVariables,
        &ImportTable.global.state->local1_winds, file);
    ImportTable.flights.link->saveVariables("Weather.Local1", g_visibilityVariables,
        &ImportTable.global.state->local1_visib, file);

    ImportTable.flights.link->saveVariables("Weather.Local2", g_areaVariables,
        &ImportTable.global.state->local2_area_def, file);
    ImportTable.flights.link->saveVariables("Weather.Local2", g_cloudVariables,
        &ImportTable.global.state->local2_clouds, file);
    ImportTable.flights.link->saveVariables("Weather.Local2", g_cloud51Variables,
        &ImportTable.global.state->local2_clouds_51, file);
    ImportTable.flights.link->saveVariables("Weather.Local2", g_temperatureVariables,
        &ImportTable.global.state->local2_temp_pres, file);
    ImportTable.flights.link->saveVariables("Weather.Local2", g_windVariables,
        &ImportTable.global.state->local2_winds, file);
    ImportTable.flights.link->saveVariables("Weather.Local2", g_visibilityVariables,
        &ImportTable.global.state->local2_visib, file);
}

// Converts the cloud coverage of a cloud layer to and from its name.
// Original: WEATHERM.DLL 0x20ac3750
// FUNCTION: WEATHERM 0x20ac3750
void ConvertCloudCoverage(unsigned short* value, char* text, int parse)
{
    int number = *value;

    ImportTable.utility.link->convertName(g_cloudCoverages, &number, text, parse);
    *value = (unsigned short)number;
}

// Converts the coverage of the thunder layer to and from its name.
// Original: WEATHERM.DLL 0x20ac3790
// FUNCTION: WEATHERM 0x20ac3790
void ConvertThunderCoverage(unsigned short* value, char* text, int parse)
{
    int number = *value;

    ImportTable.utility.link->convertName(g_thunderCoverages, &number, text, parse);
    *value = (unsigned short)number;
}
