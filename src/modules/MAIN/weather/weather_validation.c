#include "weather/weather.h"

typedef struct FieldLimits {
    unsigned short minimum;
    unsigned short maximum;
} FieldLimits;

// Original: MAIN.DLL 0x20947ad0
// FUNCTION: MAIN 0x20947ad0
int ValidateWeather(void* dialog)
{
    WeatherDialog* weather = (WeatherDialog*)dialog;
    int value, bottom;
    FieldLimits top, windTop, windBottom, altitude, deviation, temperature, pressure, speed, direction;
    int error;
    int i;
    int spacing;
    top.maximum = 30480;
    windTop.maximum = 30480;
    altitude.maximum = 30480;
    top.minimum = 1;
    deviation.minimum = 0;
    deviation.maximum = 100;
    windBottom.minimum = 1;
    windBottom.maximum = 30379;
    windTop.minimum = 1;
    speed.minimum = 0;
    speed.maximum = 199;
    direction.minimum = 182;
    direction.maximum = 0;
    altitude.minimum = 0;
    pressure.minimum = 0x34f0;
    pressure.maximum = 0x4a10;
    temperature.minimum = 0xa100;
    temperature.maximum = 0x4b00;
    g_cloud = weather->clouds.layers;
    g_wind = weather->winds.layers;
    g_temperature = weather->temperature.layers;
    g_cloudBottom = g_cloudBottoms;
    error = 11;
    for (i = 0; i <= 2;) {
        if (g_weather.autoClouds == 0 && g_cloud->enabled == 1) {
            --g_cloudLimits[g_cloud->type].minBottom;
            g_cloud->bottom.status = ImportTable.numeric.link->parseValueInRange(
                g_cloud->bottom.text, 0x38, &bottom, &g_cloudLimits[g_cloud->type]);
            ++g_cloudLimits[g_cloud->type].minBottom;
            if (g_cloud->bottom.status) {
                g_cloud->bottom.minimum = g_weatherText[36];
                g_cloud->bottom.maximum = g_weatherText[35];
                ImportTable.numeric.link->formatValue(&g_cloudLimits[g_cloud->type].minBottom, 0x10038, g_cloud->bottom.minimum);
                ImportTable.numeric.link->formatValue(&g_cloudLimits[g_cloud->type].maxBottom, 0x10038, g_cloud->bottom.maximum);
                return g_cloud->bottom.status;
            }

            top.minimum = bottom + g_cloudLimits[g_cloud->type].minDepth;
            top.maximum = bottom + g_cloudLimits[g_cloud->type].maxDepth;
            if ((unsigned short)bottom != *g_cloudBottom)
                g_cloud->top.status = ImportTable.numeric.link->parseValue(g_cloud->top.text, 0x38, &value);
            else
                g_cloud->top.status = ImportTable.numeric.link->parseValueInRange(g_cloud->top.text, 0x38, &value, &top);
            ++top.minimum;
            if (g_cloud->top.status) {
                g_cloud->top.minimum = g_weatherText[36];
                g_cloud->top.maximum = g_weatherText[35];
                ImportTable.numeric.link->formatValue(&top.minimum, 0x10038, g_cloud->top.minimum);
                ImportTable.numeric.link->formatValue(&top.maximum, 0x10038, g_cloud->top.maximum);
                return g_cloud->top.status;
            }
            if ((unsigned short)value < top.minimum)
                ImportTable.numeric.link->formatValue(&top.minimum, 0x38, g_cloud->top.text);
            else if ((unsigned short)value > top.maximum)
                ImportTable.numeric.link->formatValue(&top.maximum, 0x38, g_cloud->top.text);
            *g_cloudBottom = bottom;

            deviation.maximum = g_cloudLimits[g_cloud->type].maxDeviation;
            if (deviation.maximum > 0)
                g_cloud->deviation.status = ImportTable.numeric.link->parseValueInRange(g_cloud->deviation.text, 0x38, &value, &deviation);
            if (g_cloud->deviation.status) {
                g_cloud->deviation.minimum = g_weatherText[36];
                g_cloud->deviation.maximum = g_weatherText[35];
                ImportTable.numeric.link->formatValue(&deviation.minimum, 0x10038, g_cloud->deviation.minimum);
                ImportTable.numeric.link->formatValue(&deviation.maximum, 0x10038, g_cloud->deviation.maximum);
                return g_cloud->deviation.status;
            }
            if (g_cloud->turbulence < g_cloudLimits[g_cloud->type].minTurbulence)
                g_cloud->turbulence = g_cloudLimits[g_cloud->type].minTurbulence;
            if (g_cloud->turbulence > g_cloudLimits[g_cloud->type].maxTurbulence)
                g_cloud->turbulence = g_cloudLimits[g_cloud->type].maxTurbulence;
        }

        if (g_weather.autoWinds == 0 && g_wind->enabled == 1) {
            g_wind->bottom.status = ImportTable.numeric.link->parseValue(g_wind->bottom.text, 0x38, &value);
            g_wind->bottom.minimum = g_weatherText[36];
            g_wind->bottom.maximum = g_weatherText[35];
            if (g_wind->bottom.status == error || (unsigned short)value > 30379) {
                ImportTable.numeric.link->formatValue(&windBottom.minimum, 0x10038, g_wind->bottom.minimum);
                ImportTable.numeric.link->formatValue(&windBottom.maximum, 0x10038, g_wind->bottom.maximum);
                g_wind->bottom.status = error;
                return error;
            }
            if ((unsigned short)value < 1) {
                ++windBottom.minimum;
                ImportTable.numeric.link->formatValue(&windBottom.minimum, 0x10038, g_wind->bottom.minimum);
                ImportTable.numeric.link->formatValue(&windBottom.maximum, 0x10038, g_wind->bottom.maximum);
                g_wind->bottom.status = DIALOG_ERROR_MINIMUM;
                return 12;
            }

            windTop.minimum = value + 101;
            g_wind->top.status = ImportTable.numeric.link->parseValue(g_wind->top.text, 0x38, &value);
            if (g_wind->top.status == error || (unsigned short)value > 30480) {
                g_wind->top.minimum = g_weatherText[36];
                g_wind->top.maximum = g_weatherText[35];
                ImportTable.numeric.link->formatValue(&windTop.minimum, 0x10038, g_wind->top.minimum);
                ImportTable.numeric.link->formatValue(&windTop.maximum, 0x10038, g_wind->top.maximum);
                g_wind->top.status = error;
                return error;
            }
            if ((unsigned short)value < windTop.minimum) {
                ImportTable.numeric.link->formatValue(&windTop.minimum, 0x38, g_wind->top.text);
                g_wind->top.status = 0;
            }

            g_wind->speed.status = ImportTable.numeric.link->parseValue(g_wind->speed.text, 0x21, &value);
            if (g_wind->speed.status == error || (unsigned short)value > 199) {
                g_wind->speed.minimum = g_weatherText[36];
                g_wind->speed.maximum = g_weatherText[35];
                ImportTable.numeric.link->formatValue(&speed.minimum, 0x21, g_wind->speed.minimum);
                ImportTable.numeric.link->formatValue(&speed.maximum, 0x21, g_wind->speed.maximum);
                g_wind->speed.status = error;
                return error;
            }
            g_wind->direction.status = ImportTable.numeric.link->parseValue(g_wind->direction.text, 0x4b, &value);
            if (g_wind->direction.status) {
                g_wind->direction.minimum = g_weatherText[37];
                g_wind->direction.maximum = g_weatherText[38];
                return g_wind->direction.status;
            }
        }

        if (g_weather.autoClouds == 0 && g_weather.autoWinds == 0 && g_temperature->enabled == 1) {
            g_temperature->altitude.status = ImportTable.numeric.link->parseValue(g_temperature->altitude.text, 0x38, &value);
            if (g_temperature->altitude.status) {
                g_temperature->altitude.minimum = g_weatherText[36];
                g_temperature->altitude.maximum = g_weatherText[35];
                ImportTable.numeric.link->formatValue(&altitude.minimum, 0x10038, g_temperature->altitude.minimum);
                ImportTable.numeric.link->formatValue(&altitude.maximum, 0x10038, g_temperature->altitude.maximum);
                return g_temperature->altitude.status;
            }
            altitude.minimum = value + 101;
            g_temperature->temperature.status = ImportTable.numeric.link->parseValue(g_temperature->temperature.text, 0x3c, &value);
            if (g_temperature->temperature.status) {
                g_temperature->temperature.minimum = g_weatherText[36];
                g_temperature->temperature.maximum = g_weatherText[35];
                ImportTable.numeric.link->formatValue(&temperature.minimum, 0x3c, g_temperature->temperature.minimum);
                ImportTable.numeric.link->formatValue(&temperature.maximum, 0x3c, g_temperature->temperature.maximum);
                return g_temperature->temperature.status;
            }
        }
        ++i;
        ++g_wind;
        ++g_cloud;
        ++g_temperature;
        ++g_cloudBottom;
    }

    if (g_weather.autoClouds == 0 && g_weather.autoWinds == 0 && g_temperature->enabled) {
        g_temperature->altitude.status = ImportTable.numeric.link->parseValue(g_temperature->altitude.text, 0x38, &value);
        if (g_temperature->altitude.status) {
            g_temperature->altitude.minimum = g_weatherText[36];
            g_temperature->altitude.maximum = g_weatherText[35];
            ImportTable.numeric.link->formatValue(&altitude.minimum, 0x10038, g_temperature->altitude.minimum);
            ImportTable.numeric.link->formatValue(&altitude.maximum, 0x10038, g_temperature->altitude.maximum);
            return g_temperature->altitude.status;
        }
        g_temperature->temperature.status = ImportTable.numeric.link->parseValue(g_temperature->temperature.text, 0x3c, &value);
        if (g_temperature->temperature.status) {
            g_temperature->temperature.minimum = g_weatherText[36];
            g_temperature->temperature.maximum = g_weatherText[35];
            ImportTable.numeric.link->formatValue(&temperature.minimum, 0x3c, g_temperature->temperature.minimum);
            ImportTable.numeric.link->formatValue(&temperature.maximum, 0x3c, g_temperature->temperature.maximum);
            return g_temperature->temperature.status;
        }
    }

    spacing = CheckTemperatureSpacing(weather);
    if (spacing)
        return spacing;
    ImportTable.numeric.link->parseValue(g_temperatures->range.text, 0, &value);
    g_temperatures->range.status = 0;
    if (!g_weather.units) {
        if ((unsigned short)value > 36) {
            g_temperatures->range.status = error;
            g_temperatures->range.minimum = g_weatherText[39];
            g_temperatures->range.maximum = g_weatherText[41];
            return g_temperatures->range.status;
        }
    } else if ((unsigned short)value > 20) {
        g_temperatures->range.status = error;
        g_temperatures->range.minimum = g_weatherText[39];
        g_temperatures->range.maximum = g_weatherText[40];
        return g_temperatures->range.status;
    }

    g_temperatures->millibars.status = ImportTable.numeric.link->parseValue(g_temperatures->millibars.text, 0x25, &value);
    if (g_temperatures->millibars.status) {
        g_temperatures->millibars.minimum = g_weatherText[36];
        g_temperatures->millibars.maximum = g_weatherText[35];
        ImportTable.numeric.link->formatValue(&pressure.minimum, 0x25, g_temperatures->millibars.minimum);
        ImportTable.numeric.link->formatValue(&pressure.maximum, 0x25, g_temperatures->millibars.maximum);
        return g_temperatures->millibars.status;
    }

    g_temperatures->inches.status = ImportTable.numeric.link->parseValue(g_temperatures->inches.text, 0x24, &value);
    if (g_temperatures->inches.status) {
        g_temperatures->inches.minimum = g_weatherText[36];
        g_temperatures->inches.maximum = g_weatherText[35];
        ImportTable.numeric.link->formatValue(&pressure.minimum, 0x24, g_temperatures->inches.minimum);
        ImportTable.numeric.link->formatValue(&pressure.maximum, 0x24, g_temperatures->inches.maximum);
        return g_temperatures->inches.status;
    }

    if (!ImportTable.global.state->global_auto_winds && g_winds->surfaceEnabled) {
        g_winds->depth.status = ImportTable.numeric.link->parseValue(g_winds->depth.text, 0x38, &value);
        if (g_winds->depth.status) {
            g_winds->depth.minimum = g_weatherText[36];
            g_winds->depth.maximum = g_weatherText[35];
            ImportTable.numeric.link->formatValue(&windTop.minimum, 0x10038, g_winds->depth.minimum);
            ImportTable.numeric.link->formatValue(&windTop.maximum, 0x10038, g_winds->depth.maximum);
            return g_winds->depth.status;
        }
        if ((unsigned short)value < 10) {
            bottom = 10;
            ImportTable.numeric.link->formatValue(&bottom, 0x38, g_winds->depth.text);
        }
        g_winds->speed.status = ImportTable.numeric.link->parseValue(g_winds->speed.text, 0x21, &value);
        if (g_winds->speed.status == error || (unsigned short)value > 199) {
            g_winds->speed.minimum = g_weatherText[36];
            g_winds->speed.maximum = g_weatherText[35];
            ImportTable.numeric.link->formatValue(&speed.minimum, 0x21, g_winds->speed.minimum);
            ImportTable.numeric.link->formatValue(&speed.maximum, 0x21, g_winds->speed.maximum);
            g_winds->speed.status = error;
            return error;
        }
        g_winds->direction.status = ImportTable.numeric.link->parseValue(g_winds->direction.text, 0x4b, &value);
        if (g_winds->direction.status) {
            g_winds->direction.minimum = g_weatherText[36];
            g_winds->direction.maximum = g_weatherText[35];
            ImportTable.numeric.link->formatValue(&direction.minimum, 0x4b, g_winds->direction.minimum);
            ImportTable.numeric.link->formatValue(&direction.maximum, 0x4b, g_winds->direction.maximum);
            return g_winds->direction.status;
        }
    }
    return 0;
}
