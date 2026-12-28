#include "weather/weather.h"

// Original: MAIN.DLL 0x20948830
// FUNCTION: MAIN 0x20948830
int AddWeatherLayer(void* dialog)
{
    WeatherDialog* weather = (WeatherDialog*)dialog;
    unsigned short initialAltitude = 732;
    short temperature = -1024;
    int thunder = 0;
    char limit[7] = "30488";
    unsigned short maximum;
    unsigned short altitude;
    unsigned short selected;
    unsigned short count;
    CloudLayer* layer;
    int i;

    switch (weather->temperature.page) {
    case 2:
        g_temperature = &weather->temperature.layers[(unsigned short)weather->temperature.selected];
        ImportTable.numeric.link->parseValue(limit, 0x38, &maximum);
        ImportTable.numeric.link->formatValue(&initialAltitude, 0x38, g_temperature->altitude.text);
        g_temperature->enabled = 1;
        altitude = initialAltitude;
        while (CheckTemperatureSpacing(weather) && altitude < maximum) {
            altitude += 110;
            ImportTable.numeric.link->formatValue(&altitude, 0x38, g_temperature->altitude.text);
        }
        if (altitude > maximum)
            ImportTable.numeric.link->formatValue(&maximum, 0x38, g_temperature->altitude.text);
        ImportTable.numeric.link->formatValue(&temperature, 0x3c, g_temperature->temperature.text);
        return 0;
    case 1:
        selected = weather->winds.selected;
        g_wind = &weather->winds.layers[selected];
        if (selected == 3) {
            altitude = 762;
            ImportTable.numeric.link->formatValue(&altitude, 0x38, g_winds->depth.text);
            weather->winds.surfaceEnabled = 1;
        } else {
            altitude = 457;
            maximum = 762;
            ImportTable.numeric.link->formatValue(&altitude, 0x38, g_wind->bottom.text);
            ImportTable.numeric.link->formatValue(&maximum, 0x38, g_wind->top.text);
            g_wind->enabled = 1;
        }
        return 0;
    case 0:
        selected = weather->clouds.selected;
        layer = &weather->clouds.layers[selected];
        if (selected)
            layer->enabled = 1;
        g_cloud = weather->clouds.layers;
        count = 0;
        for (i = 0; i < 3; ++i) {
            if (g_cloud->enabled == 1) {
                ++count;
                if (g_cloud->type == 10)
                    thunder = 1;
            }
            ++g_cloud;
        }
        g_cloud = &weather->clouds.layers[selected];
        if (count > 1 && !thunder && selected == 0) {
            g_cloud->enabled = 1;
            return WEATHER_ERROR_THUNDERSTORM;
        }
        ImportTable.numeric.link->parseValue(g_cloud->bottom.text, 0x38, &altitude);
        maximum = g_cloudLimits[g_cloud->type].minDepth + altitude;
        ImportTable.numeric.link->formatValue(&maximum, 0x38, g_cloud->top.text);
        break;
    }
    return 0;
}

// Original: MAIN.DLL 0x20948b00
// FUNCTION: MAIN 0x20948b00
int RemoveWeatherLayer(void* dialog)
{
    if (ImportTable.utilities.link->message(0xc0, 1, (const char*)0xf510, 0, 0, 0, 0, 0) == 0x40) {
        WeatherDialog* weather = (WeatherDialog*)dialog;
        switch (weather->temperature.page) {
        case 2:
            weather->temperature.layers[weather->temperature.selected].enabled = 0;
            break;
        case 1:
            if (weather->winds.selected == 3)
                weather->winds.surfaceEnabled = 0;
            else
                weather->winds.layers[weather->winds.selected].enabled = 0;
            break;
        case 0:
            weather->clouds.layers[weather->clouds.selected].enabled = 0;
            break;
        }
    }
    return 0;
}

// Original: MAIN.DLL 0x20948b90
// FUNCTION: MAIN 0x20948b90
int CompareAltitudes(const char* first, const char* second)
{
    if (first && second) {
        unsigned short firstAltitude, secondAltitude;
        ImportTable.numeric.link->parseValue(first, 0, &firstAltitude);
        ImportTable.numeric.link->parseValue(second, 0, &secondAltitude);
        return firstAltitude - secondAltitude;
    }
    return 0;
}

// Original: MAIN.DLL 0x20948bf0
// FUNCTION: MAIN 0x20948bf0
int CheckTemperatureSpacing(WeatherDialog* dialog)
{
    unsigned short count = 0;
    unsigned short altitude;
    unsigned short selected;
    unsigned short i;
    int distance;
    TemperatureLayer* layer;
    for (i = 0, layer = dialog->temperature.layers; i < 4; ++i, ++layer) {
        if (layer->enabled == 1)
            ++count;
    }
    if (count > 1) {
        ImportTable.numeric.link->parseValue(dialog->temperature.layers[g_temperatures->selected].altitude.text, 0x38, &selected);
        for (i = 0, layer = dialog->temperature.layers; i < 4; ++i, ++layer) {
            if (layer->enabled == 1 && i != g_temperatures->selected) {
                ImportTable.numeric.link->parseValue(layer->altitude.text, 0x38, &altitude);
                distance = selected - altitude;
                if (distance < 0)
                    distance = -distance;
                if (distance < 100) {
                    layer->altitude.status = WEATHER_ERROR_TEMPERATURE_SPACING;
                    return WEATHER_ERROR_TEMPERATURE_SPACING;
                }
            }
        }
    }
    return 0;
}

