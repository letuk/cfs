// Readable C version of weather/weather_engine.asm. The original assembler
// keeps arguments and results in registers and passes the current weather
// position through a global pointer; those conventions are made explicit here.
// This file documents the behaviour and is not part of the reconstructed image.
#include "module/linkage.h"
#include "flights/weather_file.h"
#include <stddef.h>
#include <string.h>

#define CHAIN_1_HZ 3
#define CHAIN_NOTIFICATION 20

// State that the assembler keeps in its data object.
static const LATLONALTPBH* g_position;
static int g_offsetEast;
static int g_offsetNorth;
static unsigned short g_weight;
static unsigned short g_otherWeight;
static int g_factor;
static int g_relativeLongitude;
static int g_relativeLatitude;
static short g_altitudeSpan;
static short g_temperatureBase;
static unsigned short g_pressure;
static short g_altitude;
static unsigned short g_pressureBase[3];
static unsigned short g_pressureLast[3];
static unsigned short g_pressureTarget[3];
static unsigned short g_pressureCurrent[3];
static unsigned short g_pressurePhase[3];
static TEMP_PRES_DEF* g_pressureAreas[3];
static unsigned char g_shiftCount;
static const unsigned char g_minuteScale = 45;
static const unsigned short g_hourScale = 0x0aaa;
static int g_pressureFactor;
static short g_temperatureLow;
static short g_temperatureHigh;
static unsigned char g_surfaceToggle;
static double g_cloudPosition;
static SIF48 g_cloudLatitude;
static const short g_temperatureCurve[33] = {
    (short)0x8001, (short)0xe9d2, (short)0xef5d, (short)0xf29c, (short)0xf4e9, (short)0xf6b2, (short)0xf827, (short)0xf963,
    (short)0xfa74, (short)0xfb66, (short)0xfc3d, (short)0xfd01, (short)0xfdb3, (short)0xfe57, (short)0xfeef, (short)0xff7c,
    0, 0x7c, 0xf1, 0x160, 0x1c9, 0x22d, 0x28c, 0x2e7, 0x33e,
    0x392, 0x3e2, 0x430, 0x47a, 0x4c2, 0x507, 0x54b, 0x58c
};
static const unsigned int g_pressureTable[15] = {
    0x15e60014, 0x63990007, 0xb7e10002, 0x00000001, 0x5e2d0000,
    0x22a50000, 0x0cbf0000, 0x04b00000, 0x01ba0000, 0x00a20000,
    0x003c0000, 0x00160000, 0x00080000, 0x00030000, 0x00010000
};
static const unsigned short g_pressureCurve[33] = {
    0x5e2d, 0x612b, 0x6440, 0x676f, 0x6ab7, 0x6e1b, 0x7199, 0x7535,
    0x78ed, 0x7cc4, 0x80ba, 0x84d0, 0x8907, 0x8d60, 0x91dd, 0x967f,
    0x9b46, 0xa033, 0xa549, 0xaa88, 0xaff2, 0xb588, 0xbb4b, 0xc13d,
    0xc75f, 0xcdb4, 0xd43b, 0xdaf8, 0xe1eb, 0xe917, 0xf07d, 0xf820,
    0xffff
};

static void WeatherTick(unsigned value, unsigned data);
static void UpdateWeatherCore(void);
static void BlendWeather(const LOCAL_AREA_DESCRIPT* area, unsigned short weight);
static void MixCloudTypeThree(unsigned short* dst, const unsigned short* a,
    const unsigned short* b, unsigned short weight);
static void MixCloudType(unsigned short* dst, const unsigned short* a,
    const unsigned short* b, int count, unsigned short weight);
static void InterpolateArrayAt(unsigned short* dst, const unsigned short* a,
    const unsigned short* b, int count, unsigned short weight, unsigned short flags,
    int wordOffset);
static void InterpolateWords(unsigned short* dst, const unsigned short* a,
    const unsigned short* b, int count, unsigned short weight, unsigned short flags);
static void MergeCloudLayer(unsigned short* dst, const unsigned short* a,
    const unsigned short* b, unsigned short weight);
static void MergeTemperature(unsigned short* dst, const unsigned short* a,
    const unsigned short* b, unsigned short weight);
static int InterpolateTemperature(short a, short b, short c, short d);
static int ComputePressure(short temperature, short altitude);
static int TemperatureCurve(short angle, short layer);
static int PressureCurve(unsigned short angle, short layer);
static short LookupCurve(const short* table, unsigned short angle);
static void FixedDivide(__int64 value, int factor, int* integer, unsigned int* fraction);
static unsigned short ScaleAreaDistance(const LOCAL_AREA_DESCRIPT* area,
    int fieldOffset, int distance);
static int GetRelativePosition(int latitude, int longitude,
    const LOCAL_AREA_DESCRIPT* area);
static void PrepareLocalArea(LOCAL_AREA_DESCRIPT* area);
static void MeasureAreaDistance(const LOCAL_AREA_DESCRIPT* area, int* east, int* north);
static void ComputeAreaWeight(LOCAL_AREA_DESCRIPT* area, int east, int north);
static void GetLocalOffset(short angle);
static void UpdateClouds(void);
static void UpdateTemperature(void);
static void UpdatePressureDrift(unsigned index);
static void UpdateTemperatureVariation(short base, short* temperature, short* variation);
static void UpdateWind(void);
static void UpdateWindAtAltitude(short altitude, short* east, short* north,
    short* updraft, unsigned char* turbulence);
static short WindComponent(short value);
static short GroundAltitudeWord(const GLOBAL* g);
static int ComputeWindFactor(short direction, short velocity, short type);
static void SetUpdraft(short direction, short velocity, short type);
static void SetTurbulence(short direction, short velocity, short type);
static void SetUpdraftByHour(void);
static void CopyGlobalWeather(void);
static void DriftClouds(LOCAL_AREA_DESCRIPT* area);

// Interpolates count 16-bit values. The weight is a value in [0, 0x4000].
// Flags bit 0 disables the zero handling, bit 1 selects the signed multiply
// and bit 2 selects the difference term used for wind directions.
// Original: WEATHERM.DLL 0x20ac136e
static void InterpolateWords(unsigned short* dst, const unsigned short* a,
    const unsigned short* b, int count, unsigned short weight, unsigned short flags)
{
    int i;

    g_weight = weight;
    g_otherWeight = (unsigned short)(0x4000 - weight);
    for (i = 0; i < count; ++i) {
        if ((flags & 4) != 0) {
            short difference = (short)(a[i] - b[i]);
            short delta = (short)(((int)difference * (int)(short)g_otherWeight) >> 14);
            dst[i] = (unsigned short)(b[i] + delta);
        } else if ((flags & 1) == 0 && a[i] == 0) {
            dst[i] = b[i];
        } else if ((flags & 1) == 0 && b[i] == 0) {
            dst[i] = a[i];
        } else if ((flags & 2) != 0) {
            int product = (int)(short)a[i] * (int)(short)g_otherWeight +
                (int)(short)b[i] * (int)(short)g_weight;
            dst[i] = (unsigned short)(product >> 14);
        } else {
            unsigned int product = (unsigned)a[i] * (unsigned)g_otherWeight +
                (unsigned)b[i] * (unsigned)g_weight;
            dst[i] = (unsigned short)(product >> 14);
        }
    }
}

