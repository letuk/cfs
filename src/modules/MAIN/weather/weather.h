#ifndef MAIN_WEATHER_H
#define MAIN_WEATHER_H

#include "module/functions.h"
#include "module/dialogs.h"

#ifdef __cplusplus
extern "C" {
#endif

// Further values of the field status, see DialogError.
#define WEATHER_ERROR_THUNDERSTORM 0x1008 // Several cloud layers without a thunderstorm
#define WEATHER_ERROR_TEMPERATURE_SPACING 0x100e // Temperature layers less than 100 m apart

struct WeatherPreset {
    int unknown00[5];
    int clouds;
    int visibility;
    int wind;
};

typedef struct WeatherArea {
    CLOUDS_DEF* clouds;
    CLOUDS51_DEF* details;
    TEMP_PRES_DEF* temperature;
    VISIBDEF* visibility;
    WINDS_DEF* winds;
    unsigned short autoClouds;
    unsigned short autoWinds;
    char* name;
} WeatherArea;

typedef struct CloudLayer {
    DialogEdit bottom;
    DialogEdit top;
    DialogEdit deviation;
    unsigned short cover;
    int type;
    int unknown44;
    int turbulence;
    int unknown4c;
    int character;
    int enabled;
} CloudLayer;

typedef struct WindLayer {
    DialogEdit bottom;
    DialogEdit top;
    DialogEdit speed;
    DialogEdit direction;
    int unknown50;
    int type;
    int unknown58;
    int turbulence;
    int enabled;
} WindLayer;

typedef struct TemperatureLayer {
    DialogEdit altitude;
    DialogEdit temperature;
    int enabled;
} TemperatureLayer;

typedef struct CloudControls {
    int unknown00;
    int selected;
    CloudLayer layers[3];
    unsigned short unknown110[22];
    int (*changeType)(void*);
    int visibility;
} CloudControls;

typedef struct WindControls {
    int unknown00;
    int selected;
    WindLayer layers[3];
    int unknown134[3];
    int surfaceEnabled;
    DialogEdit depth;
    DialogEdit speed;
    DialogEdit direction;
    int unknown180;
    int type;
    int unknown188;
    int turbulence;
} WindControls;

typedef struct TemperatureControls {
    int unknown00;
    int selected;
    TemperatureLayer layers[4];
    int unknownb8;
    int variation;
    DialogEdit range;
    int unknownd4;
    int drift;
    DialogEdit millibars;
    DialogEdit inches;
    int (*toMillibars)(void*);
    int (*toInches)(void*);
    int (*addLayer)(void*);
    int (*removeLayer)(void*);
    int page;
} TemperatureControls;

typedef struct WeatherDialog {
    int result;
    int (*validate)(void*);
    char* name;
    int area;
    int units;
    int autoClouds;
    int autoWinds;
    CloudControls clouds;
    WindControls winds;
    TemperatureControls temperature;
} WeatherDialog;

typedef struct SimpleWeather {
    int result;
    int (*accept)(void*);
    char* name;
    int autoClouds;
    int autoWinds;
    int clouds;
    int visibility;
    int wind;
} SimpleWeather;

typedef struct CloudLimits {
    unsigned short minBottom;
    unsigned short maxBottom;
    unsigned short minDepth;
    unsigned short maxDepth;
    unsigned short cover;
    unsigned short unknown0a;
    unsigned short maxDeviation;
    unsigned short minTurbulence;
    unsigned short maxTurbulence;
    unsigned short character;
    unsigned short flags;
} CloudLimits;

typedef struct CloudPreset {
    unsigned short bottom;
    unsigned short top;
    unsigned short deviation;
} CloudPreset;

typedef char CheckWeatherLayout[
    sizeof(WeatherArea) == 0x1c && sizeof(DialogEdit) == 0x14 &&
    sizeof(CloudLayer) == 0x58 && sizeof(WindLayer) == 0x64 &&
    sizeof(TemperatureLayer) == 0x2c && sizeof(CloudLimits) == 0x16 &&
    offsetof(CloudControls, visibility) == 0x140 &&
    offsetof(WindControls, surfaceEnabled) == 0x140 &&
    offsetof(TemperatureControls, page) == 0x114 &&
    offsetof(WeatherDialog, clouds) == 0x1c &&
    offsetof(WeatherDialog, winds) == 0x160 &&
    offsetof(WeatherDialog, temperature) == 0x2f0 ? 1 : -1];

extern WeatherArea g_weatherAreas[3];
extern WeatherArea* g_weatherArea;
extern WeatherDialog g_weather;
extern SimpleWeather g_simpleWeather;
extern CloudControls* g_clouds;
extern WindControls* g_winds;
extern TemperatureControls* g_temperatures;
extern CloudLayer* g_cloud;
extern WindLayer* g_wind;
extern TemperatureLayer* g_temperature;
extern unsigned short g_cloudBottoms[4];
extern unsigned short* g_cloudBottom;
extern unsigned short g_temperatureRange;
extern CloudLimits g_cloudLimits[11];
extern unsigned short g_cloudFlags[3];
extern unsigned short g_visibility[22];
extern unsigned short g_windSpeeds[4];
extern CloudPreset g_cloudPresets[5];
extern unsigned short g_presetCover[5];
extern char g_weatherText[42][8];

int ValidateWeather(void* dialog);
int AddWeatherLayer(void* dialog);
int RemoveWeatherLayer(void* dialog);
int CompareAltitudes(const char* first, const char* second);
int CheckTemperatureSpacing(WeatherDialog* dialog);
int CompareWinds(void* first, void* second);
void NormalizeWinds(WindControls* controls);
int ConvertToMillibars(void* dialog);
int ConvertToInches(void* dialog);
int ChangeCloudType(void* dialog);
int CompareTemperatures(void* first, void* second);

#ifdef __cplusplus
}
#endif

#endif
