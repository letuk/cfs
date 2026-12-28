#ifndef MAIN_PERFORMANCE_MODES_H
#define MAIN_PERFORMANCE_MODES_H

#include "module/functions.h"

#ifdef __cplusplus
extern "C" {
#endif

// Visual settings that belong to one PERFORMANCE_MODE value. The names are empty
// in the retail image and nothing in MAIN fills them. Mode 0 means "custom".
typedef struct PerformanceMode {
    char name[64];
    int imageQuality; // +0x40
    int groundShadows; // +0x44
    int groundTexture; // +0x48
    int buildingTexture; // +0x4c
    int skyTexture; // +0x50
    int cloudWhisping; // +0x54
    int cloudThickness; // +0x58, ApplyPerformanceMode always stores 0 instead
    int gradientHorizon; // +0x5c
    int smoothView; // +0x60
    int imageSmoothing; // +0x64
    int waterTexture; // +0x68
    int aircraftTexture; // +0x6c
    int aircraftShadows; // +0x70
    int seeSelf; // +0x74
    int propellerVisible; // +0x78
    int lowResolution; // +0x7c
    int imageComplexity; // +0x80, unused, the values follow ImageComplexity
} PerformanceMode;
typedef char CheckPerformanceMode_[sizeof(PerformanceMode) == 0x84 ? 1 : -1];

enum { performanceModeCount = 7 };

extern PerformanceMode g_performanceModes[performanceModeCount]; // 0x2094f840

// GLOBAL.lo_res_render of the view windows, set after a resolution change.
extern int g_windowTitleResolution; // 0x20952bec

#ifdef __cplusplus
}
#endif

#endif
