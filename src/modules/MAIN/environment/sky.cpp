#include "sky_data.h"
#include "daylight.h"

// GLOBAL: MAIN 0x2094cbd0
unsigned short g_skyMode;
// GLOBAL: MAIN 0x2094cbd2
void* g_scenery;
// GLOBAL: MAIN 0x2094cbd6
unsigned short g_cloudTransparency;
// GLOBAL: MAIN 0x2094cbd8
unsigned short g_skyDetail;
// GLOBAL: MAIN 0x2094cbde
unsigned short g_denseCloud;
// GLOBAL: MAIN 0x2094cbe0
LATLONALT g_lowerCloud;
// GLOBAL: MAIN 0x2094cbf8
LATLONALT g_upperCloud;
// GLOBAL: MAIN 0x2094cc28
LATLONALT g_lowerCloudView;
// GLOBAL: MAIN 0x2094cc40
LATLONALT g_upperCloudView;
// GLOBAL: MAIN 0x2094cc58
unsigned short g_cloudColor = 0x69af;
// GLOBAL: MAIN 0x2094cc5a
unsigned short g_cumulusFlags;
// GLOBAL: MAIN 0x2094cf8c
LATLONALT g_cloudView;
// GLOBAL: MAIN 0x2094cfa4
unsigned short g_resetCumulus;
// GLOBAL: MAIN 0x2094cfc2
PBH32 g_skyAttitude;
// GLOBAL: MAIN 0x2094d014
unsigned short g_skyCloudFlags;
// GLOBAL: MAIN 0x2094d03a
unsigned short g_cloudTexture[2] = { 1, 1 };
// GLOBAL: MAIN 0x2094d155
unsigned short g_nearCloud[2];
// The table ends after 30 entries in retail although the index covers 32. The
// last two entries read the bytes of g_savedVisibility behind it. The zeros here
// are the initial value of that variable.
// GLOBAL: MAIN 0x2094d159
unsigned char g_cloudFlicker[32] = {
    0, 1, 0, 0, 1, 1, 1, 0,
    0, 0, 0, 1, 1, 1, 1, 1,
    1, 0, 0, 0, 1, 1, 1, 0,
    1, 1, 1, 0, 0, 1, 0, 0
};
// GLOBAL: MAIN 0x2094d197
short g_viewAltitude;