// Original: WEATHERM.DLL 0x20ac132a
static void MixCloudTypeThree(unsigned short* dst, const unsigned short* a,
    const unsigned short* b, unsigned short weight)
{
    MixCloudType(dst, a, b, 3, weight);
}

// Mixes one wind layer: count limit words, the direction with the difference
// formula, then turbulence and type.
// Original: WEATHERM.DLL 0x20ac132f
static void MixCloudType(unsigned short* dst, const unsigned short* a,
    const unsigned short* b, int count, unsigned short weight)
{
    InterpolateWords(dst, a, b, count, weight, 1);
    InterpolateWords(dst + count, a + count, b + count, 1, weight, 4);
    InterpolateWords(dst + count + 1, a + count + 1, b + count + 1, 2, weight, 1);
}

// Interpolates one element at the given word offset of the two sources.
// Original: WEATHERM.DLL 0x20ac134f
static void InterpolateArrayAt(unsigned short* dst, const unsigned short* a,
    const unsigned short* b, int count, unsigned short weight, unsigned short flags,
    int wordOffset)
{
    InterpolateWords(dst, a + wordOffset, b + wordOffset, count, weight, flags);
}

// Merges the top, bottom and coverage words of one cloud layer. Both sources
// advance by three words, so the deviation word that follows is skipped by the
// callers.
// Original: WEATHERM.DLL 0x20ac143d
static void MergeCloudLayer(unsigned short* dst, const unsigned short* a,
    const unsigned short* b, unsigned short weight)
{
    if (a[0] == 0) {
        dst[0] = b[0];
        dst[1] = b[1];
        dst[2] = (unsigned short)(((unsigned)b[2] * weight) >> 14);
    } else if (b[0] == 0) {
        dst[0] = a[0];
        dst[1] = a[1];
        dst[2] = (unsigned short)(((unsigned)a[2] * (0x4000 - weight)) >> 14);
    } else {
        InterpolateWords(dst, a, b, 2, weight, 3);
        InterpolateWords(dst + 2, a + 2, b + 2, 1, weight, 1);
    }
}

// Merges the temperature layers and clamps the barometric pressure.
// Original: WEATHERM.DLL 0x20ac14b4
static void MergeTemperature(unsigned short* dst, const unsigned short* a,
    const unsigned short* b, unsigned short weight)
{
    GLOBAL* g = ImportTable.global.state;

    if (weight == 0 || weight == 0x4000) {
        InterpolateWords(dst, a, b, 12, weight, 3);
    } else {
        unsigned short thresholdWeight = weight >= 0x2000 ? 0x4000 : 0;
        int i;
        for (i = 0; i < 3; ++i)
            InterpolateWords(dst + i * 2, a + i * 2, b + i * 2, 2, thresholdWeight, 3);
        InterpolateWords(dst + 6, a + 6, b + 6, 4, thresholdWeight, 3);
    }
    if (g->average_temp_pres.barom_pressure <= 0x34f0 ||
        g->average_temp_pres.barom_pressure >= 0x4a10)
        g->average_temp_pres.barom_pressure = 0x3f80;
}

// Linear interpolation of a temperature between the altitude d (temperature b)
// and the altitude c (temperature a). The position is in g_altitude. The result
// of the internal fixed-point fraction is returned in EBX; the intermediate
// factor is kept in g_factor and the layer span in g_altitudeSpan.
// Original: WEATHERM.DLL 0x20ac25cd
static int InterpolateTemperature(short a, short b, short c, short d)
{
    int high = (int)a;
    int low = (int)b;
    int span = (int)c - (int)d;
    int quotient = 0;
    __int64 product;

    g_altitudeSpan = (short)span;
    if (span != 0) {
        int numerator = ((int)g_altitude - (int)d) >> 1;
        quotient = (int)(((__int64)numerator << 32) / span);
    }
    g_factor = high - low;
    product = (__int64)(high - low) * quotient;
    product *= 2;
    return low + (int)(product >> 32);
}

// Divides value by factor and returns the 32-bit integer quotient and the
// 32-bit fractional part. This is the algorithm of the two retail helpers
// MultiplyFixed (0x20ac2864) and DivideFixed (0x20ac28a6); the negative result
// is formed from the combined quotient and fraction.
// Original: WEATHERM.DLL 0x20ac2864
static void FixedDivide(__int64 value, int factor, int* integer, unsigned int* fraction)
{
    int negative = (value < 0) != (factor < 0);
    unsigned __int64 magnitude = value < 0 ? (unsigned __int64)(-value) : (unsigned __int64)value;
    unsigned int divisor = factor < 0 ? (unsigned int)(-factor) : (unsigned int)factor;
    unsigned __int64 integerPart = magnitude / divisor;
    unsigned __int64 remainder = magnitude % divisor;
    unsigned __int64 result = (integerPart << 32) |
        ((remainder << 32) / divisor);

    if (negative)
        result = (unsigned __int64)(-(__int64)result);
    *integer = (int)(result >> 32);
    *fraction = (unsigned int)result;
}

// Looks up a 16-bit value in a 33-entry curve for an angle of 65536 steps.
// Original: WEATHERM.DLL 0x20ac28d2
static short LookupCurve(const short* table, unsigned short angle)
{
    int index = (angle >> 11) & 0x1f;
    int base = table[index];
    int delta = table[index + 1] - base;
    int fraction = angle & 0x7ff;

    return (short)(base + ((delta * fraction) >> 11));
}

// Maps the 16.16 value in DX:AX (layer as integer part, angle as fraction) to
// the temperature curve. Layers outside [0, 2) are clamped to the end points.
// Original: WEATHERM.DLL 0x20ac27aa
static int TemperatureCurve(short angle, short layer)
{
    unsigned int value;

    if (layer >= 2) {
        layer = 1;
        angle = (short)0xffff;
    } else if (layer < 0) {
        layer = 0;
        angle = 0;
    }
    value = (((unsigned)layer << 16) | (unsigned short)angle) >> 1;
    return (int)(short)LookupCurve(g_temperatureCurve, (unsigned short)value) << 5;
}

// Maps the pressure angle and layer to the pressure table.
// Original: WEATHERM.DLL 0x20ac27ff
static int PressureCurve(unsigned short angle, short layer)
{
    unsigned short curve = (unsigned short)LookupCurve(g_pressureCurve, angle);
    int index = (2 - (int)layer) * 4;
    unsigned int entry;
    unsigned int low;
    unsigned int high;

    if (index < 0)
        index = 0;
    else if (index > 0x38)
        index = 0x38;
    entry = g_pressureTable[index / 4];
    low = entry & 0xffff;
    high = entry >> 16;
    return (int)((low * curve + ((high * curve) >> 16)) & 0xffffffff);
}

