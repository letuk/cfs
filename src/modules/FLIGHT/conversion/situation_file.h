#ifndef FLIGHT_SITUATION_FILE_H
#define FLIGHT_SITUATION_FILE_H

#include <fs6/global.h>

// Binary situation file of earlier versions. It is a sequence of records. Each one starts
// with its type and its size including this header. Both are words, but the size is a
// doubleword from type FIRST_LARGE_RECORD on.
#define FIRST_LARGE_RECORD 1000

// Record types that the converter reads.
enum {
    SITUATION_TITLE = 0x00,
    SITUATION_DESCRIPTION = 0x02,
    SITUATION_PLANE = 0x03,
    SITUATION_TITLES = 0x14,
    SITUATION_CRASH_DETECTION = 0x16,
    SITUATION_SOUND = 0x17,
    SITUATION_PAUSE = 0x18,
    SITUATION_REALISM_FLAGS = 0x19,
    SITUATION_AXIS_INDICATOR = 0x1a,
    SITUATION_SMOKE_ATC = 0x1b,
    SITUATION_SLEW = 0x1c,
    SITUATION_TIME = 0x1f,
    SITUATION_SECONDS = 0x20,
    SITUATION_FREQUENCIES_OLD = 0x25, // Looked up without using the result.
    SITUATION_AUTOPILOT_OLD = 0x26,
    SITUATION_MOONLIGHT = 0x34,
    SITUATION_SPOILERS = 0x35,
    SITUATION_LAND_ME = 0x36,
    SITUATION_REALISM_ENGINES = 0x37,
    SITUATION_RELIABILITY = 0x38,
    SITUATION_REALISM_LEVEL = 0x39,
    SITUATION_FUEL_LEFT = 0x4a,
    SITUATION_FUEL_RIGHT = 0x4b,
    SITUATION_SEASON = 0x4e,
    SITUATION_EFIS_MODE = 0x52,
    SITUATION_EFIS_ACTIVE = 0x53,
    SITUATION_EFIS_TYPE = 0x54,
    SITUATION_EFIS_DENSITY = 0x55,
    SITUATION_EFIS_RANGE = 0x56,
    SITUATION_EFIS_NAV_AID = 0x57,
    SITUATION_EFIS_ALTITUDE = 0x58,
    SITUATION_DYNAMICS_OLD = 0x5a, // Looked up without using the result.
    SITUATION_YOKE = 0x5b,
    SITUATION_FLAPS = 0x5e,
    SITUATION_GEARS = 0x5f,
    SITUATION_PANEL_LIGHTS_OLD = 0x60,
    SITUATION_STROBE_LIGHTS = 0x60,
    SITUATION_AIRCRAFT = 0x61,
    SITUATION_TOWER = 0x62,
    SITUATION_TRACK = 0x63,
    SITUATION_FREQUENCIES = 0x6c,
    SITUATION_COURSES = 0x6d,
    SITUATION_PROP_ADVANCE = 0x72,
    SITUATION_CRASH = 0x75,
    SITUATION_ENGINE1 = 0x76,
    SITUATION_ENGINE2 = 0x77,
    SITUATION_ENGINE3 = 0x78,
    SITUATION_ENGINE4 = 0x79,
    SITUATION_KOLLSMAN = 0x7a,
    SITUATION_GAUGES = 0x7b,
    SITUATION_SIM_SPEED = 0x7d,
    SITUATION_WEATHER = 0x7e,
    SITUATION_DYNAMIC_TRAFFIC = 0x7f,
    SITUATION_CLOUD_TURBULENCE = 0x82,
    SITUATION_DATE = 0x83,
    SITUATION_CLOUD_DETAILS = 0x85,
    SITUATION_FLIGHT_DISPLAY = 0x86,
    SITUATION_SLEW_DISPLAY = 0x87,
    SITUATION_FUEL_AUXILIARY = 0x88,
    SITUATION_LANDING_LIGHTS = 0x89,
    SITUATION_LOCALIZER = 0x8a,
    SITUATION_AUTOPILOT_ALTITUDE = 0x8b,
    SITUATION_YAW_DAMPER = 0x8c,
    SITUATION_FUEL_TANKS = 0x91,
    SITUATION_THRUST = 0x94,
    SITUATION_SURFACES = 0x95,
    SITUATION_FUEL_ALL_TANKS = 0x96,
    SITUATION_SCENERY = 0x97,
    SITUATION_AUTOPILOT = 0x98,
    SITUATION_PITOT_HEAT = 0x99,
    SITUATION_TANK_SELECTOR = 0x9a,
    SITUATION_PANEL_LIGHTS = 0x320,
    SITUATION_PANEL = 0x321,
    SITUATION_WEATHER_UNUSED = 0x384, // Looked up without using the result.
    SITUATION_DYNAMICS = 0x38e,
    SITUATION_WINDOW = 0x3de,
    SITUATION_MESSAGE_WINDOW = 0x3df,
    END_OF_SITUATION = 0xffff
};

// Type and size words in front of the data of a record.
#define SITUATION_HEADER_SIZE 4
#define SITUATION_PANEL_SIZE 0x28
#define SITUATION_CLOUD_DETAILS_SIZE 0x14

// Bits of the style words of panels and windows.
#define SITUATION_VISIBLE 0x80000000
#define SITUATION_UNDOCKED 0x40000000
#define SITUATION_MAXIMIZED 0x20000000
#define SITUATION_HIDDEN 0x00000001

#pragma pack(push, 2)
// 48-bit fixed-point numbers without the padding of SIF48 and ANGL48.
typedef struct SituationPosition {
    unsigned short latitudeFraction;
    long latitude;
    unsigned short longitudeFraction;
    unsigned long longitude;
    unsigned short altitudeFraction;
    long altitude;
} SituationPosition;
#pragma pack(pop)
typedef char CheckSituationPosition[sizeof(SituationPosition) == 0x12 ? 1 : -1];

#pragma pack(push, 2)
typedef struct SituationPlane {
    SituationPosition position;
    unsigned long pitch;
    unsigned long bank;
    unsigned long heading;
} SituationPlane;
#pragma pack(pop)

// Contents of the two auxiliary tanks, three bytes each.
typedef struct SituationAuxiliaryFuel {
    unsigned char left[3];
    unsigned char right[3];
} SituationAuxiliaryFuel;

#pragma pack(push, 2)
// Weather front of a situation. FlightVariable tables address the remaining members.
typedef struct SituationFront {
    unsigned short active;
    long beginLatitude; // +0x02
    unsigned long beginLongitude;
    long endLatitude;
    unsigned long endLongitude;
    unsigned char unknown12[0x10];
    unsigned short centerLatitudeFraction; // +0x22
    long centerLatitude;
    unsigned short centerLongitudeFraction;
    unsigned long centerLongitude;
    unsigned char unknown2e[0x28];
} SituationFront;

// Record SITUATION_WEATHER.
typedef struct SituationWeather {
    unsigned char automatic[4];
    SituationFront fronts[2]; // +0x004
    unsigned char areas[3][0x5e]; // +0x0b0, global and two local areas
    short temperatureVariance; // +0x1ca
    short cloudDeviation;
} SituationWeather;
#pragma pack(pop)

typedef char CheckSituationFront[sizeof(SituationFront) == 0x56 ? 1 : -1];
typedef char CheckSituationWeather[sizeof(SituationWeather) == 0x1ce ? 1 : -1];

#endif