static void EnvironmentFrame(unsigned value, unsigned data);
static void DrawSkyScenery();
static void UpdateCloudVisibility();
static void DrawInsideCloud();
static void DrawCloudWisps();
bool GenerateCloudTexture(GLOBAL*& state, unsigned short layer, unsigned short density);
void MoveCumulus();

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x20936a10
// FUNCTION: MAIN 0x20936a10
int InitializeEnvironment()
{
    ImportTable.events.link->add(CHAIN_FRAME, EnvironmentFrame);
    ImportTable.events.link->add(CHAIN_1_HZ, UpdateCloudSeeds);
    UpdateCloudTextures();
    int random = ImportTable.utilities.link->random();
    ImportTable.global.state->weather_deviation = (unsigned short)random;
    g_resetCumulus = 1;
    return (random & 0xffff0000) | 8;
}

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x20936ab0
// FUNCTION: MAIN 0x20936ab0
void ShutdownEnvironment()
{
    ImportTable.events.link->remove(CHAIN_FRAME, EnvironmentFrame);
    ImportTable.events.link->remove(CHAIN_1_HZ, UpdateCloudSeeds);
}

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x20936b09
// FUNCTION: MAIN 0x20936b09
void DrawSky()
{
    GLOBAL* state = ImportTable.global.state;
    const VISUALCLOUD& lower = state->visual_cloud_1;
    const VISUALCLOUD& upper = state->visual_cloud_2;
    state->preferred_span = 0;
    state->texture_flag = 0;
    g_cloudTransparency = 0xffff;
    short lowerBase = lower.altitude - (lower.height >> 1);
    short upperBase = upper.altitude - (upper.height >> 1);
    g_lowerCloud.alt.i = (g_lowerCloud.alt.i & 0xffff0000) | (unsigned short)lowerBase;
    g_upperCloud.alt.i = (g_upperCloud.alt.i & 0xffff0000) | (unsigned short)upperBase;
    g_skyDetail = 1;
    if (state->image_quality == 2 &&
        (unsigned short)((state->visual_time.bank >> 16) + 0x1000) >= 0x2000)
        g_skyDetail = 2;

    unsigned short region = 4;
    unsigned short transparency = 0xffff;
    if (lower.active) {
        g_viewAltitude = (short)state->visual_time.alt.i;
        if (g_viewAltitude < lowerBase ||
            g_viewAltitude <= (short)(lowerBase + lower.height)) {
            region = g_viewAltitude < lowerBase ? 0 : 1;
            transparency = ~lower.density;
            if (upper.active)
                transparency = (unsigned short)(((unsigned long)transparency * (unsigned short)~upper.density) >> 16);
        } else if (upper.active) {
            if (g_viewAltitude < upperBase) {
                region = 2;
                transparency = ~upper.density;
            } else if (g_viewAltitude <= (short)(upperBase + upper.height)) {
                region = 3;
                transparency = ~upper.density;
            }
        }
    }
    state->inside_clouds = region;
    g_cloudTransparency = transparency;
    DrawSkyScenery();
}

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x20936c79
// FUNCTION: MAIN 0x20936c79
void DrawClouds(int layer)
{
    GLOBAL* state = ImportTable.global.state;
    if (layer == 0) {
        if (!state->map_view) {
            DrawCumulus();
            UpdateCloudVisibility();
        }
        state->texture_flag = 0;
        return;
    }
    bool upper = layer == 2 || layer == 3;
    LATLONALT& position = upper ? g_upperCloudView : g_lowerCloudView;
    const LATLONALT& cloud = upper ? g_upperCloud : g_lowerCloud;
    position.lat.f = state->visual_time.lat.f;
    position.lat.i = state->visual_time.lat.i;
    position.lon.lo = state->visual_time.lon.lo;
    position.lon.hi = state->visual_time.lon.hi;
    position.alt.f = cloud.alt.f;
    position.alt.i = cloud.alt.i;
    int index = upper ? layer : (layer == 1 ? 0 : 1);
    ImportTable.graphics3d.link->drawScenery(&g_skyScenery.cloudPlanes[index]);
}

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x20936db5
// FUNCTION: MAIN 0x20936db5
static void EnvironmentFrame(unsigned, unsigned)
{
    AdvanceCloudTextures();
    MoveCumulus();
    ImportTable.global.state->clodb1 = 0;
    UpdateDaylight();
    ImportTable.graphics2d.link->selectColorTable(g_denseCloud);
}

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x20936e25
// FUNCTION: MAIN 0x20936e25
void UpdateCloudTextures()
{
    // GenerateCloudTexture can redirect the state to its pixel buffer. The fields
    // of both layers are therefore read again after each call.
    GLOBAL* state = ImportTable.global.state;
    if (state->sky_textured) {
        unsigned short density = state->visual_cloud_1.density & 0xff00;
        if (state->visual_cloud_1.active && density != g_cloudTexture[0] &&
            GenerateCloudTexture(state, 1, state->visual_cloud_1.density))
            g_cloudTexture[0] = density;
        density = state->visual_cloud_2.density & 0xff00;
        if (state->visual_cloud_2.active && density != g_cloudTexture[1] &&
            GenerateCloudTexture(state, 2, state->visual_cloud_2.density))
            g_cloudTexture[1] = density;
    }
    short hazeHeight = state->visual_cloud_1.active ? (short)state->visual_cloud_1.altitude : 0;
    if (state->average_visib.visib >= 0x7d00 && hazeHeight > 700)
        hazeHeight = 700;
    state->haze_height = hazeHeight;
}

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x20936ee2
// FUNCTION: MAIN 0x20936ee2
static void DrawSkyScenery()
{
    GLOBAL* state = ImportTable.global.state;
    g_skyScenery.ground.color = 0x69b0;
    g_skyMode = 1;
    if (state->map_view) {
        g_skyScenery.ground.color = (unsigned short)state->gndcol;
        g_skyMode = 2;
    }

    g_skyAttitude.heading = state->visual_time.heading;
    g_skyAttitude.pitch = g_skyAttitude.bank = 0;
    state->visual_position.x = state->visual_position.y = state->visual_position.z = 0;
    state->rbias = 0;
    state->xfrm_zoom = state->xfrm_zoom_c;
    g_scenery = &g_skyScenery.sky;
    ImportTable.graphics3d.link->runScenery(g_scenery);

    if (state->map_view || !state->generate_horizon) {
        g_skyScenery.ground.scale = (unsigned short)state->seed8_scale;
        g_scenery = &g_skyScenery.ground;
        ImportTable.graphics3d.link->drawScenery(g_scenery);
    }

    g_scenery = &g_skyScenery.overcast;
    if (state->inside_clouds < 3) {
        if (state->inside_clouds == 0) {
            g_scenery = &g_skyScenery.lower;
            if (state->visual_cloud_2.active) {
                g_scenery = &g_skyScenery.high;
                ImportTable.graphics3d.link->drawScenery(g_scenery);
                g_scenery = &g_skyScenery.layered;
            }
        } else if (state->visual_cloud_2.active) {
            g_scenery = &g_skyScenery.upper;
        }
    }
    ImportTable.graphics3d.link->drawScenery(g_scenery);
}

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x209370ab
// FUNCTION: MAIN 0x209370ab
void DrawLowerCloudTexture()
{
    if (g_nearCloud[0])
        DrawCloudTexture(1);
    ImportTable.global.state->texture_flag = 0;
}

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x209370cf
// FUNCTION: MAIN 0x209370cf
void DrawUpperCloudTexture()
{
    if (g_nearCloud[1])
        DrawCloudTexture(2);
    ImportTable.global.state->texture_flag = 0;
}