// Computes the ambient pressure from the current temperature layer.
// The integer quotient and the fractional part of the fixed-point divisions are
// returned in BX and AX by the retail code; they are explicit here.
// Original: WEATHERM.DLL 0x20ac2616
static int ComputePressure(short temperature, short altitude)
{
    GLOBAL* g = ImportTable.global.state;
    SIF48 fixedValue;
    SIF48 product;
    int integer;
    unsigned int fraction;
    int pressure;

    fixedValue.pad = 0;
    fixedValue.f = 0;
    fixedValue.i = 0;
    product = fixedValue;

    if (g_factor != 0) {
        FixedDivide((__int64)g_altitudeSpan << 16, -g_factor, &integer, &fraction);
        fixedValue.f = (unsigned short)((unsigned)fraction >> 16);
        fixedValue.i = (unsigned int)integer;
        ImportTable.utility.link->multiplyFixed48(&fixedValue, 0x23, &product);
        {
            int scaled = (int)(((unsigned int)product.i << 16) | product.f);
            g_pressureFactor = scaled >> 3;
        }
        FixedDivide((__int64)((int)temperature + 0x11126),
            (int)g_temperatureBase + 0x11126, &integer, &fraction);
        {
            int curve = TemperatureCurve((short)((unsigned)fraction >> 16), (short)integer);
            __int64 scaled;
            g_temperatureLow = (short)curve;
            g_temperatureHigh = (short)((unsigned)curve >> 16);
            scaled = (__int64)curve * (__int64)g_pressureFactor;
            pressure = PressureCurve((unsigned short)((scaled >> 16) & 0xffff),
                (short)((scaled >> 32) & 0xffff));
        }
    } else {
        unsigned int factor = (unsigned int)(((int)(short)g_temperatureBase + 0x11126) * 0x75) >> 2;
        int value = (int)(short)((short)altitude - g_altitude);
        FixedDivide((__int64)value << 8, (int)factor, &integer, &fraction);
        pressure = PressureCurve((unsigned short)((unsigned)fraction >> 16), (short)integer);
    }
    fixedValue.f = 0;
    fixedValue.i = (unsigned int)pressure;
    ImportTable.utility.link->multiplyFixed48(&fixedValue, (short)g_pressure, &product);
    return (int)product.i >> 1;
}

// The assembler reads the 16-bit word at GLOBAL+0x21 (the second byte of the
// 32-bit ground_alt field) as the ground altitude.
// Original: WEATHERM.DLL 0x20ac1e82 helper
static short GroundAltitudeWord(const GLOBAL* g)
{
    return *(const short*)((const unsigned char*)&g->ground_alt + 1);
}

// Converts the current position into offsets from the centre of a local area.
// The latitude arrives in EAX and the longitude in ECX; the converted
// longitude in meters is returned in EAX.
// Original: WEATHERM.DLL 0x20ac165f
static int GetRelativePosition(int latitude, int longitude,
    const LOCAL_AREA_DESCRIPT* area)
{
    ANGL48 longitudeDelta;
    SIF48 meters;

    g_relativeLatitude = latitude - area->local_center_lat.i;
    longitudeDelta.pad = 0;
    longitudeDelta.lo = 0;
    longitudeDelta.hi = (unsigned long)(longitude - (int)area->local_center_lon.hi);
    meters.pad = 0;
    meters.f = 0;
    meters.i = 0;
    ImportTable.utility.link->longitudeToMeters(&longitudeDelta,
        &area->local_center_lat, &meters);
    g_relativeLongitude = meters.i;
    return meters.i;
}

// Rotates the relative position by an angle into the frame of the local area.
// Original: WEATHERM.DLL 0x20ac16b9
static void GetLocalOffset(short angle)
{
    short sine;
    short cosine;

    ImportTable.utility.link->sinCos((unsigned short)angle, &sine, &cosine);
    ImportTable.utility.link->rotatePoint(g_relativeLongitude, g_relativeLatitude,
        sine, cosine, &g_offsetEast, &g_offsetNorth);
}

// Computes the centre, orientation and relative position of a local area.
// The overflow-safe doubling of the relative vector moves both components
// until their magnitude would no longer fit in a signed 32-bit value.
// Original: WEATHERM.DLL 0x20ac1531
static void PrepareLocalArea(LOCAL_AREA_DESCRIPT* area)
{
    int east;
    int north;
    short angle;

    if (area->local_active == 0)
        return;
    area->local_center_lat.i = (long)((((__int64)area->local_begin_lat.i +
        area->local_end_lat.i) >> 1));
    area->local_center_lon.hi = (unsigned long)((((unsigned __int64)
        area->local_begin_lon.hi + area->local_end_lon.hi) >> 1));
    east = GetRelativePosition(area->local_begin_lat.i, (int)area->local_begin_lon.hi, area);
    north = g_relativeLatitude;
    if ((east | north) != 0) {
        while (east < 0x40000000 && east > -0x40000000 &&
            north < 0x40000000 && north > -0x40000000) {
            east *= 2;
            north *= 2;
        }
    }
    angle = (short)ImportTable.utility.link->vectorAngle(east, north);
    GetLocalOffset(angle);
    area->local_angle = (unsigned short)angle;
    area->local_north_dz = g_offsetNorth * 2;
}

// Returns the distance of the current position from the centre of the area.
// The absolute east and north components are returned in EAX and EBX.
// Original: WEATHERM.DLL 0x20ac15ba
static void MeasureAreaDistance(const LOCAL_AREA_DESCRIPT* area, int* east, int* north)
{
    GetRelativePosition((int)g_position->lat.i, (int)g_position->lon.hi, area);
    GetLocalOffset((short)area->local_angle);
    *east = g_offsetEast < 0 ? -g_offsetEast : g_offsetEast;
    *north = g_offsetNorth < 0 ? -g_offsetNorth : g_offsetNorth;
}

// Converts a distance from the centre into the global (0x4000) mixing weight.
// The area extent is the field at fieldOffset, local_north_dz for the rotated
// north extent and local_width for the east extent.
// Original: WEATHERM.DLL 0x20ac162d
static unsigned short ScaleAreaDistance(const LOCAL_AREA_DESCRIPT* area,
    int fieldOffset, int distance)
{
    int extent = *(const int*)((const unsigned char*)area + fieldOffset) >> 1;
    int value = distance - extent;
    unsigned long transition;

    if (value < 0)
        return 0;
    transition = area->local_transition;
    if ((unsigned long)value >= transition)
        return 0x4000;
    return (unsigned short)((((unsigned long)value << 14) >> 1) / (transition >> 1));
}

// Combines the east and north distances into the mixing weight of the area.
// Original: WEATHERM.DLL 0x20ac15f2
static void ComputeAreaWeight(LOCAL_AREA_DESCRIPT* area, int east, int north)
{
    unsigned short eastWeight;
    unsigned short northWeight;

    if (area->local_active == 0) {
        area->local_global_mix = 0x4000;
        return;
    }
    eastWeight = ScaleAreaDistance(area, offsetof(LOCAL_AREA_DESCRIPT, local_width), east);
    northWeight = ScaleAreaDistance(area, offsetof(LOCAL_AREA_DESCRIPT, local_north_dz), north);
    area->local_global_mix = eastWeight > northWeight ? eastWeight : northWeight;
}

