#include "display/performance_modes.h"

// The names are not used. The first entry stands for individual settings.
// GLOBAL: MAIN 0x2094f840
PerformanceMode g_performanceModes[performanceModeCount] = {
    { "", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2 },
    { "", 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0 },
    { "", 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0 },
    { "", 0, 0, 1, 1, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 0 },
    { "", 0, 0, 1, 1, 1, 0, 0, 1, 0, 1, 1, 1, 0, 0, 1, 0, 2 },
    { "", 0, 1, 1, 1, 1, 1, 0, 1, 0, 1, 1, 1, 1, 1, 1, 0, 2 },
    { "", 0, 1, 1, 1, 1, 1, 0, 1, 0, 1, 1, 1, 1, 1, 1, 0, 3 }
};

// GLOBAL: MAIN 0x20952bec
int g_windowTitleResolution = 0;

// Copies the settings of a performance mode to GLOBAL. Mode 0 keeps the current
// ones. The cloud thickness is always turned off.
// Original: MAIN.DLL 0x20941780
// FUNCTION: MAIN 0x20941780
void ApplyPerformanceMode(int mode)
{
    if (mode) {
        ImportTable.global.state->image_quality = (unsigned short)g_performanceModes[mode].imageQuality;
        ImportTable.global.state->ground_shadows = (unsigned short)g_performanceModes[mode].groundShadows;
        ImportTable.global.state->ground_texture = (unsigned short)g_performanceModes[mode].groundTexture;
        ImportTable.global.state->building_texture = (unsigned short)g_performanceModes[mode].buildingTexture;
        ImportTable.global.state->sky_textured = g_performanceModes[mode].skyTexture;
        ImportTable.global.state->cloud_whisping = (unsigned short)g_performanceModes[mode].cloudWhisping;
        ImportTable.global.state->cloud_thickness = 0;
        ImportTable.global.state->gradient_horizon = g_performanceModes[mode].gradientHorizon;
        ImportTable.global.state->smooth_view_trans = (unsigned short)g_performanceModes[mode].smoothView;
        ImportTable.global.state->image_smoothing = (unsigned short)g_performanceModes[mode].imageSmoothing;
        ImportTable.global.state->water_texture = (unsigned short)g_performanceModes[mode].waterTexture;
        ImportTable.global.state->aircraft_texture = (unsigned short)g_performanceModes[mode].aircraftTexture;
        ImportTable.global.state->aircraft_shadows = (unsigned short)g_performanceModes[mode].aircraftShadows;
        ImportTable.global.state->ui_see_self_cycl = (unsigned short)g_performanceModes[mode].seeSelf;
        ImportTable.global.state->propeller_visible = (unsigned short)g_performanceModes[mode].propellerVisible;
        ImportTable.global.state->lo_res_render = g_performanceModes[mode].lowResolution;
    }
}

// Meant to leave the performance mode when a setting differs from it. Retail
// requires different ground shadows and equal values for all other settings, so
// the mode is only reset when nothing but the shadows was changed.
// Original: MAIN.DLL 0x209418d0
// FUNCTION: MAIN 0x209418d0
void CheckPerformanceMode(int mode)
{
    if (ImportTable.global.state->perf_mode
        && ImportTable.global.state->ground_shadows != g_performanceModes[mode].groundShadows
        && ImportTable.global.state->ground_texture == g_performanceModes[mode].groundTexture
        && ImportTable.global.state->building_texture == g_performanceModes[mode].buildingTexture
        && ImportTable.global.state->sky_textured == g_performanceModes[mode].skyTexture
        && ImportTable.global.state->cloud_whisping == g_performanceModes[mode].cloudWhisping
        && ImportTable.global.state->gradient_horizon == g_performanceModes[mode].gradientHorizon
        && ImportTable.global.state->smooth_view_trans == g_performanceModes[mode].smoothView
        && ImportTable.global.state->image_smoothing == g_performanceModes[mode].imageSmoothing
        && ImportTable.global.state->water_texture == g_performanceModes[mode].waterTexture
        && ImportTable.global.state->aircraft_texture == g_performanceModes[mode].aircraftTexture
        && ImportTable.global.state->aircraft_shadows == g_performanceModes[mode].aircraftShadows
        && ImportTable.global.state->ui_see_self_cycl == g_performanceModes[mode].seeSelf
        && ImportTable.global.state->propeller_visible == g_performanceModes[mode].propellerVisible)
        ImportTable.global.state->perf_mode = 0;
}

// Passes a changed GLOBAL.lo_res_render to all view windows. The name predates the
// analysis of WINDOW.DLL: slots +0x78 and +0x7c set and clear the low resolution
// flag 0x10000 of a window.
// Original: MAIN.DLL 0x20941a10
// FUNCTION: MAIN 0x20941a10
void UpdateWindowTitles(void)
{
    AWIND** windows;
    unsigned count;

    if (ImportTable.global.state->lo_res_render != g_windowTitleResolution) {
        unsigned i;

        ImportTable.windows.link->listWindows(&windows, &count, WINDOW_TYPE_VIEW);
        for (i = 0; i < count; ++i) {
            if (ImportTable.global.state->lo_res_render)
                ImportTable.windows.link->setLowResolution(windows[i]);
            else
                ImportTable.windows.link->clearLowResolution(windows[i]);
        }
    }
}
