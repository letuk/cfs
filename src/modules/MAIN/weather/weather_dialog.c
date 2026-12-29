#include "weather/weather.h"

// GLOBAL: MAIN 0x209514d8
CloudLimits g_cloudLimits[11] = {
    { 100, 13996, 3, 10000, 0, 8, 200, 0, 7, 0, 0 },
    { 4800, 13996, 3, 100, 0, 2, 0, 0, 1, 0, 0 },
    { 4800, 13996, 3, 5, 7, 8, 0, 0, 1, 0, 0 },
    { 4800, 13996, 5, 300, 2, 6, 0, 1, 3, 1, 4 },
    { 1800, 6998, 15, 300, 7, 8, 0, 0, 1, 1, 0 },
    { 1800, 6998, 30, 1000, 2, 6, 0, 1, 3, 0, 4 },
    { 100, 1500, 100, 1000, 2, 8, 100, 1, 3, 0, 4 },
    { 100, 1500, 300, 1200, 6, 8, 20, 0, 1, 1, 0 },
    { 100, 1500, 30, 600, 4, 8, 20, 0, 1, 1, 0 },
    { 100, 1500, 100, 5000, 2, 8, 200, 1, 3, 0, 4 },
    { 100, 5998, 1500, 9000, 0, 2, 200, 4, 7, 1, 8 }
};

// GLOBAL: MAIN 0x209515d0
unsigned short g_cloudFlags[3] = { 0, 0, 0 };

// GLOBAL: MAIN 0x209515d8
unsigned short g_visibility[22] = {
    6, 13, 25, 37, 50, 75, 100, 150, 200, 250, 300,
    400, 500, 700, 1000, 1500, 2000, 2500, 3000, 4000, 32000, 0
};

// GLOBAL: MAIN 0x20951608
unsigned short g_windSpeeds[4] = { 0, 8, 20, 35 };

// GLOBAL: MAIN 0x20951610
SimpleWeather g_simpleWeather = { 0, AcceptDialog, NULL, 0, 0, 0, 20, 0 };

// GLOBAL: MAIN 0x20951630
char g_weatherText[42][8] = {
    "01000", "01100", "06000", "06100", "10000", "10100",
    "0", "0", "0", "03000", "04000", "0",
    "360", "09000", "10000", "50", "270", "11000",
    "12000", "100", "90", "10", "0", "360",
    "500", "80", "5000", "65", "10000", "24",
    "30000", "-68", "10", "29.92", "1013", "32767",
    "0", "1", "360", "0", "20", "36"
};

// GLOBAL: MAIN 0x20951780
CloudPreset g_cloudPresets[5] = {
    { 0, 0, 0 },
    { 1524, 1829, 0 },
    { 1524, 1829, 0 },
    { 3048, 3658, 61 },
    { 3048, 7620, 152 }
};

// GLOBAL: MAIN 0x209517a0
WeatherDialog g_weather = {
    0, ValidateWeather, NULL, 0, 0, 0, 0,
    {
        0, 1,
        {
            { { 0, g_weatherText[0], 7 }, { 0, g_weatherText[1], 7 },
              { 0, g_weatherText[6], 7 }, 0, 0, 0, 0, 0, 0, 0 },
            { { 0, g_weatherText[2], 7 }, { 0, g_weatherText[3], 7 },
              { 0, g_weatherText[7], 7 }, 1, 0, 0, 0, 0, 0, 1 },
            { { 0, g_weatherText[4], 7 }, { 0, g_weatherText[5], 7 },
              { 0, g_weatherText[8], 7 }, 2, 0, 0, 0, 0, 0, 0 }
        },
        { 0, 8, 0, 2, 7, 8, 2, 6, 7, 8, 2, 6, 2, 8, 6, 8, 4, 8, 2, 8, 1, 3 },
        ChangeCloudType, 20
    },
    {
        0, 0,
        {
            { { 0, g_weatherText[9], 7 }, { 0, g_weatherText[10], 7 },
              { 0, g_weatherText[11], 7 }, { 0, g_weatherText[12], 7 }, 0, 0, 0, 0, 1 },
            { { 0, g_weatherText[13], 7 }, { 0, g_weatherText[14], 7 },
              { 0, g_weatherText[15], 7 }, { 0, g_weatherText[16], 7 }, 0, 0, 0, 0, 1 },
            { { 0, g_weatherText[17], 7 }, { 0, g_weatherText[18], 7 },
              { 0, g_weatherText[19], 7 }, { 0, g_weatherText[20], 7 }, 0, 0, 0, 0, 1 }
        },
        { 0, 1, 0 }, 1,
        { 0, g_weatherText[21], 7 }, { 0, g_weatherText[22], 7 }, { 0, g_weatherText[23], 7 },
        0, 0, 0
    },
    {
        0, 0,
        {
            { { 0, g_weatherText[24], 7 }, { 0, g_weatherText[25], 7 }, 1 },
            { { 0, g_weatherText[26], 7 }, { 0, g_weatherText[27], 7 }, 1 },
            { { 0, g_weatherText[28], 7 }, { 0, g_weatherText[29], 7 }, 1 },
            { { 0, g_weatherText[30], 7 }, { 0, g_weatherText[31], 7 }, 1 }
        },
        0, 1, { 0, g_weatherText[32], 7 }, 0, 0,
        { 0, g_weatherText[33], 7 }, { 0, g_weatherText[34], 7 },
        ConvertToMillibars, ConvertToInches, AddWeatherLayer, RemoveWeatherLayer, 0
    }
};