// Blends the local weather of one area with the global weather. The area is
// selected by comparing the pointer with local1_area_def; the weight is the
// local_global_mix of that area.
// Original: WEATHERM.DLL 0x20ac1212
static void BlendWeather(const LOCAL_AREA_DESCRIPT* area, unsigned short weight)
{
    GLOBAL* g = ImportTable.global.state;
    const CLOUDS_DEF* localClouds;
    const TEMP_PRES_DEF* localTemp;
    const WINDS_DEF* localWinds;
    const CLOUDS51_DEF* localClouds51;
    const VISIBDEF* localVisib;
    unsigned short* averageClouds;
    unsigned short* globalClouds;
    unsigned short* averageWinds;
    unsigned short* globalWinds;
    unsigned short* averageClouds51;
    unsigned short* globalClouds51;
    unsigned short* averageWindsLocal;
    const unsigned short* chosenClouds51;

    if (area == &g->local1_area_def) {
        localClouds = &g->local1_clouds;
        localTemp = &g->local1_temp_pres;
        localWinds = &g->local1_winds;
        localClouds51 = &g->local1_clouds_51;
        localVisib = &g->local1_visib;
    } else {
        localClouds = &g->local2_clouds;
        localTemp = &g->local2_temp_pres;
        localWinds = &g->local2_winds;
        localClouds51 = &g->local2_clouds_51;
        localVisib = &g->local2_visib;
    }

    averageClouds = (unsigned short*)&g->average_clouds;
    globalClouds = (unsigned short*)&g->global_clouds;
    averageWinds = (unsigned short*)&g->average_winds;
    globalWinds = (unsigned short*)&g->global_winds;
    averageWindsLocal = (unsigned short*)localWinds;

    // The three cloud layers are three words each; the deviation word after
    // each layer is skipped.
    MergeCloudLayer(averageClouds, (const unsigned short*)localClouds, globalClouds, weight);
    MergeCloudLayer(averageClouds + 4, (const unsigned short*)localClouds + 4,
        globalClouds + 4, weight);
    MergeCloudLayer(averageClouds + 8, (const unsigned short*)localClouds + 8,
        globalClouds + 8, weight);
    MergeTemperature((unsigned short*)&g->average_temp_pres,
        (const unsigned short*)localTemp, (unsigned short*)&g->global_temp_pres, weight);

    // Three complete wind layers followed by the shorter surface layer.
    MixCloudTypeThree(averageWinds, averageWindsLocal, globalWinds, weight);
    MixCloudTypeThree(averageWinds + 6, averageWindsLocal + 6, globalWinds + 6, weight);
    MixCloudTypeThree(averageWinds + 12, averageWindsLocal + 12, globalWinds + 12, weight);
    MixCloudType(averageWinds + 18, averageWindsLocal + 18, globalWinds + 18, 2, weight);

    // The turbulence words are interpolated separately. The selection of the
    // cloud type descriptors depends on the mixing weight.
    averageClouds51 = (unsigned short*)&g->average_clouds_51;
    globalClouds51 = (unsigned short*)&g->global_clouds_51;
    InterpolateArrayAt(averageClouds51, (const unsigned short*)localClouds51,
        globalClouds51, 1, weight, 1, 2);
    InterpolateArrayAt(averageClouds51, (const unsigned short*)localClouds51,
        globalClouds51, 1, weight, 1, 5);
    InterpolateArrayAt(averageClouds51, (const unsigned short*)localClouds51,
        globalClouds51, 1, weight, 1, 8);
    chosenClouds51 = weight < 0x2000 ? (const unsigned short*)localClouds51 : globalClouds51;
    averageClouds51[0] = chosenClouds51[0];
    averageClouds51[1] = chosenClouds51[1];
    averageClouds51[3] = chosenClouds51[3];
    averageClouds51[4] = chosenClouds51[4];
    averageClouds51[6] = chosenClouds51[6];
    averageClouds51[7] = chosenClouds51[7];

    InterpolateArrayAt((unsigned short*)&g->average_visib,
        (const unsigned short*)localVisib, (const unsigned short*)&g->global_visib,
        1, weight, 1, 0);
}

// Updates the visual cloud layers from the average values and the ground
// elevation below the current position. The elevation is used to decide which
// cloud layers are active.
// Original: WEATHERM.DLL 0x20ac173f
static void UpdateClouds(void)
{
    GLOBAL* g = ImportTable.global.state;
    unsigned short altitude = (unsigned short)g_position->alt.i;
    unsigned short turb;
    unsigned short charact;
    unsigned short type;
    unsigned short latitude;
    unsigned short average;
    unsigned short active;
    unsigned short limit;
    unsigned short product;
    short signedLimit;
    short signedAverage;

    if (altitude < (unsigned short)g->average_clouds.thunder_bot ||
        altitude > (unsigned short)g->average_clouds.thunder_top) {
        if (altitude < (unsigned short)g->average_clouds.up_cloud_bot ||
            altitude > (unsigned short)g->average_clouds.up_cloud_top) {
            if (altitude < (unsigned short)g->average_clouds.low_cloud_bot ||
                altitude > (unsigned short)g->average_clouds.low_cloud_top) {
                turb = 0;
                charact = 0;
                type = 0;
            } else {
                turb = g->average_clouds_51.low_turb;
                charact = g->average_clouds_51.low_charact;
                type = g->average_clouds_51.low_cloud_type;
            }
        } else {
            turb = g->average_clouds_51.up_turb;
            charact = g->average_clouds_51.up_charact;
            type = g->average_clouds_51.up_cloud_type;
        }
    } else {
        turb = g->average_clouds_51.thunder_turb;
        charact = g->average_clouds_51.thunder_charact;
        type = g->average_clouds_51.thunder_cloud_type;
    }
    g->in_cloud_turb = turb;
    g->in_cloud_charact = charact;
    g->in_cloud_type = type;

    average = (unsigned short)((((unsigned)(unsigned short)g->average_clouds.up_cloud_top +
        (unsigned short)g->average_clouds.up_cloud_bot) >> 1) & 0xffff);
    g->visual_cloud_2.altitude = average;
    ImportTable.graphics3D.link->queryGround((const LATLONALT*)&g->plane0time.llapbh,
        &g_cloudPosition, NULL, NULL, 1);
    ImportTable.utility.link->doubleToLatitude(&g_cloudPosition, &g_cloudLatitude);
    latitude = (unsigned short)g_cloudLatitude.i;
    if ((unsigned short)g->average_clouds.up_cloud_top >= latitude)
        active = (unsigned short)g->average_clouds.up_cloud_top;
    else
        active = 0;
    g->visual_cloud_2.active = active;
    g->visual_cloud_2.height = (unsigned short)(active - g->average_clouds.up_cloud_bot);
    product = (unsigned short)((((unsigned)(unsigned short)g->average_clouds.low_cloud_dev *
        (unsigned)g->weather_deviation) >> 16) & 0xffff);
    g->visual_cloud_2.height = (unsigned short)(g->visual_cloud_2.height + product);
    g->visual_cloud_2.density = g->average_clouds.up_cloud_cover;

    average = (unsigned short)((((unsigned)(unsigned short)g->average_clouds.low_cloud_top +
        (unsigned short)g->average_clouds.low_cloud_bot) >> 1) & 0xffff);
    signedAverage = (short)average;
    signedLimit = (short)(latitude + 200);
    if (signedLimit < signedAverage) {
        limit = (unsigned short)(latitude + 200);
    } else {
        average = (unsigned short)(latitude + 200);
        limit = latitude;
    }
    g->visual_cloud_1.altitude = average;
    if ((unsigned short)g->average_clouds.low_cloud_top >= limit)
        active = (unsigned short)g->average_clouds.low_cloud_top;
    else
        active = 0;
    g->visual_cloud_1.active = active;
    g->visual_cloud_1.height = (unsigned short)(active - g->average_clouds.low_cloud_bot);
    product = (unsigned short)((((unsigned)(unsigned short)g->average_clouds.low_cloud_dev *
        (unsigned)g->weather_deviation) >> 16) & 0xffff);
    g->visual_cloud_1.height = (unsigned short)(g->visual_cloud_1.height + product);
    g->visual_cloud_1.density = g->average_clouds.low_cloud_cover;

    if ((unsigned short)g->average_clouds.thunder_top >= limit)
        active = (unsigned short)g->average_clouds.thunder_top;
    else
        active = 0;
    g->visual_cloud_cumulus.active = active;
    g->visual_cloud_cumulus.altitude = active;
    g->visual_cloud_cumulus.density = g->average_clouds.thunder_cover;
    g->visual_cloud_cumulus.thick = (unsigned short)(g->average_clouds.thunder_top -
        g->average_clouds.thunder_bot);
}