// Reconstruction helper for the two identical layer tests at 0x20937207 and 0x20937272.
static bool NearCloud(short altitude, short base, unsigned short height)
{
    short distance = base - altitude;
    if (altitude > base) {
        short top = base + height;
        distance = (unsigned short)altitude < (unsigned short)top ? 0 : top - altitude;
    }
    return distance > -1500 && distance < 1500;
}

// Reconstruction helper for the two signed distance checks.
static bool InWispRange(short distance, bool thick, bool& dense)
{
    if (distance < 0) {
        unsigned short gap = -distance;
        dense = gap <= (thick ? 2 : 26);
        return gap <= (thick ? 4 : 52);
    }
    dense = distance <= 3;
    return distance > 0 && distance <= 6;
}

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x209370f3
// FUNCTION: MAIN 0x209370f3
static void UpdateCloudVisibility()
{
    GLOBAL* state = ImportTable.global.state;
    const VISUALCLOUD& lower = state->visual_cloud_1;
    const VISUALCLOUD& upper = state->visual_cloud_2;
    g_nearCloud[0] = g_nearCloud[1] = 0;
    bool thick = state->cloud_thickness != 0;
    bool inside = (g_skyCloudFlags & 0x8000) != 0;
    bool layerTested = false;
    bool thinLayer = false;
    // The distance of the last tested layer (BX) and of the one before (CX).
    // Inside a cloud without cloud thickness retail tests both for wisps even if
    // no distance was calculated. BX then still holds half the height of the
    // upper layer from the only caller of DrawClouds(0), WINDOW.DLL 0x20ad6fcf.
    // CX is 0 after the loop in DrawCumulus.
    short distance = upper.height >> 1;
    short previousDistance = 0;
    if (inside) {
        g_skyCloudFlags &= 0x7fff;
        g_cloudColor = 0x690e;
    } else {
        g_cloudColor = 0x69af;
        g_cumulusFlags = 4;
        const LATLONALT& position = state->plane0time.lla;
        g_cloudView.lat.f = position.lat.f;
        g_cloudView.lat.i = position.lat.i + 16;
        g_cloudView.lon.lo = position.lon.lo;
        g_cloudView.lon.hi = position.lon.hi;
        g_cloudView.alt.f = position.alt.f;
        g_cloudView.alt.i = position.alt.i;

        if (!state->sky_textured) {
            // CX holds the low half of the latitude from the copy above.
            previousDistance = (short)g_cloudView.lat.i;
            if (state->inside_clouds == 1 || state->inside_clouds == 3) {
                unsigned short density = state->inside_clouds == 1 ? lower.density : upper.density;
                inside = density >= 0xe001;
                thinLayer = !inside;
            }
        } else {
            if (thick) {
                short altitude = (short)state->visual_time.alt.i;
                if (lower.active && NearCloud(altitude, (short)g_lowerCloud.alt.i, lower.height))
                    g_nearCloud[0] = 1;
                if (upper.active && NearCloud(altitude, (short)g_upperCloud.alt.i, upper.height))
                    g_nearCloud[1] = 1;
            }
            if (lower.active) {
                // A contact leaves the offset of the reached height, 2 to 8, as the
                // distance. After contact with the lower layer CX holds the sampled
                // cell of the texture.
                unsigned short cell = 0;
                layerTested = true;
                inside = TestCloudContact(1, distance, cell);
                if (inside) {
                    previousDistance = (short)cell;
                } else if (upper.active) {
                    previousDistance = distance;
                    inside = TestCloudContact(2, distance, cell);
                }
            }
        }
    }

    if (inside && thick) {
        DrawInsideCloud();
    } else {
        bool dense = false;
        bool wisps = (inside || layerTested) &&
                     (InWispRange(distance, thick, dense) || InWispRange(previousDistance, thick, dense));
        if (wisps) {
            bool flash = g_cloudFlicker[state->tick18 & 31] != 0;
            g_skyScenery.variables[1] = dense && flash ? 0x69af : 0x68af;
            wisps = (dense || flash) && state->cloud_whisping;
        }
        if (wisps) {
            DrawCloudWisps();
        } else {
            if (!thinLayer)
                g_cumulusFlags = 0;
            UpdateCloudContact();
        }
    }
    g_skyCloudFlags = 0;
}

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x20937422
// FUNCTION: MAIN 0x20937422
static void DrawInsideCloud()
{
    g_nearCloud[0] = g_nearCloud[1] = 0;
    g_cumulusFlags = 0x8007;
    g_skyScenery.variables[1] = g_cloudColor;
    if (ImportTable.global.state->g2d_flags & 1)
        g_skyScenery.variables[1] = (g_cloudColor & 0xff) | 0x6800;
    DrawCloudWisps();
}

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x20937468
// FUNCTION: MAIN 0x20937468
static void DrawCloudWisps()
{
    GLOBAL* state = ImportTable.global.state;
    if (state->brightness <= 0x4000 && state->strobe_flash)
        g_skyScenery.variables[1] = (g_skyScenery.variables[1] & 0xff00) | 0xaf;
    ImportTable.graphics3d.link->queueObject(&g_skyScenery.wisp, 0);
    UpdateCloudContact();
}

