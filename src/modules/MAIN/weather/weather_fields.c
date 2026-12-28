#include "weather/weather.h"

// Original: MAIN.DLL 0x209463b0
// FUNCTION: MAIN 0x209463b0
int LoadWeatherDialog(void)
{
    GLOBAL* state;
    unsigned short bottom, top;
    TemperatureLayer* layer;
    TemperatureLayer* higher;
    unsigned short i;
    unsigned short next;
    unsigned short altitude;
    unsigned short nextAltitude;

    InitializeWeatherAreas();
    state = ImportTable.global.state;
    g_weather.area = state->wea_indx;
    g_weather.units = state->units_of_measure;
    g_cloud = g_weather.clouds.layers;
    g_wind = g_weather.winds.layers;
    g_temperature = g_weather.temperature.layers;
    g_weatherArea = &g_weatherAreas[state->wea_indx];
    g_cloudBottom = g_cloudBottoms;
    g_weather.name = g_weatherArea->name;
    g_weather.autoClouds = g_weatherArea->autoClouds;
    g_weather.autoWinds = g_weatherArea->autoWinds;
    g_clouds->visibility = 0;
    while (g_visibility[g_clouds->visibility] < g_weatherArea->visibility->visib &&
           g_clouds->visibility < 21)
        ++g_clouds->visibility;

    if (g_weatherArea->clouds->thunder_top == 0)
        g_cloud->enabled = 0;
    else
        g_cloud->enabled = 1;
    g_cloud->type = g_weatherArea->details->thunder_cloud_type;
    bottom = g_weatherArea->clouds->thunder_bot;
    if (bottom < g_cloudLimits[g_cloud->type].minBottom)
        bottom = g_cloudLimits[g_cloud->type].minBottom;
    *g_cloudBottom++ = bottom;
    ImportTable.numeric.link->formatValue(&bottom, 0x38, g_cloud->bottom.text);
    top = g_cloudLimits[g_cloud->type].minBottom + g_cloudLimits[g_cloud->type].minDepth;
    if (g_weatherArea->clouds->thunder_top >= top)
        top = g_weatherArea->clouds->thunder_top;
    ImportTable.numeric.link->formatValue(&top, 0x38, g_cloud->top.text);
    ImportTable.numeric.link->formatValue(&g_weatherArea->clouds->thunder_dev, 0x38, g_cloud->deviation.text);
    if (g_cloud->type < 10) {
        if (g_weatherArea->clouds->thunder_cover != 0xffff)
            g_cloud->cover = g_weatherArea->clouds->thunder_cover >> 13;
        else
            g_cloud->cover = 8;
    } else {
        g_cloud->cover = g_weatherArea->clouds->thunder_cover / 0x5556;
    }
    if (g_weatherArea->details->thunder_charact & 1)
        g_cloud->character = 1;
    else
        g_cloud->character = 0;
    g_cloud->turbulence = g_weatherArea->details->thunder_turb / 36;

    ++g_cloud;
    if (g_weatherArea->clouds->low_cloud_top == 0)
        g_cloud->enabled = 0;
    else
        g_cloud->enabled = 1;
    g_cloud->type = g_weatherArea->details->low_cloud_type;
    bottom = g_weatherArea->clouds->low_cloud_bot;
    if (bottom < g_cloudLimits[g_cloud->type].minBottom)
        bottom = g_cloudLimits[g_cloud->type].minBottom;
    *g_cloudBottom++ = bottom;
    ImportTable.numeric.link->formatValue(&bottom, 0x38, g_cloud->bottom.text);
    top = g_cloudLimits[g_cloud->type].minBottom + g_cloudLimits[g_cloud->type].minDepth;
    if (g_weatherArea->clouds->low_cloud_top >= top)
        top = g_weatherArea->clouds->low_cloud_top;
    ImportTable.numeric.link->formatValue(&top, 0x38, g_cloud->top.text);
    ImportTable.numeric.link->formatValue(&g_weatherArea->clouds->low_cloud_dev, 0x38, g_cloud->deviation.text);
    if (g_weatherArea->clouds->low_cloud_cover != 0xffff)
        g_cloud->cover = g_weatherArea->clouds->low_cloud_cover >> 13;
    else
        g_cloud->cover = 8;
    if (g_weatherArea->details->low_charact & 1)
        g_cloud->character = 1;
    else
        g_cloud->character = 0;
    g_cloud->turbulence = g_weatherArea->details->low_turb / 36;

    ++g_cloud;
    if (g_weatherArea->clouds->up_cloud_top == 0)
        g_cloud->enabled = 0;
    else
        g_cloud->enabled = 1;
    g_cloud->type = g_weatherArea->details->up_cloud_type;
    bottom = g_weatherArea->clouds->up_cloud_bot;
    if (bottom < g_cloudLimits[g_cloud->type].minBottom)
        bottom = g_cloudLimits[g_cloud->type].minBottom;
    *g_cloudBottom = bottom;
    ImportTable.numeric.link->formatValue(&bottom, 0x38, g_cloud->bottom.text);
    top = g_cloudLimits[g_cloud->type].minBottom + g_cloudLimits[g_cloud->type].minDepth;
    if (g_weatherArea->clouds->up_cloud_top >= top)
        top = g_weatherArea->clouds->up_cloud_top;
    ImportTable.numeric.link->formatValue(&top, 0x38, g_cloud->top.text);
    ImportTable.numeric.link->formatValue(&g_weatherArea->clouds->up_cloud_dev, 0x38, g_cloud->deviation.text);
    if (g_weatherArea->clouds->up_cloud_cover != 0xffff)
        g_cloud->cover = g_weatherArea->clouds->up_cloud_cover >> 13;
    else
        g_cloud->cover = 8;
    if (g_weatherArea->details->up_charact & 1)
        g_cloud->character = 1;
    else
        g_cloud->character = 0;
    g_cloud->turbulence = g_weatherArea->details->up_turb / 36;

    if (g_weatherArea->winds->wnd_low_top == 0)
        g_wind->enabled = 0;
    else
        g_wind->enabled = 1;
    ImportTable.numeric.link->formatValue(&g_weatherArea->winds->wnd_low_bot, 0x38, g_wind->bottom.text);
    ImportTable.numeric.link->formatValue(&g_weatherArea->winds->wnd_low_top, 0x38, g_wind->top.text);
    ImportTable.numeric.link->formatValue(&g_weatherArea->winds->wnd_low_vel, 0x21, g_wind->speed.text);
    ImportTable.numeric.link->formatValue(&g_weatherArea->winds->wnd_low_dir, 0x4b, g_wind->direction.text);
    g_wind->turbulence = g_weatherArea->winds->wnd_low_turb / 36;
    g_wind->type = g_weatherArea->winds->wnd_low_type;

    ++g_wind;
    if (g_weatherArea->winds->wnd_mid_top == 0)
        g_wind->enabled = 0;
    else
        g_wind->enabled = 1;
    ImportTable.numeric.link->formatValue(&g_weatherArea->winds->wnd_mid_bot, 0x38, g_wind->bottom.text);
    ImportTable.numeric.link->formatValue(&g_weatherArea->winds->wnd_mid_top, 0x38, g_wind->top.text);
    ImportTable.numeric.link->formatValue(&g_weatherArea->winds->wnd_mid_vel, 0x21, g_wind->speed.text);
    ImportTable.numeric.link->formatValue(&g_weatherArea->winds->wnd_mid_dir, 0x4b, g_wind->direction.text);
    g_wind->turbulence = g_weatherArea->winds->wnd_mid_turb / 36;
    g_wind->type = g_weatherArea->winds->wnd_mid_type;

    ++g_wind;
    if (g_weatherArea->winds->wnd_up_top == 0)
        g_wind->enabled = 0;
    else
        g_wind->enabled = 1;
    ImportTable.numeric.link->formatValue(&g_weatherArea->winds->wnd_up_bot, 0x38, g_wind->bottom.text);
    ImportTable.numeric.link->formatValue(&g_weatherArea->winds->wnd_up_top, 0x38, g_wind->top.text);
    ImportTable.numeric.link->formatValue(&g_weatherArea->winds->wnd_up_vel, 0x21, g_wind->speed.text);
    ImportTable.numeric.link->formatValue(&g_weatherArea->winds->wnd_up_dir, 0x4b, g_wind->direction.text);
    g_wind->turbulence = g_weatherArea->winds->wnd_up_turb / 36;
    g_wind->type = g_weatherArea->winds->wnd_up_type;

    if (g_weatherArea->winds->wnd_surf_depth == 0)
        g_winds->surfaceEnabled = 0;
    else
        g_winds->surfaceEnabled = 1;
    ImportTable.numeric.link->formatValue(&g_weatherArea->winds->wnd_surf_depth, 0x38, g_winds->depth.text);
    ImportTable.numeric.link->formatValue(&g_weatherArea->winds->wnd_surf_vel, 0x21, g_winds->speed.text);
    ImportTable.numeric.link->formatValue(&g_weatherArea->winds->wnd_surf_dir, 0x4b, g_winds->direction.text);
    g_winds->turbulence = g_weatherArea->winds->wnd_surf_turb / 36;
    g_winds->type = g_weatherArea->winds->wnd_surf_type;

    if (g_weatherArea->temperature->tmp_surf_alt == -9999)
        g_temperature->enabled = 0;
    else
        g_temperature->enabled = 1;
    ImportTable.numeric.link->formatValue(&g_weatherArea->temperature->tmp_surf_alt, 0x38, g_temperature->altitude.text);
    ImportTable.numeric.link->formatValue(&g_weatherArea->temperature->tmp_surf_temp, 0x3c, g_temperature++->temperature.text);

    if (g_weatherArea->temperature->tmp_low_alt == -9999)
        g_temperature->enabled = 0;
    else
        g_temperature->enabled = 1;
    ImportTable.numeric.link->formatValue(&g_weatherArea->temperature->tmp_low_alt, 0x38, g_temperature->altitude.text);
    ImportTable.numeric.link->formatValue(&g_weatherArea->temperature->tmp_low_temp, 0x3c, g_temperature++->temperature.text);

    if (g_weatherArea->temperature->tmp_mid_alt == -9999)
        g_temperature->enabled = 0;
    else
        g_temperature->enabled = 1;
    ImportTable.numeric.link->formatValue(&g_weatherArea->temperature->tmp_mid_alt, 0x38, g_temperature->altitude.text);
    ImportTable.numeric.link->formatValue(&g_weatherArea->temperature->tmp_mid_temp, 0x3c, g_temperature++->temperature.text);

    if (g_weatherArea->temperature->tmp_up_alt == -9999)
        g_temperature->enabled = 0;
    else
        g_temperature->enabled = 1;
    ImportTable.numeric.link->formatValue(&g_weatherArea->temperature->tmp_up_alt, 0x38, g_temperature->altitude.text);
    ImportTable.numeric.link->formatValue(&g_weatherArea->temperature->tmp_up_temp, 0x3c, g_temperature->temperature.text);

    // Keep at least 100 units between consecutive temperature layers.
    for (i = 0, layer = g_weather.temperature.layers; i < 3; ++i, ++layer) {
        if (layer->enabled == 1) {
            higher = layer + 1;
            for (next = i + 1; next < 4; ++next, ++higher) {
                if (higher->enabled == 1) {
                    ImportTable.numeric.link->parseValue(layer->altitude.text, 0x38, &altitude);
                    ImportTable.numeric.link->parseValue(higher->altitude.text, 0x38, &nextAltitude);
                    if (nextAltitude - altitude < 100) {
                        nextAltitude = altitude + 101;
                        ImportTable.numeric.link->formatValue(&nextAltitude, 0x38, higher->altitude.text);
                    }
                    i = next - 1;
                    break;
                }
            }
            if (next == 4)
                break;
        }
    }

    if (g_weather.units == 0)
        g_temperatureRange = (unsigned short)g_weatherArea->temperature->tmp_range / 142;
    else
        g_temperatureRange = (unsigned short)g_weatherArea->temperature->tmp_range >> 8;
    ImportTable.numeric.link->formatValue(&g_temperatureRange, 0, g_temperatures->range.text);
    g_temperatures->variation = g_weatherArea->temperature->tmp_variation;
    ImportTable.numeric.link->formatValue(&g_weatherArea->temperature->barom_pressure, 0x24, g_temperatures->inches.text);
    ConvertToMillibars(&g_weather);
    g_temperatures->drift = g_weatherArea->temperature->barom_drift;
    return 0;
}

