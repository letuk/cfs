#include "weather/weather.h"
#include "adventure/program.h"
#include "interpreter/interpreter.h"
#include "module/imports.h"
#include "positions/coordinates.h"

#define FIRST_WEATHER_OPCODE 0x1a
#define WEATHER_STATEMENTS 7

#define METERS_PER_FOOT 0.3048
#define METERS_PER_MILE 1609.344
#define UNITS_PER_DEGREE (65536.0 / 360.0)
#define UNITS_PER_CELSIUS 256.0
#define PRESSURE_PER_INCH 541.824 // Sixteenths of a millibar
#define SPEED_UNITS 132.0 // Area speed per mile per hour

#define MAX_LAYER 0x7fff // Layers have the numbers 1 to 0x7fff
#define MAX_ALTITUDE 30488 // Meters
#define NO_ALTITUDE (-9999)
#define MIN_TEMPERATURE_DISTANCE 100 // Meters

#define THUNDERSTORM 10
#define CLOUD_TYPES 11

#define STANDARD_PRESSURE 0x3f53 // 1013.2 millibars
#define UNLIMITED_VISIBILITY 32000

#define COUNT_OF(array) (sizeof(array) / sizeof((array)[0]))

typedef struct CloudLimits {
    unsigned short minBottom; // Meters
    unsigned short maxBottom;
    unsigned short minThickness;
    unsigned short maxThickness;
    unsigned short minCover; // Not used
    unsigned short maxCover; // Not used
    unsigned short minTurbulence;
    unsigned short maxTurbulence;
    unsigned short maxDeviation;
} CloudLimits;

void SetArea(void);
void SetAreaCourse(void);
void SetCloudLayer(void);
void SetWindLayer(void);
void SetTemperatureLayer(void);
void SetPressure(void);
void SetVisibility(void);
int RemoveCloudLayer(int layer);
int RemoveWindLayer(int layer);
int RemoveTemperatureLayer(int layer);

// GLOBAL: ADVDRV 0x2061b200
void (*g_weatherStatements[WEATHER_STATEMENTS])(void) = {
    SetArea,
    SetAreaCourse,
    SetCloudLayer,
    SetWindLayer,
    SetTemperatureLayer,
    SetPressure,
    SetVisibility,
};

// GLOBAL: ADVDRV 0x2061b220
CloudLimits g_cloudLimits[CLOUD_TYPES] = {
    { 100, 14000, 3, 10000, 0, 8, 0, 255, 200 },
    { 4800, 14000, 3, 100, 0, 2, 0, 18, 0 },
    { 4800, 14000, 3, 5, 7, 8, 0, 18, 0 },
    { 4800, 14000, 5, 300, 2, 6, 36, 109, 0 },
    { 1800, 7000, 15, 300, 7, 8, 0, 18, 0 },
    { 1800, 7000, 30, 1000, 2, 6, 36, 109, 0 },
    { 100, 1500, 100, 1000, 2, 8, 36, 109, 100 },
    { 100, 1500, 300, 1200, 6, 8, 0, 18, 20 },
    { 100, 1500, 30, 600, 4, 8, 0, 18, 20 },
    { 100, 1500, 100, 5000, 2, 8, 36, 109, 200 },
    { 100, 6000, 1500, 9000, 0, 2, 146, 255, 200 },
};

// Hundredths of a mile that the simulator can show
// GLOBAL: ADVDRV 0x2061b2e8
unsigned short g_visibilities[] = {
    6, 13, 25, 37, 50, 75, 100, 150, 200, 300, 400, 500, 700, 1000, 1500, 2000, 3000, 4000, 32000,
};

// GLOBAL: ADVDRV 0x2061b310
unsigned short g_cloudCover[] = { 0x0000, 0x2000, 0x4000, 0x6000, 0x8000, 0xa000, 0xc000, 0xe000, 0xffff };

// GLOBAL: ADVDRV 0x2061b328
unsigned short g_thunderstormCover[] = { 0x5555, 0xaaaa, 0xffff };

// No code uses these 8 bytes in front of the static variables. The type is a guess.
// GLOBAL: ADVDRV 0x2061ba30
double g_unusedA30 = 0.0;

// Numbers that the program gave to the layers of the area, or zero.
// GLOBAL: ADVDRV 0x2061ba38
static unsigned short g_lowCloudId = 0;
// GLOBAL: ADVDRV 0x2061ba3c
static unsigned short g_thunderstormId = 0;
// GLOBAL: ADVDRV 0x2061ba40
static unsigned short g_highCloudId = 0;
// GLOBAL: ADVDRV 0x2061ba44
static unsigned short g_highTemperatureId = 0;
// GLOBAL: ADVDRV 0x2061ba48
static unsigned short g_middleTemperatureId = 0;
// GLOBAL: ADVDRV 0x2061ba4c
static unsigned short g_lowTemperatureId = 0;
// GLOBAL: ADVDRV 0x2061ba50
static unsigned short g_surfaceTemperatureId = 0;
// GLOBAL: ADVDRV 0x2061ba54
static unsigned short g_highWindId = 0;
// GLOBAL: ADVDRV 0x2061ba58
static unsigned short g_middleWindId = 0;
// GLOBAL: ADVDRV 0x2061ba5c
static unsigned short g_lowWindId = 0;
// GLOBAL: ADVDRV 0x2061ba60
static unsigned short g_surfaceWindId = 0;