// GLOBAL: MAIN 0x2094d03e
AFILE* g_cloudFile;
// GLOBAL: MAIN 0x2094d042
char g_cloudPath[256];
// GLOBAL: MAIN 0x2094d142
char g_cloudSource[] = "clouds";
// GLOBAL: MAIN 0x2094d149
char g_cloudTarget[] = "cloudX";
// GLOBAL: MAIN 0x2094d150
unsigned short g_cloudDensity;
// GLOBAL: MAIN 0x2094d152
unsigned char g_textureLayer;
// GLOBAL: MAIN 0x2094d153
unsigned char g_textureBase = 0xa0;
// GLOBAL: MAIN 0x2094d154
unsigned char g_textureShift = 5;
// GLOBAL: MAIN 0x2094d1a9
unsigned long g_cloudBytes;
// GLOBAL: MAIN 0x2094d1ad
unsigned long g_cloudAttributes;

// Retail is hand-written assembly. AX selects the layer, BX supplies density.
// A clear carry indicates success. EDI returns the address of GLOBAL, or the pixel
// buffer if the target file cannot be opened or written.
// Original: MAIN.DLL 0x209374b8
// FUNCTION: MAIN 0x209374b8
bool GenerateCloudTexture(GLOBAL*& state, unsigned short layer, unsigned short density)
{
    g_textureLayer = (unsigned char)layer;
    g_cloudDensity = density;
    g_textureShift = 5;
    g_textureBase = 0xa0;
    g_denseCloud = 0;
    if (density >= 0xe001) {
        g_textureBase = 0xa4;
        g_textureShift = 6;
        g_denseCloud = 1;
    }

    g_scenery = &g_skyScenery.textureCommands[layer == 2 ? 1 : 0];
    ImportTable.graphics3d.link->drawScenery(g_scenery);
    state = ImportTable.global.state;
    if (!state->texture_avail)
        return false;

    FS6API* api = ImportTable.api.link;
    api->resource_string_get(0x9006, g_cloudPath, sizeof(g_cloudPath));
    api->file_path_make(g_cloudPath, NULL, g_cloudPath, g_cloudSource);
    api->file_open(&g_cloudFile, g_cloudPath, TYPE_R8, OPEN_READ);
    unsigned char* pixels = (unsigned char*)ImportTable.graphics2d.link->lockTexture(state->txtr_seg, 0, 0);
    api->file_read(g_cloudFile, pixels, 0x10000, &g_cloudBytes);
    api->file_close(g_cloudFile);

    unsigned high = g_cloudDensity >> 8;
    unsigned coverage = high > 0xe0 ? 0x80 : (high * 0xed) >> 8;
    if (coverage < 0x80) {
        unsigned width = coverage * 2;
        unsigned threshold = 0xff - width;
        for (unsigned i = 0; i < 0x10000; ++i) {
            // The 8-bit quotient overflows for 255 in retail. COMBATFS.EXE handles
            // the exception and continues with 255.
            unsigned intensity = 0;
            if (pixels[i] == 0xff)
                intensity = 0xff;
            else if (pixels[i] >= threshold)
                intensity = ((pixels[i] - threshold) << 8) / width;
            pixels[i] = g_textureBase + (intensity >> g_textureShift);
        }
    } else {
        unsigned width = 0xff - (coverage - 0x80) * 2;
        for (unsigned i = 0; i < 0x10000; ++i) {
            unsigned intensity = pixels[i] >= width ? 0xff : (pixels[i] << 8) / width;
            pixels[i] = g_textureBase + (intensity >> g_textureShift);
        }
    }

    g_cloudTarget[5] = '0' + g_textureLayer;
    api->resource_string_get(0x9006, g_cloudPath, sizeof(g_cloudPath));
    api->file_path_make(g_cloudPath, NULL, g_cloudPath, g_cloudTarget);
    api->file_attributes_get(&g_cloudAttributes, g_cloudPath, TYPE_R8);
    g_cloudAttributes &= ~2UL;
    api->file_attributes_set(g_cloudAttributes, g_cloudPath, TYPE_R8);
    // Retail defect: both failures return with EDI on the pixel buffer (0x20937622)
    // and leave the texture locked. UpdateCloudTextures goes on using the buffer as
    // GLOBAL. It reads the upper layer from the pixels and stores the haze height
    // in them.
    if (api->file_open(&g_cloudFile, g_cloudPath, TYPE_R8, OPEN_READ_WRITE) ||
        api->file_write(g_cloudFile, pixels, 0x10000, &g_cloudBytes)) {
        state = (GLOBAL*)pixels;
        return false;
    }
    api->file_close(g_cloudFile);
    ImportTable.graphics2d.link->unlockTexture(state->txtr_seg, 2);
    return true;
}