// Original: MAIN.DLL 0x20946fe0
// FUNCTION: MAIN 0x20946fe0
void StoreWeatherDialog(void)
{
    short temp;

    NormalizeWinds(g_winds);
    g_cloud = g_weather.clouds.layers;
    g_wind = g_weather.winds.layers;
    g_temperature = g_weather.temperature.layers;
    g_weatherArea = &g_weatherAreas[ImportTable.global.state->wea_indx];
    g_weatherArea->visibility->visib = g_visibility[g_clouds->visibility];

    if (g_weather.autoClouds == 0) {
        if (g_cloud->enabled == 1) {
            ImportTable.numeric.link->parseValue(g_cloud->bottom.text, 0x38, &g_weatherArea->clouds->thunder_bot);
            ImportTable.numeric.link->parseValue(g_cloud->top.text, 0x38, &g_weatherArea->clouds->thunder_top);
            ImportTable.numeric.link->parseValue(g_cloud->deviation.text, 0x38, &g_weatherArea->clouds->thunder_dev);
            ++g_cloud->cover;
            g_weatherArea->clouds->thunder_cover = g_cloud->cover * 0x5555;
            g_weatherArea->details->thunder_cloud_type = 10;
            g_cloudFlags[0] |= g_cloud->character & 1;
            g_weatherArea->details->thunder_charact = g_cloudFlags[0];
            g_weatherArea->details->thunder_turb = g_cloud->turbulence * 36;
        } else {
            g_weatherArea->details->thunder_charact = 0;
            g_weatherArea->details->thunder_turb = 0;
            g_weatherArea->clouds->thunder_top = 0;
        }
        ++g_cloud;
        if (g_cloud->enabled == 1) {
            ImportTable.numeric.link->parseValue(g_cloud->bottom.text, 0x38, &g_weatherArea->clouds->low_cloud_bot);
            ImportTable.numeric.link->parseValue(g_cloud->top.text, 0x38, &g_weatherArea->clouds->low_cloud_top);
            ImportTable.numeric.link->parseValue(g_cloud->deviation.text, 0x38, &g_weatherArea->clouds->low_cloud_dev);
            if (g_cloud->type < 10) {
                if (g_cloud->cover < 8)
                    g_weatherArea->clouds->low_cloud_cover = g_cloud->cover << 13;
                else
                    g_weatherArea->clouds->low_cloud_cover = 0xffff;
            }
            g_weatherArea->details->low_cloud_type = g_cloud->type;
            g_cloudFlags[1] |= g_cloud->character & 1;
            g_weatherArea->details->low_charact = g_cloudFlags[1];
            g_weatherArea->details->low_turb = g_cloud->turbulence * 36;
        } else {
            g_weatherArea->details->low_charact = 0;
            g_weatherArea->details->low_turb = 0;
            g_weatherArea->clouds->low_cloud_top = 0;
        }
        ++g_cloud;
        if (g_cloud->enabled == 1) {
            ImportTable.numeric.link->parseValue(g_cloud->bottom.text, 0x38, &g_weatherArea->clouds->up_cloud_bot);
            ImportTable.numeric.link->parseValue(g_cloud->top.text, 0x38, &g_weatherArea->clouds->up_cloud_top);
            ImportTable.numeric.link->parseValue(g_cloud->deviation.text, 0x38, &g_weatherArea->clouds->up_cloud_dev);
            if (g_cloud->type < 10) {
                if (g_cloud->cover < 8)
                    g_weatherArea->clouds->up_cloud_cover = g_cloud->cover << 13;
                else
                    g_weatherArea->clouds->up_cloud_cover = 0xffff;
            }
            g_weatherArea->details->up_cloud_type = g_cloud->type;
            g_cloudFlags[2] |= g_cloud->character & 1;
            g_weatherArea->details->up_charact = g_cloudFlags[2];
            g_weatherArea->details->up_turb = g_cloud->turbulence * 36;
            --g_cloud;
            if (g_cloud->enabled == 1) {
                if (g_weatherArea->clouds->up_cloud_bot < g_weatherArea->clouds->low_cloud_bot) {
                    temp = g_weatherArea->clouds->up_cloud_bot;
                    g_weatherArea->clouds->up_cloud_bot = g_weatherArea->clouds->low_cloud_bot;
                    g_weatherArea->clouds->low_cloud_bot = temp;
                    temp = g_weatherArea->clouds->up_cloud_top;
                    g_weatherArea->clouds->up_cloud_top = g_weatherArea->clouds->low_cloud_top;
                    g_weatherArea->clouds->low_cloud_top = temp;
                    temp = g_weatherArea->clouds->up_cloud_dev;
                    g_weatherArea->clouds->up_cloud_dev = g_weatherArea->clouds->low_cloud_dev;
                    g_weatherArea->clouds->low_cloud_dev = temp;
                    temp = g_weatherArea->clouds->up_cloud_cover;
                    g_weatherArea->clouds->up_cloud_cover = g_weatherArea->clouds->low_cloud_cover;
                    g_weatherArea->clouds->low_cloud_cover = temp;
                    temp = g_weatherArea->details->up_cloud_type;
                    g_weatherArea->details->up_cloud_type = g_weatherArea->details->low_cloud_type;
                    g_weatherArea->details->low_cloud_type = temp;
                    temp = g_weatherArea->details->up_charact;
                    g_weatherArea->details->up_charact = g_weatherArea->details->low_charact;
                    g_weatherArea->details->low_charact = temp;
                    temp = g_weatherArea->details->up_turb;
                    g_weatherArea->details->up_turb = g_weatherArea->details->low_turb;
                    g_weatherArea->details->low_turb = temp;
                }
                if (g_weatherArea->clouds->up_cloud_top <= g_weatherArea->clouds->low_cloud_top)
                    g_weatherArea->clouds->up_cloud_top = 0;
                if (g_weatherArea->clouds->up_cloud_bot < g_weatherArea->clouds->low_cloud_top)
                    g_weatherArea->clouds->up_cloud_bot = g_weatherArea->clouds->low_cloud_top + 1;
            }
        } else {
            g_weatherArea->details->up_charact = 0;
            g_weatherArea->details->up_turb = 0;
            g_weatherArea->clouds->up_cloud_top = 0;
        }
        if (g_weatherArea->clouds->up_cloud_top == 0 && g_weatherArea->clouds->low_cloud_top == 0 &&
            g_weatherArea->clouds->thunder_top == 0)
            g_weatherArea->visibility->visib = 32000;
    }

    if (g_weather.autoWinds == 0) {
        if (g_wind->enabled == 1) {
            ImportTable.numeric.link->parseValue(g_wind->bottom.text, 0x38, &g_weatherArea->winds->wnd_low_bot);
            ImportTable.numeric.link->parseValue(g_wind->top.text, 0x38, &g_weatherArea->winds->wnd_low_top);
            ImportTable.numeric.link->parseValue(g_wind->speed.text, 0x21, &g_weatherArea->winds->wnd_low_vel);
            ImportTable.numeric.link->parseValue(g_wind->direction.text, 0x4b, &g_weatherArea->winds->wnd_low_dir);
            g_weatherArea->winds->wnd_low_turb = g_wind->turbulence * 36;
            g_weatherArea->winds->wnd_low_type = g_wind->type;
        } else {
            g_weatherArea->winds->wnd_low_turb = 0;
            g_weatherArea->winds->wnd_low_top = 0;
        }
        ++g_wind;
        if (g_wind->enabled == 1) {
            ImportTable.numeric.link->parseValue(g_wind->bottom.text, 0x38, &g_weatherArea->winds->wnd_mid_bot);
            ImportTable.numeric.link->parseValue(g_wind->top.text, 0x38, &g_weatherArea->winds->wnd_mid_top);
            ImportTable.numeric.link->parseValue(g_wind->speed.text, 0x21, &g_weatherArea->winds->wnd_mid_vel);
            ImportTable.numeric.link->parseValue(g_wind->direction.text, 0x4b, &g_weatherArea->winds->wnd_mid_dir);
            g_weatherArea->winds->wnd_mid_turb = g_wind->turbulence * 36;
            g_weatherArea->winds->wnd_mid_type = g_wind->type;
        } else {
            g_weatherArea->winds->wnd_mid_turb = 0;
            g_weatherArea->winds->wnd_mid_top = 0;
        }
        ++g_wind;
        if (g_wind->enabled == 1) {
            ImportTable.numeric.link->parseValue(g_wind->bottom.text, 0x38, &g_weatherArea->winds->wnd_up_bot);
            ImportTable.numeric.link->parseValue(g_wind->top.text, 0x38, &g_weatherArea->winds->wnd_up_top);
            ImportTable.numeric.link->parseValue(g_wind->speed.text, 0x21, &g_weatherArea->winds->wnd_up_vel);
            ImportTable.numeric.link->parseValue(g_wind->direction.text, 0x4b, &g_weatherArea->winds->wnd_up_dir);
            g_weatherArea->winds->wnd_up_turb = g_wind->turbulence * 36;
            g_weatherArea->winds->wnd_up_type = g_wind->type;
        } else {
            g_weatherArea->winds->wnd_up_turb = 0;
            g_weatherArea->winds->wnd_up_top = 0;
        }
        if (g_winds->surfaceEnabled != 0) {
            ImportTable.numeric.link->parseValue(g_winds->depth.text, 0x38, &g_weatherArea->winds->wnd_surf_depth);
            ImportTable.numeric.link->parseValue(g_winds->speed.text, 0x21, &g_weatherArea->winds->wnd_surf_vel);
            ImportTable.numeric.link->parseValue(g_winds->direction.text, 0x4b, &g_weatherArea->winds->wnd_surf_dir);
            g_weatherArea->winds->wnd_surf_turb = g_winds->turbulence * 36;
            g_weatherArea->winds->wnd_surf_type = g_winds->type;
        } else {
            g_weatherArea->winds->wnd_surf_turb = 0;
            g_weatherArea->winds->wnd_surf_depth = 0;
        }

        if (g_weather.autoWinds == 0 && ImportTable.global.state->global_auto_clouds == 0) {
            unsigned short range;

            ImportTable.api.link->memory_sort(g_temperature, 4, sizeof(TemperatureLayer), CompareTemperatures);
            g_temperature = g_weather.temperature.layers;
            if (g_temperature->enabled == 1) {
                ImportTable.numeric.link->parseValue(g_temperature->altitude.text, 0x38, &g_weatherArea->temperature->tmp_surf_alt);
                ImportTable.numeric.link->parseValue(g_temperature++->temperature.text, 0x3c, &g_weatherArea->temperature->tmp_surf_temp);
            } else {
                g_weatherArea->temperature->tmp_surf_alt = -9999;
                ++g_temperature;
            }
            if (g_temperature->enabled == 1) {
                ImportTable.numeric.link->parseValue(g_temperature->altitude.text, 0x38, &g_weatherArea->temperature->tmp_low_alt);
                ImportTable.numeric.link->parseValue(g_temperature++->temperature.text, 0x3c, &g_weatherArea->temperature->tmp_low_temp);
            } else {
                g_weatherArea->temperature->tmp_low_alt = -9999;
                ++g_temperature;
            }
            if (g_temperature->enabled == 1) {
                ImportTable.numeric.link->parseValue(g_temperature->altitude.text, 0x38, &g_weatherArea->temperature->tmp_mid_alt);
                ImportTable.numeric.link->parseValue(g_temperature++->temperature.text, 0x3c, &g_weatherArea->temperature->tmp_mid_temp);
            } else {
                g_weatherArea->temperature->tmp_mid_alt = -9999;
                ++g_temperature;
            }
            if (g_temperature->enabled == 1) {
                ImportTable.numeric.link->parseValue(g_temperature->altitude.text, 0x38, &g_weatherArea->temperature->tmp_up_alt);
                ImportTable.numeric.link->parseValue(g_temperature->temperature.text, 0x3c, &g_weatherArea->temperature->tmp_up_temp);
            } else {
                g_weatherArea->temperature->tmp_up_alt = -9999;
            }
            ImportTable.numeric.link->parseValue(g_temperatures->range.text, 0, &g_temperatureRange);
            if (g_weather.units == 0)
                range = g_temperatureRange * 142;
            else
                range = g_temperatureRange << 8;
            g_weatherArea->temperature->tmp_range = range;
            g_weatherArea->temperature->tmp_variation = g_temperatures->variation;
        }
    }
    ImportTable.numeric.link->parseValue(g_temperatures->inches.text, 0x24, &g_weatherArea->temperature->barom_pressure);
    g_weatherArea->temperature->barom_drift = g_temperatures->drift;
    ImportTable.api.link->memory_free((void**)&g_weatherAreas[0].name);
}