// Handles the statements 0x1a to 0x20, which describe one area with its own weather.
// Original: ADVDRV.DLL 0x20615ec0
// FUNCTION: ADVDRV 0x20615ec0
void SetWeather(void)
{
    unsigned char statement = g_next[-1] - FIRST_WEATHER_OPCODE;

    if (statement >= WEATHER_STATEMENTS)
        InvalidProgram();
    else
        g_weatherStatements[statement]();
}

// Name, start and end of the area. The rest gets the values of an area without weather.
// Original: ADVDRV.DLL 0x20615ef0
// FUNCTION: ADVDRV 0x20615ef0
void SetArea(void)
{
    double value;
    SIF48 latitude;
    ANGL48 longitude;

    ImportTable.api.link->string_copy(ImportTable.global.state->local1_area_def.local_name, g_next);
    g_next += ImportTable.api.link->string_length(g_next) + 1;
    value = EvaluateNumber();
    SetLatitude(value, &latitude);
    ImportTable.global.state->local1_area_def.local_begin_lat.i = latitude.i;
    ImportTable.global.state->local1_area_def.local_begin_lat.f = latitude.f;
    value = EvaluateNumber();
    SetLongitude(value, &longitude);
    ImportTable.global.state->local1_area_def.local_begin_lon.hi = longitude.hi;
    ImportTable.global.state->local1_area_def.local_begin_lon.lo = longitude.lo;
    value = EvaluateNumber();
    SetLatitude(value, &latitude);
    ImportTable.global.state->local1_area_def.local_end_lat.i = latitude.i;
    ImportTable.global.state->local1_area_def.local_end_lat.f = latitude.f;
    value = EvaluateNumber();
    SetLongitude(value, &longitude);
    ImportTable.global.state->local1_area_def.local_end_lon.hi = longitude.hi;
    ImportTable.global.state->local1_area_def.local_end_lon.lo = longitude.lo;

    ImportTable.global.state->local1_area_def.local_width = 0;
    ImportTable.global.state->local1_area_def.local_transition = 0;
    ImportTable.global.state->local1_area_def.local_course = 0;
    ImportTable.global.state->local1_area_def.local_speed = 0;
    ImportTable.global.state->local1_clouds.up_cloud_top = 0;
    ImportTable.global.state->local1_clouds.up_cloud_bot = 0;
    ImportTable.global.state->local1_clouds.up_cloud_cover = 0;
    ImportTable.global.state->local1_clouds.up_cloud_dev = 0;
    ImportTable.global.state->local1_clouds.low_cloud_top = 0;
    ImportTable.global.state->local1_clouds.low_cloud_bot = 0;
    ImportTable.global.state->local1_clouds.low_cloud_cover = 0;
    ImportTable.global.state->local1_clouds.low_cloud_dev = 0;
    ImportTable.global.state->local1_clouds.thunder_top = 0;
    ImportTable.global.state->local1_clouds.thunder_bot = 0;
    ImportTable.global.state->local1_clouds.thunder_cover = 0;
    ImportTable.global.state->local1_clouds.thunder_dev = 0;
    ImportTable.global.state->local1_winds.wnd_up_top = 0;
    ImportTable.global.state->local1_winds.wnd_up_bot = 0;
    ImportTable.global.state->local1_winds.wnd_up_vel = 0;
    ImportTable.global.state->local1_winds.wnd_up_dir = 0;
    ImportTable.global.state->local1_winds.wnd_up_turb = 0;
    ImportTable.global.state->local1_winds.wnd_up_type = 0;
    ImportTable.global.state->local1_winds.wnd_mid_top = 0;
    ImportTable.global.state->local1_winds.wnd_mid_bot = 0;
    ImportTable.global.state->local1_winds.wnd_mid_vel = 0;
    ImportTable.global.state->local1_winds.wnd_mid_dir = 0;
    ImportTable.global.state->local1_winds.wnd_mid_turb = 0;
    ImportTable.global.state->local1_winds.wnd_mid_type = 0;
    ImportTable.global.state->local1_winds.wnd_low_top = 0;
    ImportTable.global.state->local1_winds.wnd_low_bot = 0;
    ImportTable.global.state->local1_winds.wnd_low_vel = 0;
    ImportTable.global.state->local1_winds.wnd_low_dir = 0;
    ImportTable.global.state->local1_winds.wnd_low_turb = 0;
    ImportTable.global.state->local1_winds.wnd_low_type = 0;
    ImportTable.global.state->local1_winds.wnd_surf_depth = 0;
    ImportTable.global.state->local1_winds.wnd_surf_vel = 0;
    ImportTable.global.state->local1_winds.wnd_surf_dir = 0;
    ImportTable.global.state->local1_winds.wnd_surf_turb = 0;
    ImportTable.global.state->local1_winds.wnd_surf_type = 0;
    ImportTable.global.state->local1_temp_pres.tmp_up_alt = NO_ALTITUDE;
    ImportTable.global.state->local1_temp_pres.tmp_up_temp = 0;
    ImportTable.global.state->local1_temp_pres.tmp_mid_alt = NO_ALTITUDE;
    ImportTable.global.state->local1_temp_pres.tmp_mid_temp = 0;
    ImportTable.global.state->local1_temp_pres.tmp_low_alt = NO_ALTITUDE;
    ImportTable.global.state->local1_temp_pres.tmp_low_temp = 0;
    ImportTable.global.state->local1_temp_pres.tmp_surf_alt = NO_ALTITUDE;
    ImportTable.global.state->local1_temp_pres.tmp_surf_temp = 0;
    ImportTable.global.state->local1_temp_pres.barom_pressure = STANDARD_PRESSURE;
    ImportTable.global.state->local1_temp_pres.barom_drift = 0;
    ImportTable.global.state->local1_clouds_51.up_cloud_type = 0;
    ImportTable.global.state->local1_clouds_51.up_charact = 0;
    ImportTable.global.state->local1_clouds_51.up_turb = 0;
    ImportTable.global.state->local1_clouds_51.low_cloud_type = 0;
    ImportTable.global.state->local1_clouds_51.low_charact = 0;
    ImportTable.global.state->local1_clouds_51.low_turb = 0;
    ImportTable.global.state->local1_clouds_51.thunder_cloud_type = 0;
    ImportTable.global.state->local1_clouds_51.thunder_charact = 0;
    ImportTable.global.state->local1_clouds_51.thunder_turb = 0;
    ImportTable.global.state->local1_visib.visib = UNLIMITED_VISIBILITY;

    g_highCloudId = 0;
    g_lowCloudId = 0;
    g_thunderstormId = 0;
    g_highTemperatureId = 0;
    g_middleTemperatureId = 0;
    g_lowTemperatureId = 0;
    g_surfaceTemperatureId = 0;
    g_highWindId = 0;
    g_middleWindId = 0;
    g_lowWindId = 0;
    g_surfaceWindId = 0;

    ImportTable.global.state->local1_area_def.local_active = TRUE;
}