// GLOBAL: MAIN 0x2094cc5c
LATLONALT g_cumulusSeed;
// GLOBAL: MAIN 0x2094cc74
LATLONALT g_cumulusOrigin;
// GLOBAL: MAIN 0x2094cc8c
LATLONALT g_cumulusPositions[16];
// GLOBAL: MAIN 0x2094ce0c
LATLONALT g_cumulusDrawings[16];
// GLOBAL: MAIN 0x2094cfa6
unsigned short g_gridDelay;
// GLOBAL: MAIN 0x2094cfa8
unsigned short g_cumulusHeight;
// GLOBAL: MAIN 0x2094cfaa
unsigned long g_outerCloudBias;
// GLOBAL: MAIN 0x2094cfae
unsigned long g_middleCloudBias;
// GLOBAL: MAIN 0x2094cfb2
unsigned long g_innerCloudBias;
// GLOBAL: MAIN 0x2094cfb6
PBH32 g_cumulusAttitude;
// GLOBAL: MAIN 0x2094cfce
long g_cumulusSpacing = 1;
// GLOBAL: MAIN 0x2094cfd2
unsigned short g_cumulusReady;
// GLOBAL: MAIN 0x2094cfd4
unsigned short g_cloudSeedPairs[16][2];
// GLOBAL: MAIN 0x2094d02e
long g_windLongitude;
// GLOBAL: MAIN 0x2094d032
long g_windLongitudeHigh;
// GLOBAL: MAIN 0x2094d036
long g_windLatitude;
// GLOBAL: MAIN 0x2094d1e0
unsigned short g_gridUpdated;
// GLOBAL: MAIN 0x2094d1e2
unsigned short g_lastCumulusLatitude = 0x7fff;
// GLOBAL: MAIN 0x2094d1e4
unsigned short g_lastCumulusLongitude = 0x7fff;