// Computes the ambient pressure and temperature at the current altitude. The
// temperatures of the layers are interpolated from the surface upwards. Above
// the highest valid layer the atmosphere follows the last two boundary layers;
// a layer altitude of -9999 (0xd8f1) marks a layer that is not used.
// Original: WEATHERM.DLL 0x20ac1915
static void UpdateTemperature(void)
{
    GLOBAL* g = ImportTable.global.state;
    TEMP_PRES_DEF* t = &g->average_temp_pres;
    short altitude;
    short temperature = 0;
    short pressure = 0;
    short layerTop = 0;
    short variation;
    int layerDone = 0;

    if (t->tmp_surf_alt == (short)0xd8f1) {
        t->tmp_surf_alt = 0;
        t->tmp_surf_temp = 0xf00;
    }

    g_temperatureBase = (short)((((int)(short)t->tmp_surf_alt * 0x1aa) >> 8) +
        (short)t->tmp_surf_temp);
    g_factor = (int)(short)(-g_temperatureBase) + (int)(short)t->tmp_surf_temp;
    g_altitude = t->tmp_surf_alt;
    g_altitudeSpan = t->tmp_surf_alt;
    g_pressure = t->barom_pressure;
    pressure = ComputePressure(g_temperatureBase, 0);
    g_pressure = (unsigned short)pressure;
    g_temperatureBase = (short)t->tmp_surf_temp;
    altitude = (short)g_position->alt.i;
    g_altitude = altitude;

    if (t->tmp_surf_alt != (short)0xd8f1 && altitude <= t->tmp_surf_alt) {
        int difference = (int)t->tmp_surf_alt - altitude;
        g_factor = (int)(((int)(short)difference * 0x1aa) >> 8);
        temperature = (short)(g_factor + (int)t->tmp_surf_temp);
        g_altitudeSpan = (short)(altitude - t->tmp_surf_alt);
        pressure = ComputePressure(temperature, t->tmp_surf_alt);
        layerDone = 1;
    } else {
        if (t->tmp_low_alt != (short)0xd8f1) {
            if (altitude <= t->tmp_low_alt) {
                temperature = (short)InterpolateTemperature(t->tmp_low_temp,
                    t->tmp_surf_temp, t->tmp_low_alt, t->tmp_surf_alt);
                pressure = ComputePressure(temperature, t->tmp_surf_alt);
                layerDone = 1;
            } else {
                g_altitude = t->tmp_low_alt;
                InterpolateTemperature(t->tmp_low_temp, t->tmp_surf_temp,
                    t->tmp_low_alt, t->tmp_surf_alt);
                temperature = (short)t->tmp_low_temp;
                pressure = ComputePressure(temperature, t->tmp_surf_alt);
                g_pressure = (unsigned short)pressure;
                g_temperatureBase = temperature;
                g_altitude = altitude;
                if (t->tmp_mid_alt != (short)0xd8f1) {
                    if (altitude <= t->tmp_mid_alt) {
                        temperature = (short)InterpolateTemperature(t->tmp_mid_temp,
                            t->tmp_low_temp, t->tmp_mid_alt, t->tmp_low_alt);
                        pressure = ComputePressure(temperature, t->tmp_low_alt);
                        layerDone = 1;
                    } else {
                        g_altitude = t->tmp_mid_alt;
                        InterpolateTemperature(t->tmp_mid_temp, t->tmp_low_temp,
                            t->tmp_mid_alt, t->tmp_low_alt);
                        temperature = (short)t->tmp_mid_temp;
                        pressure = ComputePressure(temperature, t->tmp_low_alt);
                        g_pressure = (unsigned short)pressure;
                        g_temperatureBase = temperature;
                        g_altitude = altitude;
                        if (t->tmp_up_alt != (short)0xd8f1) {
                            if (altitude <= t->tmp_up_alt) {
                                temperature = (short)InterpolateTemperature(t->tmp_up_temp,
                                    t->tmp_mid_temp, t->tmp_up_alt, t->tmp_mid_alt);
                                pressure = ComputePressure(temperature, t->tmp_mid_alt);
                                layerDone = 1;
                            } else {
                                g_altitude = t->tmp_up_alt;
                                InterpolateTemperature(t->tmp_up_temp, t->tmp_mid_temp,
                                    t->tmp_up_alt, t->tmp_mid_alt);
                                temperature = (short)t->tmp_up_temp;
                                pressure = ComputePressure(temperature, t->tmp_mid_alt);
                                g_pressure = (unsigned short)pressure;
                                g_temperatureBase = temperature;
                                g_altitude = altitude;
                                layerTop = t->tmp_up_alt;
                            }
                        } else {
                            layerTop = t->tmp_mid_alt;
                        }
                    }
                } else {
                    layerTop = t->tmp_low_alt;
                }
            }
        } else {
            layerTop = t->tmp_surf_alt;
        }
    }

    if (!layerDone) {
        temperature = g_temperatureBase;
        if (layerTop < 0x2af8) {
            short originalAltitude = g_altitude;
            int clamped = 0;
            int difference;
            int product;
            if (g_altitude >= 0x2af8) {
                g_altitude = 0x2af8;
                clamped = 1;
            }
            difference = (short)(g_altitude - layerTop);
            g_altitudeSpan = (short)difference;
            product = (int)(short)difference * (short)0xfe56;
            g_factor = (int)(short)((unsigned)product >> 8);
            temperature = (short)(g_temperatureBase + g_factor);
            pressure = ComputePressure(temperature, 0);
            g_pressure = (unsigned short)pressure;
            g_temperatureBase = temperature;
            if (clamped) {
                g_altitude = originalAltitude;
                layerTop = 0x2af8;
                g_factor = 0;
                pressure = ComputePressure(temperature, layerTop);
                g_pressure = (unsigned short)pressure;
                temperature = g_temperatureBase;
            }
        } else {
            g_factor = 0;
            pressure = ComputePressure(temperature, layerTop);
            g_pressure = (unsigned short)pressure;
            temperature = g_temperatureBase;
        }
    }

    g->ambient_pres_mbar = (unsigned short)pressure;
    UpdateTemperatureVariation(temperature, &g->ambient_temp_degC, &variation);
}