// Reconstruction-only
static __inline double Limit(double value, double minimum, double maximum)
{
    if (value > maximum)
        value = maximum;
    else if (value < minimum)
        value = minimum;
    return value;
}

// Width, transition, course and speed of the area
// Original: ADVDRV.DLL 0x20616390
// FUNCTION: ADVDRV 0x20616390
void SetAreaCourse(void)
{
    if (!ImportTable.global.state->local1_area_def.local_active) {
        EvaluateInteger();
        EvaluateInteger();
        EvaluateInteger();
        EvaluateInteger();
        return;
    }
    ImportTable.global.state->local1_area_def.local_width =
        ImportTable.utility.link->roundToUnsigned(Limit(EvaluateNumber(), 0.0, 2000.0) * METERS_PER_MILE);
    ImportTable.global.state->local1_area_def.local_transition =
        ImportTable.utility.link->roundToUnsigned(Limit(EvaluateNumber(), 0.0, 99.0) * METERS_PER_MILE);
    ImportTable.global.state->local1_area_def.local_course =
        (unsigned short)ImportTable.utility.link->roundToUnsigned(Limit(EvaluateNumber(), 0.0, 360.0) * UNITS_PER_DEGREE);
    ImportTable.global.state->local1_area_def.local_speed =
        (unsigned short)ImportTable.utility.link->roundToUnsigned(Limit(EvaluateNumber(), 0.0, 99.0) * SPEED_UNITS);
}

