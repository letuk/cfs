// Variables that the original left without an initial value. The linker puts them behind all
// others. scripts/build/ANALYSIS.common sets their order.
#include "course/course_state.h"
#include "dialogs/analysis_window.h"
#include "landing/landing_state.h"

// GLOBAL: ANALYSIS 0x20694228
double g_centerLatitude;

// GLOBAL: ANALYSIS 0x20694230
double g_courseHeight;

// GLOBAL: ANALYSIS 0x20694238
double g_centerLongitude;

// GLOBAL: ANALYSIS 0x20694240
double g_longitudeRange;

// GLOBAL: ANALYSIS 0x20694248
double g_courseWidth;

// GLOBAL: ANALYSIS 0x20694250
unsigned g_courseSampleCount;

// GLOBAL: ANALYSIS 0x20694258
SIF48 g_north;

// GLOBAL: ANALYSIS 0x20694260
ANGL48 g_east;

// GLOBAL: ANALYSIS 0x20694268
SIF48 g_south;

// GLOBAL: ANALYSIS 0x20694270
ANGL48 g_west;

// GLOBAL: ANALYSIS 0x20694278
double g_courseScale;

// GLOBAL: ANALYSIS 0x20694280
AWIND g_graphWindow;

// GLOBAL: ANALYSIS 0x20694340
long g_groundAltitude;

// GLOBAL: ANALYSIS 0x20694344
unsigned g_landingDistance;