// Drifts the barometric pressure of one weather area. The random target and
// the fractional phase produce a slow change of the pressure while the drift
// byte of the area is set.
// Original: WEATHERM.DLL 0x20ac1cbd
static void UpdatePressureDrift(unsigned index)
{
    GLOBAL* g;
    TEMP_PRES_DEF* area;
    unsigned short step;
    int sum;

    if (index >= 3)
        return;
    area = g_pressureAreas[index];
    if (area->barom_drift == 0)
        return;
    if (area->barom_pressure != g_pressureLast[index]) {
        g_pressureBase[index] = area->barom_pressure;
        g_pressureTarget[index] = 0;
        g_pressureCurrent[index] = 0;
    }
    if (g_pressureCurrent[index] == g_pressureTarget[index]) {
        g_pressureTarget[index] = (unsigned short)((short)ImportTable.utility.link->random() >> 8);
        g_pressurePhase[index] = 0;
    }
    g = ImportTable.global.state;
    step = (unsigned short)(((unsigned)ImportTable.utility.link->random() & 0x1ff) *
        g->sim_speed >> 8);
    sum = g_pressurePhase[index] + step;
    g_pressurePhase[index] = (unsigned short)sum;
    if (sum > 0xffff) {
        short difference;
        g_pressurePhase[index] = 0;
        difference = (short)(g_pressureTarget[index] - g_pressureCurrent[index]);
        g_pressureCurrent[index] = (unsigned short)(g_pressureCurrent[index] +
            (difference < 0 ? -1 : 1));
    }
    g_pressureLast[index] = (unsigned short)(g_pressureBase[index] +
        g_pressureCurrent[index]);
    area->barom_pressure = g_pressureLast[index];
}

// Adds the diurnal temperature variation to the base temperature of the current
// layer. The raw variation and the resulting temperature are returned through
// the two pointers.
// Original: WEATHERM.DLL 0x20ac1ddc
static void UpdateTemperatureVariation(short base, short* temperature, short* variation)
{
    GLOBAL* g = ImportTable.global.state;
    short delta = 0;

    if (g->average_temp_pres.tmp_variation != 0) {
        int angle = g->clock_hour * g_hourScale + g->clock_minute * g_minuteScale - 0x5550;
        short sine;
        short cosine;
        int product;
        ImportTable.utility.link->sinCos((unsigned short)angle, &sine, &cosine);
        product = (int)(short)(((int)sine >> 1) - 0x3fff) *
            (int)(short)g->average_temp_pres.tmp_range;
        product *= 2;
        delta = (short)(product >> 16);
    }
    *variation = delta;
    *temperature = (short)(base + delta);
}

// Scales one direction component by the ambient wind speed.
// Original: WEATHERM.DLL 0x20ac1ec6 helper
static short WindComponent(short value)
{
    GLOBAL* g = ImportTable.global.state;
    int product = (int)value * (int)g->ambient_wind_vel;
    short scaled = (short)(product >> 8);

    product = (int)scaled * (int)(short)0xfef8;
    return (short)(product >> 8);
}

// Selects a wind layer by altitude and computes the ambient wind components.
// The selected direction and speed are stored in GLOBAL; the east, north,
// updraft and turbulence results are returned through the pointers.
// Original: WEATHERM.DLL 0x20ac1ec6
static void UpdateWindAtAltitude(short altitude, short* east, short* north,
    short* updraft, unsigned char* turbulence)
{
    GLOBAL* g = ImportTable.global.state;
    unsigned short direction;
    unsigned char velocity;
    unsigned char turb;
    unsigned short level;
    unsigned char toggle;
    short sine;
    short cosine;

    if ((unsigned short)altitude < g->average_winds.wnd_surf_depth) {
        direction = g->average_winds.wnd_surf_dir;
        velocity = (unsigned char)g->average_winds.wnd_surf_vel;
        turb = (unsigned char)g->average_winds.wnd_surf_turb;
        g_surfaceToggle++;
    } else {
        level = (unsigned short)(altitude + GroundAltitudeWord(g));
        if (level >= g->average_winds.wnd_low_bot &&
            level < g->average_winds.wnd_low_top) {
            direction = g->average_winds.wnd_low_dir;
            velocity = (unsigned char)g->average_winds.wnd_low_vel;
            turb = (unsigned char)g->average_winds.wnd_low_turb;
        } else if (level >= g->average_winds.wnd_mid_bot &&
            level < g->average_winds.wnd_mid_top) {
            direction = g->average_winds.wnd_mid_dir;
            velocity = (unsigned char)g->average_winds.wnd_mid_vel;
            turb = (unsigned char)g->average_winds.wnd_mid_turb;
        } else if (level >= g->average_winds.wnd_up_bot &&
            level < g->average_winds.wnd_up_top) {
            direction = g->average_winds.wnd_up_dir;
            velocity = (unsigned char)g->average_winds.wnd_up_vel;
            turb = (unsigned char)g->average_winds.wnd_up_turb;
        } else {
            direction = 0;
            velocity = 0;
            turb = 0;
        }
    }
    g->ambient_wind_dir = direction;
    *(unsigned char*)&g->ambient_wind_vel = velocity;
    toggle = g_surfaceToggle;
    g_surfaceToggle >>= 1;
    if ((toggle & 1) != 0)
        direction = (unsigned short)(direction + g->magvar);
    ImportTable.utility.link->sinCos(direction, &sine, &cosine);
    *east = WindComponent(sine);
    *north = WindComponent(cosine);
    *updraft = (short)(g->wind_updraft << 8);
    *turbulence = turb;
}

// Computes the ambient wind from the current position.
// Original: WEATHERM.DLL 0x20ac1e82
static void UpdateWind(void)
{
    GLOBAL* g = ImportTable.global.state;
    short altitude = (short)((unsigned short)g_position->alt.i -
        (unsigned short)GroundAltitudeWord(g));
    short east;
    short north;
    short updraft;
    unsigned char turbulence;

    UpdateWindAtAltitude(altitude, &east, &north, &updraft, &turbulence);
    g->ambient_winde = east;
    g->ambient_winda = updraft;
    g->ambient_windn = north;
    g->weather_turb = turbulence;
}

// Multiplies the surface wind speed by the cosine between the wind direction
// and the requested direction. The scalar result is returned in EDX:AX; the
// weather effect code uses its high byte.
// Original: WEATHERM.DLL 0x20ac2507
static int ComputeWindFactor(short direction, short velocity, short type)
{
    GLOBAL* g = ImportTable.global.state;
    short delta = (short)(g->average_winds.wnd_surf_dir - direction);
    short sine;
    short cosine;
    short high;
    int product;

    if (delta > 0x3fff || delta < -0x3fff) {
        if (type != 3)
            return 0;
        delta = (short)(delta + 0x8000);
    }
    for (;;) {
        ImportTable.utility.link->sinCos((unsigned short)delta, &sine, &cosine);
        if (cosine >= 0)
            break;
        if (type != 3)
            return 0;
        delta = (short)(delta + 0x8000);
    }
    product = (int)velocity * (int)cosine * 2;
    high = (short)(product >> 16);
    return 2 * (int)g->average_winds.wnd_surf_vel * (int)high;
}

// Original: WEATHERM.DLL 0x20ac24c6
static void SetUpdraft(short direction, short velocity, short type)
{
    GLOBAL* g = ImportTable.global.state;
    int result = ComputeWindFactor(direction, velocity, type);

    g->wind_updraft = (unsigned char)(result >> 16);
}