// Defines, replaces or removes a cloud layer. The area holds one thunderstorm and two other
// layers, sorted by their altitude. A layer that overlaps its old version is ignored.
// Original: ADVDRV.DLL 0x20616510
// FUNCTION: ADVDRV 0x20616510
void SetCloudLayer(void)
{
    unsigned short layer;
    int isPresent;
    unsigned short bottom;
    unsigned short top;
    unsigned short type;
    unsigned short cover;
    unsigned short turbulence;
    unsigned short deviation;
    unsigned short icing;
    int hasIcing;
    unsigned short maxCover;
    const CloudLimits* limits;
    unsigned short oldLayer;
    unsigned short oldTop;
    unsigned short oldBottom;
    unsigned short oldCover;
    unsigned short oldDeviation;
    unsigned short oldType;
    unsigned short oldIcing;
    unsigned short oldTurbulence;

    layer = (unsigned short)EvaluateInteger();
    isPresent = ReadByte();
    if (isPresent) {
        bottom = (unsigned short)ImportTable.utility.link->roundToUnsigned(EvaluateNumber() * METERS_PER_FOOT);
        top = (unsigned short)ImportTable.utility.link->roundToUnsigned(EvaluateNumber() * METERS_PER_FOOT);
        type = ReadByte();
        cover = (unsigned short)EvaluateInteger();
        turbulence = (unsigned short)EvaluateInteger();
        deviation = (unsigned short)EvaluateInteger();
        hasIcing = (unsigned short)EvaluateInteger();
    }
    if (!ImportTable.global.state->local1_area_def.local_active || layer > MAX_LAYER || layer < 1)
        return;
    if (!isPresent) {
        RemoveCloudLayer(layer);
        return;
    }

    if (type > THUNDERSTORM)
        type = 0;
    limits = &g_cloudLimits[type];
    if (bottom > limits->maxBottom)
        bottom = limits->maxBottom;
    else if (bottom < limits->minBottom)
        bottom = limits->minBottom;
    if (top < bottom + limits->minThickness)
        top = bottom + limits->minThickness;
    else if (top > bottom + limits->maxThickness)
        top = bottom + limits->maxThickness;
    maxCover = type == THUNDERSTORM ? 2 : 8;
    if (cover > maxCover)
        cover = maxCover;
    if (type == THUNDERSTORM)
        cover = g_thunderstormCover[cover];
    else
        cover = g_cloudCover[cover];
    if (turbulence > limits->maxTurbulence)
        turbulence = limits->maxTurbulence;
    else if (turbulence < limits->minTurbulence)
        turbulence = limits->minTurbulence;
    if (deviation > limits->maxDeviation)
        deviation = limits->maxDeviation;
    icing = 0;
    if (hasIcing)
        icing = 1;

    if (layer == g_thunderstormId && top > ImportTable.global.state->local1_clouds.thunder_bot && bottom < ImportTable.global.state->local1_clouds.thunder_top)
        return;
    if (layer == g_lowCloudId && top > ImportTable.global.state->local1_clouds.low_cloud_bot && bottom < ImportTable.global.state->local1_clouds.low_cloud_top)
        return;
    if (layer == g_highCloudId && top > ImportTable.global.state->local1_clouds.up_cloud_bot && bottom < ImportTable.global.state->local1_clouds.up_cloud_top)
        return;
    if (type == THUNDERSTORM) {
        if (ImportTable.global.state->local1_clouds.thunder_top && layer != g_thunderstormId)
            return;
    } else {
        if (ImportTable.global.state->local1_clouds.up_cloud_top && layer != g_lowCloudId && layer != g_highCloudId)
            return;
    }

    RemoveCloudLayer(layer);
    if (type == THUNDERSTORM) {
        g_thunderstormId = layer;
        ImportTable.global.state->local1_clouds.thunder_top = top;
        ImportTable.global.state->local1_clouds.thunder_bot = bottom;
        ImportTable.global.state->local1_clouds.thunder_cover = cover;
        ImportTable.global.state->local1_clouds.thunder_dev = deviation;
        ImportTable.global.state->local1_clouds_51.thunder_cloud_type = type;
        ImportTable.global.state->local1_clouds_51.thunder_charact = icing;
        ImportTable.global.state->local1_clouds_51.thunder_turb = turbulence;
        return;
    }

    oldBottom = 0;
    if (ImportTable.global.state->local1_clouds.low_cloud_bot) {
        if (bottom > ImportTable.global.state->local1_clouds.low_cloud_bot)
            goto setHighCloud;
        oldLayer = g_lowCloudId;
        oldTop = ImportTable.global.state->local1_clouds.low_cloud_top;
        oldBottom = ImportTable.global.state->local1_clouds.low_cloud_bot;
        oldCover = ImportTable.global.state->local1_clouds.low_cloud_cover;
        oldDeviation = ImportTable.global.state->local1_clouds.low_cloud_dev;
        oldType = ImportTable.global.state->local1_clouds_51.low_cloud_type;
        oldIcing = ImportTable.global.state->local1_clouds_51.low_charact;
        oldTurbulence = ImportTable.global.state->local1_clouds_51.low_turb;
    }
    g_lowCloudId = layer;
    ImportTable.global.state->local1_clouds.low_cloud_top = top;
    ImportTable.global.state->local1_clouds.low_cloud_bot = bottom;
    ImportTable.global.state->local1_clouds.low_cloud_cover = cover;
    ImportTable.global.state->local1_clouds.low_cloud_dev = deviation;
    ImportTable.global.state->local1_clouds_51.low_cloud_type = type;
    ImportTable.global.state->local1_clouds_51.low_charact = icing;
    ImportTable.global.state->local1_clouds_51.low_turb = turbulence;
    if (!oldBottom)
        return;
    layer = oldLayer;
    top = oldTop;
    bottom = oldBottom;
    cover = oldCover;
    deviation = oldDeviation;
    type = oldType;
    icing = oldIcing;
    turbulence = oldTurbulence;

// Retail tests the altitude of the low layer once and jumps over its replacement.
setHighCloud:
    g_highCloudId = layer;
    ImportTable.global.state->local1_clouds.up_cloud_top = top;
    ImportTable.global.state->local1_clouds.up_cloud_bot = bottom;
    ImportTable.global.state->local1_clouds.up_cloud_cover = cover;
    ImportTable.global.state->local1_clouds.up_cloud_dev = deviation;
    ImportTable.global.state->local1_clouds_51.up_cloud_type = type;
    ImportTable.global.state->local1_clouds_51.up_charact = icing;
    ImportTable.global.state->local1_clouds_51.up_turb = turbulence;
}

// Retail defect: after the higher layer moved down, the tests below compare with the new
// numbers. The higher layer therefore stays in both places.
// Original: ADVDRV.DLL 0x20616a10
// FUNCTION: ADVDRV 0x20616a10
int RemoveCloudLayer(int layer)
{
    if (layer == g_thunderstormId) {
        g_thunderstormId = 0;
        ImportTable.global.state->local1_clouds.thunder_top = 0;
        ImportTable.global.state->local1_clouds.thunder_bot = 0;
        ImportTable.global.state->local1_clouds.thunder_cover = 0;
        ImportTable.global.state->local1_clouds.thunder_dev = 0;
        ImportTable.global.state->local1_clouds_51.thunder_cloud_type = 0;
        ImportTable.global.state->local1_clouds_51.thunder_charact = 0;
        ImportTable.global.state->local1_clouds_51.thunder_turb = 0;
        return TRUE;
    }
    if (layer == g_lowCloudId) {
        g_lowCloudId = g_highCloudId;
        ImportTable.global.state->local1_clouds.low_cloud_top = ImportTable.global.state->local1_clouds.up_cloud_top;
        ImportTable.global.state->local1_clouds.low_cloud_bot = ImportTable.global.state->local1_clouds.up_cloud_bot;
        ImportTable.global.state->local1_clouds.low_cloud_cover = ImportTable.global.state->local1_clouds.up_cloud_cover;
        ImportTable.global.state->local1_clouds.low_cloud_dev = ImportTable.global.state->local1_clouds.up_cloud_dev;
        ImportTable.global.state->local1_clouds_51.low_cloud_type = ImportTable.global.state->local1_clouds_51.up_cloud_type;
        ImportTable.global.state->local1_clouds_51.low_charact = ImportTable.global.state->local1_clouds_51.up_charact;
        ImportTable.global.state->local1_clouds_51.low_turb = ImportTable.global.state->local1_clouds_51.up_turb;
    }
    if (layer == g_lowCloudId || layer == g_highCloudId) {
        g_highCloudId = 0;
        ImportTable.global.state->local1_clouds.up_cloud_top = 0;
        ImportTable.global.state->local1_clouds.up_cloud_bot = 0;
        ImportTable.global.state->local1_clouds.up_cloud_cover = 0;
        ImportTable.global.state->local1_clouds.up_cloud_dev = 0;
        ImportTable.global.state->local1_clouds_51.up_cloud_type = 0;
        ImportTable.global.state->local1_clouds_51.up_charact = 0;
        ImportTable.global.state->local1_clouds_51.up_turb = 0;
        return TRUE;
    }
    return FALSE;
}