static void SetCumulusLatitude(unsigned index, short seed);
static void SetCumulusLongitude(unsigned index, short seed);

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x209378b7
// FUNCTION: MAIN 0x209378b7
void TestCumulusVisibility()
{
    GLOBAL* state = ImportTable.global.state;
    const VISUALCUMULUS& cloud = state->visual_cloud_cumulus;
    unsigned short altitude = (unsigned short)state->plane0time.alt.i;
    if (state->rbias < g_innerCloudBias && altitude <= cloud.altitude &&
        altitude >= (unsigned short)(cloud.altitude - cloud.thick)) {
        g_skyCloudFlags |= 0x8007;
    } else if (state->rbias < g_middleCloudBias) {
        g_skyCloudFlags = (g_skyCloudFlags & ~6) | 4;
    } else if (state->rbias < g_outerCloudBias) {
        g_skyCloudFlags = (g_skyCloudFlags & ~6) | 2;
    }
}

// Retail is hand-written assembly. EDI supplies GLOBAL.
// Original: MAIN.DLL 0x20937935
// FUNCTION: MAIN 0x20937935
static void ResetCumulus(GLOBAL* state)
{
    const VISUALCUMULUS& cloud = state->visual_cloud_cumulus;
    if (!cloud.active || !cloud.altitude || !g_cumulusReady)
        return;
    unsigned short height = cloud.altitude + cloud.thick;
    if (g_cumulusHeight != height) {
        g_cumulusHeight = height;
        g_resetCumulus = 1;
    }
    if (!g_resetCumulus)
        return;
    g_resetCumulus = 0;
    g_cumulusSeed.lat.f = state->seed8_lat.f;
    g_cumulusSeed.lat.i = state->seed8_lat.i;
    if (!g_gridDelay) {
        g_cumulusOrigin.lat.f = g_cumulusSeed.lat.f;
        g_cumulusOrigin.lat.i = g_cumulusSeed.lat.i;
    }
    g_cumulusSeed.lon.lo = state->seed8_lon.lo;
    g_cumulusSeed.lon.hi = state->seed8_lon.hi;
    if (!g_gridDelay) {
        g_cumulusOrigin.lon.lo = g_cumulusSeed.lon.lo;
        g_cumulusOrigin.lon.hi = g_cumulusSeed.lon.hi;
    }

    g_cumulusSpacing = (long)(0x100000000ui64 / g_skyScenery.cumulusScale);
    CumulusShape& shape = g_skyScenery.cumulusShape;
    short depth = -(cloud.thick >> 2);
    shape.corners[0][2] = shape.corners[1][2] = depth;
    unsigned long width = (cloud.thick * 0xcccdUL) >> 16;
    short halfWidth = (short)(width >> 2);
    shape.corners[1][0] = shape.corners[2][0] = halfWidth;
    shape.corners[0][0] = shape.corners[3][0] = -halfWidth;
    g_innerCloudBias = (width * 0xc000) >> 8;
    g_middleCloudBias = (width * 0xd99a) >> 8;
    g_outerCloudBias = (width * 0xffff) >> 8;

    for (unsigned i = 0; i < 16; ++i) {
        if (!g_gridDelay)
            g_cloudSeedPairs[i][0] = (unsigned short)ImportTable.utilities.link->random();
        SetCumulusLatitude(i, g_cloudSeedPairs[i][0]);
        if (!g_gridDelay)
            g_cloudSeedPairs[i][1] = (unsigned short)ImportTable.utilities.link->random();
        SetCumulusLongitude(i, g_cloudSeedPairs[i][1]);
        state = ImportTable.global.state;
        g_cumulusPositions[i].alt.i = (g_cumulusPositions[i].alt.i & 0xffff0000) |
                                      state->visual_cloud_cumulus.altitude;
        g_cumulusDrawings[i].alt.f = state->plane0time.alt.f;
        g_cumulusDrawings[i].alt.i = state->plane0time.alt.i;
    }
}