// Original: WEATHERM.DLL 0x20ac24de
static void SetTurbulence(short direction, short velocity, short type)
{
    GLOBAL* g = ImportTable.global.state;
    int result = ComputeWindFactor(direction, velocity, type);
    signed char value = (signed char)(result >> 16);

    if (value < 0)
        value = 0;
    if (value > 10)
        value = 10;
    g->weather_turb = (unsigned char)(value * 25);
}

// Original: WEATHERM.DLL 0x20ac25a0
static void SetUpdraftByHour(void)
{
    GLOBAL* g = ImportTable.global.state;
    signed char hour = (signed char)(g->clock_hour - 6);

    if (hour < 0)
        hour = 0;
    else if (hour > 6) {
        hour = (signed char)(18 - g->clock_hour);
        if (hour < 0)
            hour = 0;
    }
    g->wind_updraft = (unsigned char)hour;
}

// Initializes the default cloud and wind layers of the global, local1 and
// local2 weather when the corresponding auto flags are set.
// Original: WEATHERM.DLL 0x20ac201b
void CreateWeather(void)
{
    GLOBAL* g = ImportTable.global.state;

    if (g->global_auto_clouds != 0) {
        g->global_clouds.up_cloud_cover = 0;
        g->global_clouds.low_cloud_top = 0x7d0;
        g->global_clouds.low_cloud_bot = 0x5dc;
        g->global_clouds.low_cloud_cover = (unsigned short)(ImportTable.utility.link->random() & 0xffff);
        if (g->global_clouds.low_cloud_cover > 0xd000)
            g->global_clouds.low_cloud_cover = 0xd000;
        g->global_clouds.thunder_cover = 0;
    }
    if (g->global_auto_winds != 0) {
        g->global_winds.wnd_up_top = 0x2710;
        g->global_winds.wnd_up_bot = 0x7d0;
        g->global_winds.wnd_up_vel = 10;
        g->global_winds.wnd_up_dir = 0x4000;
        g->global_winds.wnd_up_turb = 0;
        g->global_winds.wnd_mid_top = 0x7d0;
        g->global_winds.wnd_mid_bot = 0x3e8;
        g->global_winds.wnd_mid_vel = 15;
        g->global_winds.wnd_mid_dir = 0x4000;
        g->global_winds.wnd_mid_turb = 0;
        g->global_winds.wnd_low_top = 0x3e8;
        g->global_winds.wnd_low_bot = 0x32;
        g->global_winds.wnd_low_vel = 5;
        g->global_winds.wnd_low_dir = 0x4000;
        g->global_winds.wnd_low_turb = 0;
        g->global_winds.wnd_surf_depth = 0x32;
        g->global_winds.wnd_surf_vel = 0;
        g->global_winds.wnd_surf_dir = 0;
        g->global_winds.wnd_surf_turb = 0;
    }
    if (g->global_auto_clouds != 0 || g->global_auto_winds != 0) {
        g->global_temp_pres.tmp_up_alt = 0x2ee0;
        g->global_temp_pres.tmp_up_temp = 0xc900;
        g->global_temp_pres.tmp_mid_alt = 0xbb8;
        g->global_temp_pres.tmp_mid_temp = 0xfc00;
        g->global_temp_pres.tmp_low_alt = 0x1f4;
        g->global_temp_pres.tmp_low_temp = 0xc00;
        g->global_temp_pres.tmp_surf_alt = 0xb4;
        g->global_temp_pres.tmp_surf_temp = 0x1100;
        g->global_temp_pres.tmp_variation = 0;
        g->global_temp_pres.tmp_range = 0;
        g->global_temp_pres.barom_pressure = 0x3f50;
        g->global_temp_pres.barom_drift = 0;
    }
    if (g->local1_area_def.local_auto_clouds != 0) {
        g->local1_clouds.up_cloud_cover = 0;
        g->local1_clouds.low_cloud_top = 0x7d0;
        g->local1_clouds.low_cloud_bot = 0x5dc;
        g->local1_clouds.low_cloud_cover = (unsigned short)((ImportTable.utility.link->random() & 0xff) << 8);
        g->local1_clouds.thunder_cover = 0;
    }
    if (g->local1_area_def.local_auto_winds != 0) {
        g->local1_winds.wnd_up_top = 0x2710;
        g->local1_winds.wnd_up_bot = 0x7d0;
        g->local1_winds.wnd_up_vel = 10;
        g->local1_winds.wnd_up_dir = 0x4000;
        g->local1_winds.wnd_up_turb = 0;
        g->local1_winds.wnd_mid_top = 0x7d0;
        g->local1_winds.wnd_mid_bot = 0x3e8;
        g->local1_winds.wnd_mid_vel = 15;
        g->local1_winds.wnd_mid_dir = 0x4000;
        g->local1_winds.wnd_mid_turb = 0;
        g->local1_winds.wnd_low_top = 0x3e8;
        g->local1_winds.wnd_low_bot = 0x32;
        g->local1_winds.wnd_low_vel = 5;
        g->local1_winds.wnd_low_dir = 0x4000;
        g->local1_winds.wnd_low_turb = 0;
        g->local1_winds.wnd_surf_depth = 0x32;
        g->local1_winds.wnd_surf_vel = 0;
        g->local1_winds.wnd_surf_dir = 0;
        g->local1_winds.wnd_surf_turb = 0;
    }
    if (g->local2_area_def.local_auto_clouds != 0) {
        g->local2_clouds.up_cloud_cover = 0;
        g->local2_clouds.low_cloud_top = 0x7d0;
        g->local2_clouds.low_cloud_bot = 0x5dc;
        g->local2_clouds.low_cloud_cover = (unsigned short)((ImportTable.utility.link->random() & 0xff) << 8);
        g->local2_clouds.thunder_cover = 0;
    }
    if (g->local2_area_def.local_auto_winds != 0) {
        g->local2_winds.wnd_up_top = 0x2710;
        g->local2_winds.wnd_up_bot = 0x7d0;
        g->local2_winds.wnd_up_vel = 10;
        g->local2_winds.wnd_up_dir = 0x4000;
        g->local2_winds.wnd_up_turb = 0;
        g->local2_winds.wnd_mid_top = 0x7d0;
        g->local2_winds.wnd_mid_bot = 0x3e8;
        g->local2_winds.wnd_mid_vel = 15;
        g->local2_winds.wnd_mid_dir = 0x4000;
        g->local2_winds.wnd_mid_turb = 0;
        g->local2_winds.wnd_low_top = 0x3e8;
        g->local2_winds.wnd_low_bot = 0x32;
        g->local2_winds.wnd_low_vel = 5;
        g->local2_winds.wnd_low_dir = 0x4000;
        g->local2_winds.wnd_low_turb = 0;
        g->local2_winds.wnd_surf_depth = 0x32;
        g->local2_winds.wnd_surf_vel = 0;
        g->local2_winds.wnd_surf_dir = 0;
        g->local2_winds.wnd_surf_turb = 0;
    }
}