// Defines, replaces or removes a wind layer. A layer that starts at zero is the surface wind;
// three more are sorted by their altitude.
// Original: ADVDRV.DLL 0x20616bc0
// FUNCTION: ADVDRV 0x20616bc0
void SetWindLayer(void)
{
    unsigned short layer;
    int isPresent;
    unsigned short bottom;
    unsigned short top;
    unsigned short gusty;
    double angle;
    unsigned short speed;
    unsigned short turbulence;
    unsigned short direction;
    unsigned short oldLayer;
    unsigned short oldTop;
    unsigned short oldBottom;
    unsigned short oldSpeed;
    unsigned short oldDirection;
    unsigned short oldTurbulence;
    unsigned short oldGusty;

    layer = (unsigned short)EvaluateInteger();
    isPresent = ReadByte();
    if (isPresent) {
        bottom = (unsigned short)ImportTable.utility.link->roundToUnsigned(EvaluateNumber() * METERS_PER_FOOT);
        top = (unsigned short)ImportTable.utility.link->roundToUnsigned(EvaluateNumber() * METERS_PER_FOOT);
        gusty = ReadByte();
        angle = EvaluateNumber();
        speed = (unsigned short)EvaluateInteger();
        turbulence = (unsigned short)EvaluateInteger();
    }
    if (!ImportTable.global.state->local1_area_def.local_active || layer > MAX_LAYER || layer < 1)
        return;
    if (!isPresent) {
        RemoveWindLayer(layer);
        return;
    }

    if (bottom > MAX_ALTITUDE)
        bottom = MAX_ALTITUDE;
    if (top > MAX_ALTITUDE)
        top = MAX_ALTITUDE;
    else if (top < 1)
        top = 1;
    gusty = gusty != 0;
    if (angle > 360.0 || angle < 0.0)
        angle = 0.0;
    direction = (unsigned short)ImportTable.utility.link->roundToUnsigned(angle * UNITS_PER_DEGREE);
    if (!bottom)
        direction += ImportTable.global.state->magvar;
    if (speed > 199)
        speed = 199;
    if (turbulence > 255)
        turbulence = 255;

    if (layer == g_surfaceWindId && top < ImportTable.global.state->local1_winds.wnd_surf_depth)
        return;
    if (layer == g_lowWindId && top > ImportTable.global.state->local1_winds.wnd_low_bot && bottom < ImportTable.global.state->local1_winds.wnd_low_top)
        return;
    if (layer == g_middleWindId && top > ImportTable.global.state->local1_winds.wnd_mid_bot && bottom < ImportTable.global.state->local1_winds.wnd_mid_top)
        return;
    if (layer == g_highWindId && top > ImportTable.global.state->local1_winds.wnd_up_bot && bottom < ImportTable.global.state->local1_winds.wnd_up_top)
        return;
    if (!bottom) {
        if (ImportTable.global.state->local1_winds.wnd_surf_depth && layer != g_surfaceWindId)
            return;
    } else {
        if (ImportTable.global.state->local1_winds.wnd_up_top && layer != g_lowWindId && layer != g_middleWindId && layer != g_highWindId)
            return;
    }

    RemoveWindLayer(layer);
    if (!bottom) {
        g_surfaceWindId = layer;
        ImportTable.global.state->local1_winds.wnd_surf_depth = top;
        ImportTable.global.state->local1_winds.wnd_surf_vel = speed;
        ImportTable.global.state->local1_winds.wnd_surf_dir = direction;
        ImportTable.global.state->local1_winds.wnd_surf_turb = turbulence;
        ImportTable.global.state->local1_winds.wnd_surf_type = gusty;
        return;
    }

    // Retail tests the altitude of each layer once and jumps over its replacement.
    oldBottom = 0;
    if (ImportTable.global.state->local1_winds.wnd_low_bot) {
        if (bottom > ImportTable.global.state->local1_winds.wnd_low_bot)
            goto setMiddleWind;
        oldLayer = g_lowWindId;
        oldTop = ImportTable.global.state->local1_winds.wnd_low_top;
        oldBottom = ImportTable.global.state->local1_winds.wnd_low_bot;
        oldSpeed = ImportTable.global.state->local1_winds.wnd_low_vel;
        oldDirection = ImportTable.global.state->local1_winds.wnd_low_dir;
        oldTurbulence = ImportTable.global.state->local1_winds.wnd_low_turb;
        oldGusty = ImportTable.global.state->local1_winds.wnd_low_type;
    }
    g_lowWindId = layer;
    ImportTable.global.state->local1_winds.wnd_low_top = top;
    ImportTable.global.state->local1_winds.wnd_low_bot = bottom;
    ImportTable.global.state->local1_winds.wnd_low_vel = speed;
    ImportTable.global.state->local1_winds.wnd_low_dir = direction;
    ImportTable.global.state->local1_winds.wnd_low_turb = turbulence;
    ImportTable.global.state->local1_winds.wnd_low_type = gusty;
    if (!oldBottom)
        return;
    layer = oldLayer;
    top = oldTop;
    speed = oldSpeed;
    direction = oldDirection;
    turbulence = oldTurbulence;
    gusty = oldGusty;
    // Retail defect: the bottom of the old layer is not taken over here.

setMiddleWind:
    oldBottom = 0;
    if (ImportTable.global.state->local1_winds.wnd_mid_bot) {
        if (bottom > ImportTable.global.state->local1_winds.wnd_mid_bot)
            goto setHighWind;
        oldLayer = g_middleWindId;
        oldTop = ImportTable.global.state->local1_winds.wnd_mid_top;
        oldBottom = ImportTable.global.state->local1_winds.wnd_mid_bot;
        oldSpeed = ImportTable.global.state->local1_winds.wnd_mid_vel;
        oldDirection = ImportTable.global.state->local1_winds.wnd_mid_dir;
        oldTurbulence = ImportTable.global.state->local1_winds.wnd_mid_turb;
        oldGusty = ImportTable.global.state->local1_winds.wnd_mid_type;
    }
    g_middleWindId = layer;
    ImportTable.global.state->local1_winds.wnd_mid_top = top;
    ImportTable.global.state->local1_winds.wnd_mid_bot = bottom;
    ImportTable.global.state->local1_winds.wnd_mid_vel = speed;
    ImportTable.global.state->local1_winds.wnd_mid_dir = direction;
    ImportTable.global.state->local1_winds.wnd_mid_turb = turbulence;
    ImportTable.global.state->local1_winds.wnd_mid_type = gusty;
    if (!oldBottom)
        return;
    layer = oldLayer;
    top = oldTop;
    bottom = oldBottom;
    direction = oldDirection;
    speed = oldSpeed;
    turbulence = oldTurbulence;
    gusty = oldGusty;

setHighWind:
    g_highWindId = layer;
    ImportTable.global.state->local1_winds.wnd_up_top = top;
    ImportTable.global.state->local1_winds.wnd_up_bot = bottom;
    ImportTable.global.state->local1_winds.wnd_up_vel = speed;
    ImportTable.global.state->local1_winds.wnd_up_dir = direction;
    ImportTable.global.state->local1_winds.wnd_up_turb = turbulence;
    ImportTable.global.state->local1_winds.wnd_up_type = gusty;
}