// Retail is hand-written assembly. EDI supplies the position offset, AX the seed.
// Original: MAIN.DLL 0x20937bba
// FUNCTION: MAIN 0x20937bba
static void SetCumulusLatitude(unsigned index, short seed)
{
    long delta = (long)(((__int64)seed * g_cumulusSpacing) >> 16);
    long latitude = g_cumulusOrigin.lat.i + delta;
    g_cumulusPositions[index].lat.i = latitude;
    g_cumulusDrawings[index].lat.i = latitude;
}

// Retail is hand-written assembly. EDI supplies the position offset, AX the seed.
// Original: MAIN.DLL 0x20937bda
// FUNCTION: MAIN 0x20937bda
static void SetCumulusLongitude(unsigned index, short seed)
{
    __int64 delta = (__int64)seed * g_cumulusSpacing;
    g_cloudLongitudeStep.lo = (unsigned short)delta;
    g_cloudLongitudeStep.hi = (unsigned long)(delta >> 16);
    ImportTable.utilities.link->metersToLongitude(&g_cloudLongitudeStep, &g_cumulusOrigin.lat,
                                       &g_cloudLatitudeStep);
    unsigned long longitude = g_cumulusOrigin.lon.hi + g_cloudLatitudeStep.i;
    g_cumulusPositions[index].lon.hi = longitude;
    g_cumulusDrawings[index].lon.hi = longitude;
}