// Copies the global weather into the average weather.
// Original: WEATHERM.DLL 0x20ac23ea
static void CopyGlobalWeather(void)
{
    GLOBAL* g = ImportTable.global.state;

    memcpy(&g->average_clouds, &g->global_clouds, sizeof(CLOUDS_DEF));
    memcpy(&g->average_temp_pres, &g->global_temp_pres, sizeof(TEMP_PRES_DEF));
    memcpy(&g->average_winds, &g->global_winds, sizeof(WINDS_DEF));
    memcpy(&g->average_clouds_51, &g->global_clouds_51, sizeof(CLOUDS51_DEF));
    memcpy(&g->average_visib, &g->global_visib, sizeof(VISIBDEF));
}

// Applies an updraft or turbulence message. The bytes after the type are the
// direction, the velocity and, at offset 8, the (unused) remainder of the
// message.
// Original: WEATHERM.DLL 0x20ac246e
void ApplyWeatherEffect(const void* message)
{
    const unsigned char* data = (const unsigned char*)message;
    unsigned char type = data[1];
    short argument = *(const short*)(data + 2);
    short value = *(const short*)(data + 4);

    if (type == 1)
        SetUpdraft(argument, value, (short)type);
    else if (type == 2 || type == 3)
        SetTurbulence(argument, value, (short)type);
    else if (type == 4)
        SetUpdraftByHour();
}

// Advances the cloud positions of a local area by its speed and course. The
// latitude offsets use the cosine of the course, the longitude offsets the sine
// converted from meters.
// Original: WEATHERM.DLL 0x20ac29ca
static void DriftClouds(LOCAL_AREA_DESCRIPT* area)
{
    GLOBAL* g = ImportTable.global.state;
    int step;
    short sine;
    short cosine;
    __int64 product;
    SIF48 meters;
    ANGL48 longitude;

    if (area->local_speed == 0)
        return;
    step = (int)(((unsigned)area->local_speed * 0x1ff * g->sim_speed) >> 8);
    ImportTable.utility.link->sinCos(area->local_course, &sine, &cosine);

    // Latitude drift: add the cosine component to both bounds.
    product = (__int64)cosine * step;
    {
        unsigned int low = (unsigned int)((unsigned __int64)product >> 16) & 0xffff;
        unsigned int high = (unsigned int)((unsigned __int64)product >> 32);
        unsigned int sum;
        sum = (unsigned int)(area->local_begin_lat.f) + low;
        area->local_begin_lat.f = (unsigned short)sum;
        area->local_begin_lat.i = (unsigned int)(area->local_begin_lat.i + high + (sum >> 16));
        sum = (unsigned int)(area->local_end_lat.f) + low;
        area->local_end_lat.f = (unsigned short)sum;
        area->local_end_lat.i = (unsigned int)(area->local_end_lat.i + high + (sum >> 16));
    }

    // Longitude drift: convert the sine component from meters to an angle at
    // the current latitude.
    product = (__int64)sine * step;
    meters.pad = 0;
    meters.f = (unsigned short)(((unsigned __int64)product >> 16) & 0xffff);
    meters.i = (unsigned int)((unsigned __int64)product >> 32);
    ImportTable.utility.link->metersToLongitude(&meters, &g->plane0time.llapbh.lat,
        &longitude);
    {
        unsigned int sum = (unsigned int)area->local_begin_lon.lo + longitude.lo;
        area->local_begin_lon.lo = (unsigned short)sum;
        area->local_begin_lon.hi = (unsigned long)(area->local_begin_lon.hi +
            longitude.hi + (sum >> 16));
        sum = (unsigned int)area->local_end_lon.lo + longitude.lo;
        area->local_end_lon.lo = (unsigned short)sum;
        area->local_end_lon.hi = (unsigned long)(area->local_end_lon.hi +
            longitude.hi + (sum >> 16));
    }
}

// One-second tick of the weather: drift the local areas and update the three
// barometric pressures.
// Original: WEATHERM.DLL 0x20ac292a
static void WeatherTick(unsigned value, unsigned data)
{
    GLOBAL* g = ImportTable.global.state;

    (void)value;
    (void)data;
    g->wind_updraft = 0;
    if (g->weather_ptr != NULL) {
        ImportTable.graphics3D.link->getPosition(g->weather_ptr);
        g->weather_ptr = NULL;
    }
    g->weather_window = 0;
    DriftClouds(&g->local1_area_def);
    DriftClouds(&g->local2_area_def);
    UpdatePressureDrift(0);
    UpdatePressureDrift(1);
    UpdatePressureDrift(2);
}

// Blends the local weather into the average weather when at least one local
// area is active; otherwise the average weather is a copy of the global
// weather. The less local (higher mix) of the two areas is blended.
// Original: WEATHERM.DLL 0x20ac114e
static void UpdateWeatherCore(void)
{
    GLOBAL* g = ImportTable.global.state;
    int east;
    int north;

    if (g->local1_area_def.local_active == 0 && g->local2_area_def.local_active == 0) {
        g->local1_area_def.local_global_mix = 0x4000;
        g->local2_area_def.local_global_mix = 0x4000;
        CopyGlobalWeather();
    } else {
        if (g->local1_visib.visib == 0)
            g->local1_visib.visib = 0x7fff;
        if (g->local2_visib.visib == 0)
            g->local2_visib.visib = 0x7fff;
        PrepareLocalArea(&g->local1_area_def);
        PrepareLocalArea(&g->local2_area_def);
        MeasureAreaDistance(&g->local1_area_def, &east, &north);
        ComputeAreaWeight(&g->local1_area_def, east, north);
        MeasureAreaDistance(&g->local2_area_def, &east, &north);
        ComputeAreaWeight(&g->local2_area_def, east, north);
        if (g->local1_area_def.local_global_mix > g->local2_area_def.local_global_mix)
            BlendWeather(&g->local2_area_def, g->local2_area_def.local_global_mix);
        else
            BlendWeather(&g->local1_area_def, g->local1_area_def.local_global_mix);
    }
    UpdateWind();
    UpdateClouds();
    UpdateTemperature();
}

// Original: WEATHERM.DLL 0x20ac1020
void ModuleInit(void)
{
    GLOBAL* g = ImportTable.global.state;

    ImportTable.events.link->add(CHAIN_1_HZ, WeatherTick);
    ImportTable.events.link->add(CHAIN_NOTIFICATION, HandleNotification);
    g_pressureAreas[0] = &g->global_temp_pres;
    g_pressureAreas[1] = &g->local1_temp_pres;
    g_pressureAreas[2] = &g->local2_temp_pres;
    g->local1_area_def.local_active = 0;
    g->local2_area_def.local_active = 0;
}

// Original: WEATHERM.DLL 0x20ac10b2
void ModuleDeinit(void)
{
    ImportTable.events.link->remove(CHAIN_1_HZ, WeatherTick);
}

// Original: WEATHERM.DLL 0x20ac10e2
void UpdateWeatherAt(const void* position)
{
    GLOBAL* g = ImportTable.global.state;

    g_position = (const LATLONALTPBH*)position;
    UpdateWeatherCore();
    g_position = &g->plane0time.llapbh;
}

// Original: WEATHERM.DLL 0x20ac110e
void UpdateWeather(void)
{
    GLOBAL* g = ImportTable.global.state;

    g_position = &g->plane0time.llapbh;
    UpdateWeatherCore();
    ImportTable.main.link->updateCloudTextures();
}