// Has the same defect as RemoveCloudLayer.
// Original: ADVDRV.DLL 0x206170e0
// FUNCTION: ADVDRV 0x206170e0
int RemoveWindLayer(int layer)
{
    if (layer == g_surfaceWindId) {
        g_surfaceWindId = 0;
        ImportTable.global.state->local1_winds.wnd_surf_depth = 0;
        ImportTable.global.state->local1_winds.wnd_surf_vel = 0;
        ImportTable.global.state->local1_winds.wnd_surf_dir = 0;
        ImportTable.global.state->local1_winds.wnd_surf_turb = 0;
        ImportTable.global.state->local1_winds.wnd_surf_type = 0;
        return TRUE;
    }
    if (layer == g_lowWindId) {
        g_lowWindId = g_middleWindId;
        ImportTable.global.state->local1_winds.wnd_low_top = ImportTable.global.state->local1_winds.wnd_mid_top;
        ImportTable.global.state->local1_winds.wnd_low_bot = ImportTable.global.state->local1_winds.wnd_mid_bot;
        ImportTable.global.state->local1_winds.wnd_low_vel = ImportTable.global.state->local1_winds.wnd_mid_vel;
        ImportTable.global.state->local1_winds.wnd_low_dir = ImportTable.global.state->local1_winds.wnd_mid_dir;
        ImportTable.global.state->local1_winds.wnd_low_turb = ImportTable.global.state->local1_winds.wnd_mid_turb;
        ImportTable.global.state->local1_winds.wnd_low_type = ImportTable.global.state->local1_winds.wnd_mid_type;
    }
    if (layer == g_lowWindId || layer == g_middleWindId) {
        g_middleWindId = g_highWindId;
        ImportTable.global.state->local1_winds.wnd_mid_top = ImportTable.global.state->local1_winds.wnd_up_top;
        ImportTable.global.state->local1_winds.wnd_mid_bot = ImportTable.global.state->local1_winds.wnd_up_bot;
        ImportTable.global.state->local1_winds.wnd_mid_vel = ImportTable.global.state->local1_winds.wnd_up_vel;
        ImportTable.global.state->local1_winds.wnd_mid_dir = ImportTable.global.state->local1_winds.wnd_up_dir;
        ImportTable.global.state->local1_winds.wnd_mid_turb = ImportTable.global.state->local1_winds.wnd_up_turb;
        ImportTable.global.state->local1_winds.wnd_mid_type = ImportTable.global.state->local1_winds.wnd_up_type;
    }
    if (layer == g_lowWindId || layer == g_middleWindId || layer == g_highWindId) {
        g_highWindId = 0;
        ImportTable.global.state->local1_winds.wnd_up_top = 0;
        ImportTable.global.state->local1_winds.wnd_up_bot = 0;
        ImportTable.global.state->local1_winds.wnd_up_vel = 0;
        ImportTable.global.state->local1_winds.wnd_up_dir = 0;
        ImportTable.global.state->local1_winds.wnd_up_turb = 0;
        ImportTable.global.state->local1_winds.wnd_up_type = 0;
        return TRUE;
    }
    return FALSE;
}