// GLOBAL: MAIN 0x20951ba8
CloudControls* g_clouds = &g_weather.clouds;

// GLOBAL: MAIN 0x20951bac
WindControls* g_winds = &g_weather.winds;

// GLOBAL: MAIN 0x20951bb0
TemperatureControls* g_temperatures = &g_weather.temperature;

// GLOBAL: MAIN 0x20951bb4
CloudLayer* g_cloud = g_weather.clouds.layers;

// GLOBAL: MAIN 0x20951bb8
WindLayer* g_wind = g_weather.winds.layers;

// GLOBAL: MAIN 0x20951bbc
TemperatureLayer* g_temperature = g_weather.temperature.layers;

// GLOBAL: MAIN 0x20951bc0
WeatherArea* g_weatherArea = g_weatherAreas;

// GLOBAL: MAIN 0x20951bc8
unsigned short g_presetCover[5] = { 0, 0, 2, 7, 2 };

// GLOBAL: MAIN 0x20956560
WeatherArea g_weatherAreas[3] = { 0 };

// GLOBAL: MAIN 0x209565b8
unsigned short g_cloudBottoms[4] = { 0 };

// GLOBAL: MAIN 0x209565c8
unsigned short* g_cloudBottom = 0;

// GLOBAL: MAIN 0x209565cc
static int g_simpleMode = 0;

// GLOBAL: MAIN 0x209565d0
static int g_originalWind = 0;

// GLOBAL: MAIN 0x209565d4
static int g_originalClouds = 0;

// GLOBAL: MAIN 0x209565d8
unsigned short g_temperatureRange = 0;

// GLOBAL: MAIN 0x209565dc
static int g_saveWeather = 0;

static int LoadSimpleWeather(void);
static int StoreSimpleWeather(void);
static int ShowAdvancedWeather(void);

// Original: MAIN.DLL 0x20945c50
// FUNCTION: MAIN 0x20945c50
int GetDmeReading(int reading, int* value)
{
    switch (reading) {
    case 1:
        if (ImportTable.multiplayer.link->getDmeDistance(&g_dme1Distance))
            return -1;
        *value = g_dme1Distance;
        return 0;
    case 2:
        if (ImportTable.multiplayer.link->getDmeSpeed(&g_dme1Speed))
            return -1;
        *value = g_dme1Speed;
        return 0;
    case 3:
        *value = g_dme2Distance;
        return 0;
    case 4:
        *value = g_dme2Speed;
        break;
    }
    return 0;
}

// Original: MAIN.DLL 0x20945cf0
// FUNCTION: MAIN 0x20945cf0
int ShowWeatherDialog(void)
{
    if (ImportTable.global.state->advanced_weather_flag)
        return ShowAdvancedWeather();

    if (!LoadSimpleWeather()) {
        if (!ImportTable.api.link->dialog_show(0x1302, &g_simpleWeather) &&
            g_simpleWeather.result == 1) {
            g_saveWeather = 1;
            StoreSimpleWeather();
        }
    }
    return g_simpleWeather.result;
}

