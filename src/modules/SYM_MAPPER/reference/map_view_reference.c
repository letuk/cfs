// C reference for map/map_view.asm. The register arguments of the two
// matrix routines are explicit here. Only the reference image uses this file.

#include "map/symbolic_map.h"

enum {
    ZOOM_INTERVAL = 128,
    QUARTER_TURN = 0x4000,
    Q15_ONE = 0x7fff,
    DAYLIGHT = 1,
    HALF_BRIGHTNESS = 0x8000,
    PANEL_SHADE = 0x6800,
    PANEL_DENSITY = 0x9000,
    MAP_VISIBILITY = 0x7f00
};

enum {
    DEFINE_VERTICES = 0x1a,
    VERTEX_FORMAT = 2,
    BEGIN_FACE = 5,
    FIRST_VERTEX = 0x0f,
    NEXT_VERTEX = 0x10,
    END_FACE = 8,
    END_OBJECT = 0x22,
    PANEL_EXTENT = 10
};

struct SearchArea {
    int position[3];
    int horizontalRange;
    int verticalRange;
    void (*update)(void);
};

void UpdateSearchArea(void);

struct SearchArea g_mapSearchArea = { { 0, 0, 0 }, 9000, 300, UpdateSearchArea };
SIF48 g_viewAltitude;
static unsigned short pitch, bank, heading;
static short pitchSin, bankSin, headingSin, pitchCos, bankCos, headingCos;
static AWIND* renderWindow;
static VIEWBLOCK* renderView;

// The vertex format and the argument of END_FACE are unknown.
static const short panelShade[] = {
    DEFINE_VERTICES, 0, 4,
     PANEL_EXTENT,  PANEL_EXTENT, VERTEX_FORMAT,
    -PANEL_EXTENT,  PANEL_EXTENT, VERTEX_FORMAT,
    -PANEL_EXTENT, -PANEL_EXTENT, VERTEX_FORMAT,
     PANEL_EXTENT, -PANEL_EXTENT, VERTEX_FORMAT,
    BEGIN_FACE, FIRST_VERTEX, 0, NEXT_VERTEX, 1, NEXT_VERTEX, 2, NEXT_VERTEX, 3,
    END_FACE, END_OBJECT, 0, 0
};

// The retail table skips the 18-bit mask. Its last six knots are zero.
static const long zoomHeights[28] = {
    0x0000000f, 0x0000003f, 0x0000007f, 0x000000ff,
    0x000001ff, 0x000003ff, 0x000007ff, 0x00000fff,
    0x00001fff, 0x00003fff, 0x00007fff, 0x0000ffff,
    0x0001ffff, 0x0007ffff, 0x000fffff, 0x001fffff,
    0x003fffff, 0x007fffff, 0x00ffffff, 0x01ffffff,
    0x03ffffff, 0x07ffffff
};

// The low byte of the expanded fraction is always 0xff.
#define EXPAND_HEIGHT(out, whole, fraction) \
    do { \
        (out)->i = (long)(((unsigned long)(whole) << 8) | ((fraction) >> 8)); \
        (out)->f = (unsigned short)(((fraction) << 8) | 0xff); \
    } while (0)

// Original: SYM_MAPPER.DLL 0x20a92892
void GetZoomAltitude(const unsigned short* zoom, SIF48* altitude)
{
    unsigned index = *zoom / ZOOM_INTERVAL;
    unsigned offset = *zoom % ZOOM_INTERVAL;
    long lower = zoomHeights[index];
    long difference = zoomHeights[index + 1] - lower;
    long height = lower + (long)(((signed __int64)difference * offset) >> 7);

    // Retail uses only the signed high word for the whole part.
    EXPAND_HEIGHT(altitude, height >> 16, (unsigned short)height);
}

static void ResolveMapAngles(ROTMTRX* matrix, unsigned short pitchAngle,
                             unsigned short bankAngle, unsigned short headingAngle);
static void ComposeMapMatrix(ROTMTRX* matrix);

// Original: SYM_MAPPER.DLL 0x20a9291c
static void BuildMapMatrix(ROTMTRX* matrix)
{
    ResolveMapAngles(matrix, pitch, bank, heading);
}

// Original: SYM_MAPPER.DLL 0x20a92940
static void ResolveMapAngles(ROTMTRX* matrix, unsigned short pitchAngle,
                             unsigned short bankAngle, unsigned short headingAngle)
{
    UtilityLinkage* utility = ImportTable.utility.link;
    utility->sinCos(bankAngle, &bankSin, &bankCos);
    utility->sinCos(pitchAngle, &pitchSin, &pitchCos);
    utility->sinCos(headingAngle, &headingSin, &headingCos);
    ComposeMapMatrix(matrix);
}

// Each multiplication discards the low 15 bits before the next operation.
#define Q15_PRODUCT(a, b) ((short)(((long)(a) * (b)) >> 15))