#define ALTITUDE_DISTANCE(a, b) ((a) > (b) ? (a) - (b) : (b) - (a))

// Defines, replaces or removes a temperature layer. The area holds four, sorted by altitude.
// The daily variation applies to all of them.
// Original: ADVDRV.DLL 0x20617310
// FUNCTION: ADVDRV 0x20617310
void SetTemperatureLayer(void)
{
    unsigned short layer;
    int isPresent;
    short altitude;
    short temperature;
    unsigned short range;
    unsigned short varies;
    unsigned short oldLayer;
    short oldAltitude;
    unsigned short oldTemperature;

    layer = (unsigned short)EvaluateInteger();
    isPresent = ReadByte();
    if (isPresent) {
        altitude = (short)ImportTable.utility.link->roundToInteger(EvaluateNumber() * METERS_PER_FOOT);
        temperature = (short)ImportTable.utility.link->roundToInteger(EvaluateNumber() * UNITS_PER_CELSIUS);
        range = (unsigned short)ImportTable.utility.link->roundToUnsigned(EvaluateNumber() * UNITS_PER_CELSIUS);
    }
    if (!ImportTable.global.state->local1_area_def.local_active || layer > MAX_LAYER || layer < 1)
        return;
    if (!isPresent) {
        RemoveTemperatureLayer(layer);
        return;
    }

    if (altitude > MAX_ALTITUDE)
        altitude = MAX_ALTITUDE;
    else if (altitude < 0)
        altitude = 0;
    if (temperature > 75 * 256)
        temperature = 75 * 256;
    else if (temperature < -95 * 256)
        temperature = -95 * 256;
    if (range > 20 * 256)
        range = 20 * 256;
    varies = range != 0;

    if (layer == g_surfaceTemperatureId && ImportTable.global.state->local1_temp_pres.tmp_surf_alt != NO_ALTITUDE &&
        ALTITUDE_DISTANCE(altitude, ImportTable.global.state->local1_temp_pres.tmp_surf_alt) >= MIN_TEMPERATURE_DISTANCE)
        return;
    if (layer == g_lowTemperatureId && ImportTable.global.state->local1_temp_pres.tmp_low_alt != NO_ALTITUDE &&
        ALTITUDE_DISTANCE(altitude, ImportTable.global.state->local1_temp_pres.tmp_low_alt) >= MIN_TEMPERATURE_DISTANCE)
        return;
    if (layer == g_middleTemperatureId && ImportTable.global.state->local1_temp_pres.tmp_mid_alt != NO_ALTITUDE &&
        ALTITUDE_DISTANCE(altitude, ImportTable.global.state->local1_temp_pres.tmp_mid_alt) >= MIN_TEMPERATURE_DISTANCE)
        return;
    if (layer == g_highTemperatureId && ImportTable.global.state->local1_temp_pres.tmp_up_alt != NO_ALTITUDE &&
        ALTITUDE_DISTANCE(altitude, ImportTable.global.state->local1_temp_pres.tmp_up_alt) >= MIN_TEMPERATURE_DISTANCE)
        return;
    if (ImportTable.global.state->local1_temp_pres.tmp_up_alt != NO_ALTITUDE && layer != g_surfaceTemperatureId &&
        layer != g_lowTemperatureId && layer != g_middleTemperatureId && layer != g_highTemperatureId)
        return;

    RemoveTemperatureLayer(layer);
    oldAltitude = NO_ALTITUDE;
    // Retail tests the altitude of each layer once and jumps over its replacement.
    if (ImportTable.global.state->local1_temp_pres.tmp_surf_alt != NO_ALTITUDE) {
        if (altitude > ImportTable.global.state->local1_temp_pres.tmp_surf_alt)
            goto setLowTemperature;
        oldLayer = g_surfaceTemperatureId;
        oldAltitude = ImportTable.global.state->local1_temp_pres.tmp_surf_alt;
        oldTemperature = ImportTable.global.state->local1_temp_pres.tmp_surf_temp;
    }
    g_surfaceTemperatureId = layer;
    ImportTable.global.state->local1_temp_pres.tmp_surf_alt = altitude;
    ImportTable.global.state->local1_temp_pres.tmp_surf_temp = temperature;
    if (oldAltitude == NO_ALTITUDE)
        goto setRange;
    layer = oldLayer;
    altitude = oldAltitude;
    temperature = oldTemperature;
    oldAltitude = NO_ALTITUDE;

setLowTemperature:
    if (ImportTable.global.state->local1_temp_pres.tmp_low_alt != NO_ALTITUDE) {
        if (altitude > ImportTable.global.state->local1_temp_pres.tmp_low_alt)
            goto setMiddleTemperature;
        oldLayer = g_lowTemperatureId;
        oldAltitude = ImportTable.global.state->local1_temp_pres.tmp_low_alt;
        oldTemperature = ImportTable.global.state->local1_temp_pres.tmp_low_temp;
    }
    g_lowTemperatureId = layer;
    ImportTable.global.state->local1_temp_pres.tmp_low_alt = altitude;
    ImportTable.global.state->local1_temp_pres.tmp_low_temp = temperature;
    if (oldAltitude == NO_ALTITUDE)
        goto setRange;
    layer = oldLayer;
    altitude = oldAltitude;
    temperature = oldTemperature;
    oldAltitude = NO_ALTITUDE;

setMiddleTemperature:
    if (ImportTable.global.state->local1_temp_pres.tmp_mid_alt != NO_ALTITUDE) {
        if (altitude > ImportTable.global.state->local1_temp_pres.tmp_mid_alt)
            goto setHighTemperature;
        oldLayer = g_middleTemperatureId;
        oldAltitude = ImportTable.global.state->local1_temp_pres.tmp_mid_alt;
        oldTemperature = ImportTable.global.state->local1_temp_pres.tmp_mid_temp;
    }
    g_middleTemperatureId = layer;
    ImportTable.global.state->local1_temp_pres.tmp_mid_alt = altitude;
    ImportTable.global.state->local1_temp_pres.tmp_mid_temp = temperature;
    if (oldAltitude == NO_ALTITUDE)
        goto setRange;
    layer = oldLayer;
    altitude = oldAltitude;
    temperature = oldTemperature;

setHighTemperature:
    // Retail does not store the number of the highest layer.
    ImportTable.global.state->local1_temp_pres.tmp_up_alt = altitude;
    ImportTable.global.state->local1_temp_pres.tmp_up_temp = temperature;

// Retail jumps here from each of the three insertions as soon as no layer is left to move.
setRange:
    ImportTable.global.state->local1_temp_pres.tmp_variation = varies;
    ImportTable.global.state->local1_temp_pres.tmp_range = range;
}