// Original: MAIN.DLL 0x20945d50
// FUNCTION: MAIN 0x20945d50
static int LoadSimpleWeather(void)
{
    int result;
    int i;
    unsigned short speed;

    g_simpleMode = 1;
    g_saveWeather = 0;
    result = LoadWeatherDialog();
    g_simpleWeather.name = g_weather.name;
    g_simpleWeather.autoClouds = g_weather.autoClouds;
    g_simpleWeather.autoWinds = g_weather.autoWinds;

    switch (g_weather.clouds.visibility) {
    case 0: case 1: case 2: case 3: case 4:
        g_simpleWeather.visibility = 4;
        break;
    case 5: case 6: case 7: case 8: case 9:
        g_simpleWeather.visibility = 3;
        break;
    case 10: case 11: case 12: case 13: case 14:
        g_simpleWeather.visibility = 2;
        break;
    case 15: case 16: case 17: case 18:
        g_simpleWeather.visibility = 1;
        break;
    case 19: case 20:
    default:
        g_simpleWeather.visibility = 0;
        break;
    }

    g_cloud = g_weather.clouds.layers;
    g_simpleWeather.clouds = 0;
    for (i = 0; i < 3; ++i) {
        if (g_cloud->enabled == 1) {
            if (g_cloud->type == 10)
                g_simpleWeather.clouds = 4;
            else if (g_simpleWeather.clouds < 0)
                g_simpleWeather.clouds = 0;
            else if (g_cloud->cover == 0)
                g_simpleWeather.clouds = 1;
            else if (g_cloud->cover < 5 && g_simpleWeather.clouds < 2)
                g_simpleWeather.clouds = 2;
            else if (g_simpleWeather.clouds < 4)
                g_simpleWeather.clouds = 3;
        }
        ++g_cloud;
    }
    g_originalClouds = g_simpleWeather.clouds;

    g_simpleWeather.wind = 0;
    g_wind = g_weather.winds.layers;
    for (i = 0; i < 3; ++i) {
        ImportTable.numeric.link->parseValue(g_wind->speed.text, 0x21, &speed);
        if (g_wind->enabled == 1) {
            while (g_windSpeeds[g_simpleWeather.wind] < speed && g_simpleWeather.wind < 3)
                ++g_simpleWeather.wind;
        }
        ++g_wind;
    }
    if (g_winds->surfaceEnabled) {
        ImportTable.numeric.link->parseValue(g_winds->speed.text, 0x21, &speed);
        while (g_windSpeeds[g_simpleWeather.wind] < speed && g_simpleWeather.wind < 3)
            ++g_simpleWeather.wind;
    }
    g_originalWind = g_simpleWeather.wind;
    return result;
}

// Original: MAIN.DLL 0x20945f60
// FUNCTION: MAIN 0x20945f60
static int StoreSimpleWeather(void)
{
    int direction = 360;
    int depth = 6096;
    CloudLayer* layer = g_weather.clouds.layers;
    switch (g_simpleWeather.visibility) {
    case 0: g_clouds->visibility = 20; break;
    case 1: g_clouds->visibility = 16; break;
    case 2: g_clouds->visibility = 12; break;
    case 3: g_clouds->visibility = 6; break;
    case 4: g_clouds->visibility = 2; break;
    }

    if (g_simpleWeather.clouds != g_originalClouds) {
        if (g_simpleWeather.clouds == 4) {
            g_weather.clouds.layers[2].enabled = 0;
            g_weather.clouds.selected = 0;
            g_weather.clouds.layers[0].type = 10;
        } else {
            g_weather.clouds.layers[0].enabled = 0;
            layer = &g_weather.clouds.layers[1];
            g_weather.clouds.selected = 1;
            layer->type = 0;
        }
        if (!g_simpleWeather.clouds) {
            layer->enabled = 0;
        } else {
            layer->enabled = 1;
            ChangeCloudType(&g_weather);
            layer->cover = g_presetCover[g_simpleWeather.clouds];
            ImportTable.numeric.link->formatValue(&g_cloudPresets[g_simpleWeather.clouds].bottom, 0x38, layer->bottom.text);
            ImportTable.numeric.link->formatValue(&g_cloudPresets[g_simpleWeather.clouds].top, 0x38, layer->top.text);
            ImportTable.numeric.link->formatValue(&g_cloudPresets[g_simpleWeather.clouds].deviation, 0x38, layer->deviation.text);
        }
        layer[1].enabled = 0;
    }
    if (g_simpleWeather.wind != g_originalWind) {
        g_winds->surfaceEnabled = 1;
        ImportTable.numeric.link->formatValue(&depth, 0x38, g_winds->depth.text);
        ImportTable.numeric.link->formatValue(&g_windSpeeds[g_simpleWeather.wind], 0x21, g_winds->speed.text);
        ImportTable.numeric.link->formatValue(&direction, 0x4b, g_winds->direction.text);
        g_winds->turbulence = 0;
        g_winds->type = 0;
        g_weather.winds.layers[0].enabled = 0;
        g_weather.winds.layers[1].enabled = 0;
        g_wind = &g_weather.winds.layers[2];
        g_wind->enabled = 0;
    }

    if (g_saveWeather)
        StoreWeatherDialog();
    ImportTable.api.link->memory_free((void**)&g_weatherAreas[0].name);
    return 0;
}