// Reconstruction helper for the unaligned ADD/ADC pairs in MoveCumulus.
template<class Integer>
static void AddCloudDrift(unsigned short& fraction, Integer& whole,
                          unsigned short& pad, __int64 wind)
{
    unsigned __int64 coordinate = ((unsigned __int64)(unsigned long)whole << 16) | fraction;
    coordinate += wind;
    fraction = (unsigned short)coordinate;
    whole = (Integer)(coordinate >> 16);
    pad += (unsigned short)(coordinate >> 48);
}

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x20937c66
// FUNCTION: MAIN 0x20937c66
void MoveCumulus()
{
    GLOBAL* state = ImportTable.global.state;
    if (!state->visual_cloud_cumulus.active || !state->visual_cloud_cumulus.altitude)
        return;
    ResetCumulus(state);
    state = ImportTable.global.state;
    g_cumulusAttitude.heading = state->visual_time.heading;
    g_cumulusAttitude.pitch = (g_cumulusAttitude.pitch & 0xffff) | 0xc0000000;
    GetCloudWind(state->visual_cloud_cumulus.altitude, g_windLongitude, g_windLatitude);
    g_cloudLongitudeStep.lo = (unsigned short)g_windLongitude;
    g_cloudLongitudeStep.hi = g_windLongitude >> 16;
    ImportTable.utilities.link->metersToLongitude(&g_cloudLongitudeStep, &g_cumulusOrigin.lat,
                                       &g_cloudLatitudeStep);
    g_windLongitude = ((unsigned long)g_cloudLatitudeStep.i << 16) | g_cloudLatitudeStep.f;
    g_windLongitudeHigh = g_cloudLatitudeStep.i >> 16;

    state = ImportTable.global.state;
    for (unsigned i = 0; i < 16; ++i) {
        LATLONALT& position = g_cumulusPositions[i];
        LATLONALT& drawing = g_cumulusDrawings[i];
        drawing.alt.f = state->plane0time.alt.f;
        drawing.alt.i = state->plane0time.alt.i;
        __int64 wind = (__int64)g_windLongitudeHigh * 0x100000000i64 +
                       (unsigned long)g_windLongitude;
        AddCloudDrift(position.lon.lo, position.lon.hi, position.alt.pad, wind);
        AddCloudDrift(drawing.lon.lo, drawing.lon.hi, drawing.alt.pad, wind);
        AddCloudDrift(position.lat.f, position.lat.i, position.lon.pad, g_windLatitude);
        AddCloudDrift(drawing.lat.f, drawing.lat.i, drawing.lon.pad, g_windLatitude);
    }
}

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x20937dbe
// FUNCTION: MAIN 0x20937dbe
void UpdateCumulusGrid()
{
    GLOBAL* state = ImportTable.global.state;
    if (!state->visual_cloud_cumulus.active || !state->visual_cloud_cumulus.altitude)
        return;
    g_gridUpdated = 0;
    for (unsigned i = 0; i < 16; ++i) {
        if (g_skyScenery.cumulusVisible[i])
            continue;
        if (!g_gridUpdated) {
            g_gridUpdated = 1;
            long spacing = (unsigned long)g_cumulusSpacing >> 2;
            long latitude = state->plane0time.lat.i - g_cumulusSeed.lat.i;
            long cell = latitude / spacing;
            if ((unsigned short)cell != g_lastCumulusLatitude) {
                g_lastCumulusLatitude = (unsigned short)cell;
                if (!g_gridDelay)
                    g_cumulusOrigin.lat.i = g_cumulusSeed.lat.i + cell * spacing;
            }

            // Retail stores the high word of the spacing in both halves.
            unsigned long high = (unsigned long)spacing >> 16;
            g_cloudLongitudeStep.lo = 0;
            g_cloudLongitudeStep.hi = (high << 16) | high;
            ImportTable.utilities.link->metersToLongitude(&g_cloudLongitudeStep,
                &state->plane0time.lat, &g_cloudLatitudeStep);
            spacing = g_cloudLatitudeStep.i;
            state = ImportTable.global.state;
            long longitude = state->plane0time.lon.hi - g_cumulusSeed.lon.hi;
            cell = longitude / spacing;
            if ((unsigned short)cell != g_lastCumulusLongitude) {
                g_lastCumulusLongitude = (unsigned short)cell;
                if (!g_gridDelay)
                    g_cumulusOrigin.lon.hi = g_cumulusSeed.lon.hi + cell * spacing;
            }
        }
        SetCumulusLatitude(i, g_cloudSeedPairs[i][0]);
        SetCumulusLongitude(i, g_cloudSeedPairs[i][1]);
    }
    for (int j = 15; j >= 0; --j)
        g_skyScenery.cumulusVisible[j] = 0;
    if (g_gridDelay)
        --g_gridDelay;
}