// Has the same defect as RemoveCloudLayer.
// Original: ADVDRV.DLL 0x206176c0
// FUNCTION: ADVDRV 0x206176c0
int RemoveTemperatureLayer(int layer)
{
    if (layer == g_surfaceTemperatureId) {
        g_surfaceTemperatureId = g_lowTemperatureId;
        ImportTable.global.state->local1_temp_pres.tmp_surf_alt = ImportTable.global.state->local1_temp_pres.tmp_low_alt;
        ImportTable.global.state->local1_temp_pres.tmp_surf_temp = ImportTable.global.state->local1_temp_pres.tmp_low_temp;
    }
    if (layer == g_surfaceTemperatureId || layer == g_lowTemperatureId) {
        g_lowTemperatureId = g_middleTemperatureId;
        ImportTable.global.state->local1_temp_pres.tmp_low_alt = ImportTable.global.state->local1_temp_pres.tmp_mid_alt;
        ImportTable.global.state->local1_temp_pres.tmp_low_temp = ImportTable.global.state->local1_temp_pres.tmp_mid_temp;
    }
    if (layer == g_surfaceTemperatureId || layer == g_lowTemperatureId || layer == g_middleTemperatureId) {
        g_middleTemperatureId = g_highTemperatureId;
        ImportTable.global.state->local1_temp_pres.tmp_mid_alt = ImportTable.global.state->local1_temp_pres.tmp_up_alt;
        ImportTable.global.state->local1_temp_pres.tmp_mid_temp = ImportTable.global.state->local1_temp_pres.tmp_up_temp;
    }
    if (layer == g_surfaceTemperatureId || layer == g_lowTemperatureId || layer == g_middleTemperatureId ||
        layer == g_highTemperatureId) {
        g_highTemperatureId = 0;
        ImportTable.global.state->local1_temp_pres.tmp_up_alt = NO_ALTITUDE;
        ImportTable.global.state->local1_temp_pres.tmp_up_temp = 0;
        return TRUE;
    }
    return FALSE;
}

// Inches of mercury
// Original: ADVDRV.DLL 0x20617850
// FUNCTION: ADVDRV 0x20617850
void SetPressure(void)
{
    double pressure = EvaluateNumber();
    int drifts = EvaluateInteger();

    if (ImportTable.global.state->local1_area_def.local_active) {
        if (pressure > 35.0)
            pressure = 35.0;
        else if (pressure < 25.0)
            pressure = 25.0;
        ImportTable.global.state->local1_temp_pres.barom_pressure =
            (unsigned short)ImportTable.utility.link->roundToUnsigned(pressure * PRESSURE_PER_INCH);
        ImportTable.global.state->local1_temp_pres.barom_drift = drifts != 0;
    }
}

// Reconstruction-only
static __inline unsigned short Nearest(int value, unsigned short low, unsigned short high)
{
    return (high - low) / 2 + low > value ? low : high;
}

// Rounds to the next visibility that the simulator knows.
// Original: ADVDRV.DLL 0x206178f0
// FUNCTION: ADVDRV 0x206178f0
void SetVisibility(void)
{
    double miles = EvaluateNumber();
    unsigned short visibility;
    unsigned short limit;
    int i;

    if (ImportTable.global.state->local1_area_def.local_active) {
        if (miles > 50.0)
            miles = 50.0;
        visibility = (unsigned short)(miles * 100.0);
        for (i = 0; i < COUNT_OF(g_visibilities); ++i) {
            limit = g_visibilities[i];
            if (visibility < limit - 2) {
                if (i)
                    visibility = Nearest(visibility, g_visibilities[i - 1], limit);
                else
                    visibility = limit;
                break;
            }
            if (visibility < limit + 2) {
                visibility = limit;
                break;
            }
        }
        ImportTable.global.state->local1_visib.visib = visibility;
    }
}
