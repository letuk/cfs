#ifndef COURSE_STATE_H
#define COURSE_STATE_H

#include <fs6/global.h>

// Size and center of the recorded course. MeasureCourse calculates them from the borders.
extern double g_centerLatitude; // 0x20694228, metres
extern double g_courseHeight; // 0x20694230, metres
extern double g_centerLongitude; // 0x20694238, units of UTIL's conversion
extern double g_longitudeRange; // 0x20694240, same units
extern double g_courseWidth; // 0x20694248, metres
extern unsigned g_courseSampleCount; // 0x20694250
extern SIF48 g_north; // 0x20694258
extern ANGL48 g_east; // 0x20694260
extern SIF48 g_south; // 0x20694268
extern ANGL48 g_west; // 0x20694270
extern double g_courseScale; // 0x20694278, metres per grid unit

#endif
