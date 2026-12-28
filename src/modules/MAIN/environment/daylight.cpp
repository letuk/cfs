#include "daylight.h"
#include "environment.h"

// GLOBAL: MAIN 0x2094d17d
short g_seasonSine;
// GLOBAL: MAIN 0x2094d17f
short g_seasonCosine;
// GLOBAL: MAIN 0x2094d181
static short g_declinationCosine;
// GLOBAL: MAIN 0x2094d183
static short g_declinationSine;
// GLOBAL: MAIN 0x2094d185
static short g_latitudeCosine;
// GLOBAL: MAIN 0x2094d187
static short g_latitudeSine;
// GLOBAL: MAIN 0x2094d189
static short g_hourCosine;
// GLOBAL: MAIN 0x2094d18b
static short g_hourSine;
// GLOBAL: MAIN 0x2094d1e6
static short g_sunVertical;

void UpdateSunlight();

// Reconstruction helper for the signed 1.15 products used by the sun and wind.
short MultiplyFraction(short a, short b)
{
    return (short)(((long)a * b) >> 15);
}

// Reconstruction helper. The light vector stores a signed 1.15 component in
// the high word of each coordinate. Retail leaves the low word untouched.
static void SetLightComponent(long& component, short value)
{
    component = (component & 0xffff) | ((unsigned long)(unsigned short)value << 16);
}

// Original: MAIN.DLL 0x20937f66
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20937f66
void DrawCumulus()
{
    const VISUALCUMULUS& cloud = ImportTable.global.state->visual_cloud_cumulus;
    if (!cloud.active || !cloud.altitude)
        return;

    unsigned count = (cloud.density * 16 + 0x1000) >> 16;
    for (unsigned i = 0; i < count; ++i) {
        ImportTable.graphics3d.link->queueObject(g_cumulusScenery[i].position, 0);
        ImportTable.graphics3d.link->queueObject(g_cumulusScenery[i].drawing, 0);
    }
}

// Original: MAIN.DLL 0x20937ffe
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20937ffe
void UpdateDaylight()
{
    GLOBAL* state = ImportTable.global.state;
    UtilityLinkage* utilities = ImportTable.utilities.link;
    state->shadow_density = 1;
    state->time_of_day_master = 1;

    unsigned minutes = (unsigned char)state->zulu_hour * 60 +
                       (unsigned char)state->zulu_minute;
    unsigned short hourAngle = (minutes << 16) / 1440 + (state->plane0time.lon.hi >> 16);
    utilities->sinCos(hourAngle, &g_hourSine, &g_hourCosine);

    // Retail divides 32 by 16 bits. The quotient overflows on December 31, the
    // days 365 and 366. COMBATFS.EXE handles the exception and continues with the
    // largest quotient, see RecoverIntegerDivision.
    unsigned long yearFraction = ((unsigned long)state->zulu_day << 16) / 365;
    if (yearFraction > 0xffff)
        yearFraction = 0xffff;
    unsigned short season = (unsigned short)(yearFraction + 0x650 - 0x4000);
    utilities->sinCos(season, &g_seasonSine, &g_seasonCosine);
    short declination = MultiplyFraction((short)-g_seasonSine, 0x1004);
    utilities->sinCos(declination, &g_declinationSine, &g_declinationCosine);

    short latitude = (short)(state->plane0time.lat.i / 305);
    utilities->sinCos((latitude >> 1) - 0x4000, &g_latitudeSine, &g_latitudeCosine);

    short horizontal = MultiplyFraction(g_declinationCosine, g_hourCosine);
    short z = -(MultiplyFraction(horizontal, g_latitudeCosine) +
                MultiplyFraction(g_declinationSine, g_latitudeSine));
    short y = MultiplyFraction(g_declinationSine, g_latitudeCosine) -
              MultiplyFraction(horizontal, g_latitudeSine);
    short x = -MultiplyFraction(g_declinationCosine, g_hourSine);
    g_sunVertical = y;
    if (y >= 0)
        x = y = z = 0;
    if (y >= -256)
        state->shadow_density = 0;

    UpdateSunlight();
    if (g_cloudTransparency < 0x1000) {
        x = z = 0;
        y = -0x4000;
    }

    short intensity = (short)(((unsigned long)state->brightness * 0xffff) >> 17);
    SetLightComponent(state->light_source_x, MultiplyFraction(x, intensity));
    SetLightComponent(state->light_source_y, MultiplyFraction(y, intensity));
    SetLightComponent(state->light_source_z, MultiplyFraction(z, intensity));
}

// Original: MAIN.DLL 0x20938dc7
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20938dc7
void UpdateSunlight()
{
    GLOBAL* state = ImportTable.global.state;
    short vertical = g_sunVertical;
    unsigned short brightness = 0xffff;
    if (vertical > -7000) {
        short fade = (short)(vertical - 7000);
        if (fade > 0)
            fade = 0;
        brightness = (unsigned short)(((unsigned long)(unsigned short)-fade << 16) / 14000);
        unsigned short minimum = state->moonlight_sky ? 0x1c00 : 0x1000;
        if (brightness < minimum)
            brightness = minimum;
    }
    state->brightness = brightness;
    if (vertical > -7000)
        state->time_of_day_master = vertical > -384 ? 4 : 2;
    state->shadow_draw_enable_master = vertical < -1510;

    short elevation = (short)-vertical;
    unsigned short redness = 0;
    if (elevation <= -1000) {
        short rise = (short)(elevation + 4000);
        if (rise > 0) {
            // The signed 16-bit quotient overflows for the largest rise of 3000.
            long quotient = ((long)rise << 16) / 6000;
            if (quotient > 0x7fff)
                quotient = 0x7fff;
            redness = (unsigned short)(quotient >> 5);
        }
    } else if (elevation < 6000) {
        redness = ((long)(6000 - elevation) << 16) / 14000 >> 5;
    }
    state->sky_redness = redness;
}