// Original: MAIN.DLL 0x20948cd0
// FUNCTION: MAIN 0x20948cd0
int CompareWinds(void* first, void* second)
{
    WindLayer* a = (WindLayer*)first;
    WindLayer* b = (WindLayer*)second;
    if (a->enabled == 1 && b->enabled == 1)
        return CompareAltitudes(a->bottom.text, b->bottom.text);
    return 0;
}

// Original: MAIN.DLL 0x20948d00
// FUNCTION: MAIN 0x20948d00
void NormalizeWinds(WindControls* controls)
{
    WindLayer* layer = controls->layers;
    int foundNext = 0;
    int aboveSurface;
    unsigned short index;
    ImportTable.api.link->memory_sort(layer, 3, sizeof(WindLayer), CompareWinds);
    aboveSurface = 0;
    index = 1;
    do {
        if (layer->enabled == 1) {
            unsigned short bottom, top;
            WindLayer* next;
            unsigned short i;

            ImportTable.numeric.link->parseValue(layer->bottom.text, 0x38, &bottom);
            ImportTable.numeric.link->parseValue(layer->top.text, 0x38, &top);
            next = layer;
            if (!aboveSurface && controls->surfaceEnabled == 1) {
                unsigned short depth;
                ImportTable.numeric.link->parseValue(controls->depth.text, 0x38, &depth);
                if (top <= depth) {
                    layer->enabled = 0;
                    goto advance; // Retail skips the next-layer search at 0x20948d99.
                }
                if (bottom < depth) {
                    ++depth;
                    ImportTable.numeric.link->formatValue(&depth, 0x38, layer->bottom.text);
                }
                aboveSurface = 1;
            }
            for (i = index; i < 3; ++i) {
                ++next;
                if (next->enabled == 1) {
                    unsigned short nextBottom, nextTop;
                    ImportTable.numeric.link->parseValue(next->bottom.text, 0x38, &nextBottom);
                    if (nextBottom < top) {
                        ImportTable.numeric.link->parseValue(next->top.text, 0x38, &nextTop);
                        if (nextTop <= top) {
                            next->enabled = 0;
                        } else {
                            ++top;
                            ImportTable.numeric.link->formatValue(&top, 0x38, next->bottom.text);
                        }
                    }
                    foundNext = 1;
                    break;
                }
            }
            if (!foundNext)
                return;
        }
    advance:
        ++index;
        ++layer;
    } while ((unsigned short)(index - 1) < 2);
}

// Original: MAIN.DLL 0x20948e80
// FUNCTION: MAIN 0x20948e80
int ConvertToMillibars(void* dialog)
{
    WeatherDialog* weather = (WeatherDialog*)dialog;
    unsigned short pressure;
    ImportTable.numeric.link->parseValue(weather->temperature.inches.text, 0x24, &pressure);
    ImportTable.numeric.link->formatValue(&pressure, 0x25, weather->temperature.millibars.text);
    return 0;
}

// Original: MAIN.DLL 0x20948ec0
// FUNCTION: MAIN 0x20948ec0
int ConvertToInches(void* dialog)
{
    WeatherDialog* weather = (WeatherDialog*)dialog;
    unsigned short pressure;
    ImportTable.numeric.link->parseValue(weather->temperature.millibars.text, 0x25, &pressure);
    ImportTable.numeric.link->formatValue(&pressure, 0x24, weather->temperature.inches.text);
    return 0;
}

// Original: MAIN.DLL 0x20948f00
// FUNCTION: MAIN 0x20948f00
int ChangeCloudType(void* dialog)
{
    WeatherDialog* weather = (WeatherDialog*)dialog;
    unsigned short bottom, top;
    g_cloud = &g_weather.clouds.layers[(unsigned short)weather->clouds.selected];
    ImportTable.numeric.link->parseValue(g_cloud->bottom.text, 0x38, &bottom);
    if (bottom > g_cloudLimits[g_cloud->type].maxBottom)
        bottom = g_cloudLimits[g_cloud->type].maxBottom;
    else if (bottom < g_cloudLimits[g_cloud->type].minBottom)
        bottom = g_cloudLimits[g_cloud->type].minBottom;
    top = g_cloudLimits[g_cloud->type].minDepth + bottom;
    ImportTable.numeric.link->formatValue(&bottom, 0x38, g_cloud->bottom.text);
    ImportTable.numeric.link->formatValue(&top, 0x38, g_cloud->top.text);
    ImportTable.api.link->memory_copy(g_cloud->deviation.text, "0000", 5);
    g_cloud->character = g_cloudLimits[g_cloud->type].character;
    if (g_cloud->type == 10) {
        g_cloud->cover = g_cloudLimits[10].unknown0a;
        g_cloud->turbulence = g_cloudLimits[g_cloud->type].maxTurbulence;
    } else {
        g_cloud->cover = g_cloudLimits[g_cloud->type].cover;
        g_cloud->turbulence = g_cloudLimits[g_cloud->type].minTurbulence;
    }
    g_cloudFlags[g_weather.clouds.selected] |= g_cloudLimits[g_cloud->type].flags;
    return 0;
}

// Original: MAIN.DLL 0x20949080
// FUNCTION: MAIN 0x20949080
int CompareTemperatures(void* first, void* second)
{
    TemperatureLayer* a = (TemperatureLayer*)first;
    TemperatureLayer* b = (TemperatureLayer*)second;
    if (a->enabled == 1 && b->enabled == 1)
        return CompareAltitudes(a->altitude.text, b->altitude.text);
    if (a->enabled == 1 && b->enabled == 0)
        return -1;
    if (a->enabled == 0 && b->enabled == 1)
        return 1;
    return 1;
}
