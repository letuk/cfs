#include "daylight.h"
#include "sky_data.h"

// GLOBAL: MAIN 0x2094d1b2
long g_layerLatitude;
// GLOBAL: MAIN 0x2094d1b6
unsigned long g_layerLongitude;
// GLOBAL: MAIN 0x2094d1ba
unsigned short g_layerAltitude;
// GLOBAL: MAIN 0x2094d1bc
unsigned short g_layerAltitudeHigh;
// GLOBAL: MAIN 0x2094d1be
unsigned short g_halfDensity;
// GLOBAL: MAIN 0x2094d1c0
unsigned long g_layerLatitudeStep;
// GLOBAL: MAIN 0x2094d1c4
unsigned long g_layerLongitudeStep = 0x1000000;
// GLOBAL: MAIN 0x2094d1c8
LATLONALT g_layerPosition;

static void DrawLayer(long latitude, unsigned long longitude, unsigned short altitude,
                      unsigned short altitudeHigh, unsigned short density);
static void DrawLayerTile(long latitude, unsigned long longitude, bool overcast);

// Original: MAIN.DLL 0x2093858d
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x2093858d
void DrawLowerCloudLayer()
{
    GLOBAL* state = ImportTable.global.state;
    g_skyScenery.cloudScenery.overcast.alpha = 0x4000;
    DrawLayer(state->seed8_lat.i, state->seed8_lon.hi, (unsigned short)g_lowerCloud.alt.i,
              (unsigned short)(g_lowerCloud.alt.i >> 16), state->visual_cloud_1.density);
}

// Original: MAIN.DLL 0x209385d3
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x209385d3
void DrawUpperCloudLayer()
{
    GLOBAL* state = ImportTable.global.state;
    g_skyScenery.cloudScenery.overcast.alpha = 0x7fff;
    // Retail loads the high word of the altitude into DI before it reads
    // visual_cloud_2.density through EDI. With GLOBAL at 0x20913000 the damaged
    // pointer refers to the zero padding of a DLL header page. The density is
    // therefore always 0 and the upper layer is never drawn as overcast.
    const unsigned short density = 0;
    DrawLayer(state->seed8_lat.i + 0x8000, state->seed8_lon.hi + 0xc00000,
              (unsigned short)g_upperCloud.alt.i, (unsigned short)(g_upperCloud.alt.i >> 16),
              density);
}

// Original: MAIN.DLL 0x20938626
// Retail is hand-written assembly. DX:AX, CX:BX, SI, DI and BP carry the arguments.
// FUNCTION: MAIN 0x20938626
static void DrawLayer(long latitude, unsigned long longitude, unsigned short altitude,
                      unsigned short altitudeHigh, unsigned short density)
{
    g_layerAltitudeHigh = altitudeHigh;
    GLOBAL* state = ImportTable.global.state;
    if (state->map_view)
        return;

    g_layerLatitude = latitude;
    g_layerLongitude = longitude + 0x800000;
    g_layerAltitude = altitude;
    if (density >= 0xe001) {
        DrawLayerTile(g_layerLatitude, g_layerLongitude, true);
        return;
    }

    g_halfDensity = density >> 1;
    g_cloudLatitudeStep.i = 0x1000000;
    g_cloudLatitudeStep.f = 0;
    ImportTable.utilities.link->longitudeToMeters(&g_cloudLatitudeStep, &state->plane0time.lat,
                                       &g_cloudLongitudeStep);
    g_layerLatitudeStep = g_cloudLongitudeStep.hi;
    g_layerLatitude += g_layerLatitudeStep >> 1;

    static const short offsets[9][2] = {
        { 0, 0 }, { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 },
        { 1, 1 }, { -1, -1 }, { 1, -1 }, { -1, 1 }
    };
    for (int i = 0; i < 9; ++i) {
        DrawLayerTile(g_layerLatitude + offsets[i][0] * g_layerLatitudeStep,
                      g_layerLongitude + offsets[i][1] * g_layerLongitudeStep, false);
    }
}

// Original: MAIN.DLL 0x20938966
// Retail is hand-written assembly. DX:AX and CX:BX carry the coordinates.
// FUNCTION: MAIN 0x20938966
static void DrawLayerTile(long latitude, unsigned long longitude, bool overcast)
{
    g_layerPosition.lat.i = latitude;
    g_layerPosition.lon.hi = longitude;
    g_layerPosition.alt.i = ((unsigned long)g_layerAltitudeHigh << 16) | g_layerAltitude;
    if (overcast) {
        g_scenery = &g_skyScenery.cloudScenery.overcast;
    } else {
        g_skyScenery.cloudScenery.layer.header.scale = (unsigned short)ImportTable.global.state->seed8_scale;
        g_scenery = &g_skyScenery.cloudScenery.layer;
    }
    ImportTable.graphics3d.link->runScenery(g_scenery);
}