// Original: SYM_MAPPER.DLL 0x20a929dd
static void ComposeMapMatrix(ROTMTRX* matrix)
{
    short cosHeadingSinBank = Q15_PRODUCT(headingCos, bankSin);
    short cosHeadingCosBank = Q15_PRODUCT(headingCos, bankCos);
    short sinHeadingSinBank = Q15_PRODUCT(headingSin, bankSin);
    short sinHeadingCosBank = Q15_PRODUCT(headingSin, bankCos);

    matrix->m1 = cosHeadingCosBank + Q15_PRODUCT(sinHeadingSinBank, pitchSin);
    matrix->m2 = Q15_PRODUCT(sinHeadingCosBank, pitchSin) - cosHeadingSinBank;
    matrix->m3 = Q15_PRODUCT(headingSin, pitchCos);
    matrix->m4 = Q15_PRODUCT(bankSin, pitchCos);
    matrix->m5 = Q15_PRODUCT(bankCos, pitchCos);
    matrix->m6 = -pitchSin;
    matrix->m7 = Q15_PRODUCT(cosHeadingSinBank, pitchSin) - sinHeadingCosBank;
    matrix->m8 = sinHeadingSinBank + Q15_PRODUCT(cosHeadingCosBank, pitchSin);
    matrix->m9 = Q15_PRODUCT(pitchCos, headingCos);
}

// Original: SYM_MAPPER.DLL 0x20a92b6b
static void DrawPanelShade(void)
{
    GLOBAL* state = ImportTable.global.state;
    unsigned short density;
    ROTMTRX identity;
    ROTMTRX* misplaced;

    if ((state->time_of_day_master & DAYLIGHT) || !state->panel_lights ||
        state->brightness >= HALF_BRIGHTNESS)
        return;

    state->visual_position.x = 0;
    state->visual_position.y = 0;
    state->visual_position.z = 0;

    // Retail adds the GLOBAL address to the local address on every store.
    // The resulting writes can fault. The matrix passed to G3D is uninitialized.
    misplaced = (ROTMTRX*)((unsigned long)&identity + (unsigned long)state);
    misplaced->m1 = misplaced->m5 = misplaced->m9 = Q15_ONE;
    misplaced->m2 = misplaced->m3 = misplaced->m4 = 0;
    misplaced->m6 = misplaced->m7 = misplaced->m8 = 0;
    ImportTable.graphics3D.link->setViewMatrix(&identity);

    state->scolor_var = PANEL_SHADE;
    density = state->shadow_density;
    state->shadow_density = PANEL_DENSITY;
    ImportTable.graphics3D.link->drawObject(panelShade);
    state->shadow_density = density;
}

// Original: SYM_MAPPER.DLL 0x20a92c78
void PrepareMapView(ROTMTRX* matrix)
{
    GLOBAL* state = ImportTable.global.state;
    SIF48 height;
    unsigned long fraction;

    pitch = QUARTER_TURN;
    bank = 0;
    heading = (unsigned short)(state->plane0time.pbh.heading >> 16);
    state->xfrm_zoom_c = 1;
    GetZoomAltitude(&state->pcurrent_viewblock->map_data.zoom_level, &height);

    // Add signed 16.16 ground altitude to twice the zoom height.
    fraction = 2UL * height.f + (unsigned short)state->ground_alt;
    g_viewAltitude.i = 2 * height.i + (state->ground_alt >> 16) + (fraction >> 16);
    g_viewAltitude.f = (unsigned short)fraction;
    EXPAND_HEIGHT(&state->visual_time.lla.alt, g_viewAltitude.i, g_viewAltitude.f);

    renderWindow = state->pcurrent_awind;
    renderView = renderWindow->viewblock;
    ImportTable.api.link->memory_copy(&state->visual_time.llapbh,
                                      &renderView->map_data.center_location,
                                      sizeof(SIF48) + sizeof(ANGL48));
    BuildMapMatrix(matrix);
    state->xfrm_zoom_f = Q15_ONE;
    ImportTable.window.link->scaleViewMatrix(matrix);
}

static void RenderMapLayers(AWIND* window);

// Original: SYM_MAPPER.DLL 0x20a92da6
void DrawMapView(AWIND* window)
{
    GLOBAL* state;
    unsigned short visibility;
    int horizon;

    renderWindow = window;
    ImportTable.main.link->checkSearchArea(&g_mapSearchArea);
    state = ImportTable.global.state;
    UpdateMap(window);
    visibility = state->average_visib_filtered.visib;
    state->average_visib_filtered.visib = MAP_VISIBILITY;
    horizon = state->generate_horizon;
    // The saved surface type and condition are discarded in retail.
    RenderMapLayers(window);
    state->generate_horizon = horizon;
    state->average_visib_filtered.visib = visibility;
}

// Original: SYM_MAPPER.DLL 0x20a92e3e
static void RenderMapLayers(AWIND* window)
{
    GLOBAL* state = ImportTable.global.state;
    unsigned short crash, texture;
    AWIND* current;

    state->watcol = state->c_water_map;
    state->gndcol = state->c_ground_map;
    state->time_of_day = DAYLIGHT;
    state->map_view = 1;
    crash = state->crash_flag;
    texture = state->ground_texture;
    state->ground_texture = state->map_ground_textures;
    ImportTable.window.link->drawView(renderWindow);
    state->ground_texture = texture;
    DrawPanelShade();
    state->crash_flag = crash;
    state->map_view = 0;

    current = state->pcurrent_awind;
    DrawMapGrid(current);
    DrawAirports(current);
}