// Original: MAIN.DLL 0x209461b0
// FUNCTION: MAIN 0x209461b0
int ApplyWeatherPreset(const struct WeatherPreset* preset)
{
    LoadSimpleWeather();
    g_simpleWeather.clouds = preset->clouds;
    g_simpleWeather.visibility = preset->visibility;
    g_simpleWeather.wind = preset->wind;
    g_saveWeather = 1;
    return StoreSimpleWeather();
}

// Original: MAIN.DLL 0x209461f0
// FUNCTION: MAIN 0x209461f0
static int ShowAdvancedWeather(void)
{
    g_simpleMode = 0;
    if (!LoadWeatherDialog()) {
        if (!ImportTable.api.link->dialog_show(0x13040001, &g_weather) &&
            g_weather.result == 1)
            StoreWeatherDialog();
    }
    return g_weather.result;
}

// Original: MAIN.DLL 0x20946230
// FUNCTION: MAIN 0x20946230
void InitializeWeatherAreas(void)
{
    GLOBAL* state = ImportTable.global.state;
    g_weatherAreas[0].clouds = &state->global_clouds;
    g_weatherAreas[0].details = &state->global_clouds_51;
    g_weatherAreas[0].temperature = &state->global_temp_pres;
    g_weatherAreas[0].visibility = &state->global_visib;
    g_weatherAreas[0].winds = &state->global_winds;
    g_weatherAreas[0].autoClouds = state->global_auto_clouds;
    g_weatherAreas[0].autoWinds = state->global_auto_winds;
    ImportTable.api.link->resource_string_get_alloc(0x2100, &g_weatherAreas[0].name);

    state = ImportTable.global.state;
    g_weatherAreas[1].clouds = &state->local1_clouds;
    g_weatherAreas[1].details = &state->local1_clouds_51;
    g_weatherAreas[1].temperature = &state->local1_temp_pres;
    g_weatherAreas[1].visibility = &state->local1_visib;
    g_weatherAreas[1].winds = &state->local1_winds;
    g_weatherAreas[1].autoClouds = state->local1_area_def.local_auto_clouds;
    g_weatherAreas[1].autoWinds = state->local1_area_def.local_auto_winds;
    g_weatherAreas[1].name = state->local1_area_def.local_name;

    g_weatherAreas[2].clouds = &state->local2_clouds;
    g_weatherAreas[2].details = &state->local2_clouds_51;
    g_weatherAreas[2].temperature = &state->local2_temp_pres;
    g_weatherAreas[2].visibility = &state->local2_visib;
    g_weatherAreas[2].winds = &state->local2_winds;
    g_weatherAreas[2].autoClouds = state->local2_area_def.local_auto_clouds;
    g_weatherAreas[2].autoWinds = state->local2_area_def.local_auto_winds;
    g_weatherAreas[2].name = state->local2_area_def.local_name;
}

// Original: MAIN.DLL 0x20946370
// FUNCTION: MAIN 0x20946370
void InitializeWeatherData(void)
{
    GLOBAL* state = ImportTable.global.state;
    unsigned short units = state->units_of_measure;
    state->units_of_measure = 0;
    g_simpleMode = 0;
    InitializeWeatherAreas();
    StoreWeatherDialog();
    ImportTable.global.state->units_of_measure = units;
}
