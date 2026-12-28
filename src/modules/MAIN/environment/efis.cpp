#include "environment/environment.h"

struct EfisState {
    unsigned long bearingScale;
    long depthScale;
    LATLONALT point;
    unsigned long unknown20[2];
    unsigned long bearing;
    LATLONALT convertedStation;
    LATLONALT lastStation;
    LATLONALT station;
    LATLONALT direction;
    LATLONALT drift;
    LATLONALT start;
    int drifting;
    int refresh;
    unsigned short depth;
    unsigned short type;
    short sine;
    short cosine;
    unsigned short unknownCC;
};

// GLOBAL: MAIN 0x2094c9c0
EfisState g_efis = { 182, 1030 };

#pragma pack(push, 2)
struct EfisCommands {
    unsigned short setBase;
    EfisState* base;
    unsigned short words[9];
};

struct EfisMarkerCommands {
    EfisCommands header;
    unsigned short geometry[137];
};
#pragma pack(pop)

// GLOBAL: MAIN 0x2094ca8e
EfisCommands g_efisOrigin = {
    0x89, &g_efis, { 0x4c, 16, 0, 1, 0, 0, 1, 8, 0x22 }
};

// GLOBAL: MAIN 0x2094caa6
EfisMarkerCommands g_efisMarker = {
    { 0x89, &g_efis, { 0x4c, 22, 0, 0, 0, 0, 1, 8, 0x3b } },
    {
        8, 32, 0x22, 3, 3, 0xc6, 14, 14, 0xd6, 70, 26, 0x96, 4,
        25, 20, 0, -25, 20, 0, -25, -20, 0, 25, -20, 0,
        0x51, 0xf00f, 15, 150, 16, 151, 16, 152, 16, 153, 16, 150, 0x22,
        26, 0x96, 10, 10, 0, 35, -10, 0, 35, -10, 0, -35, 10, 0, -35,
        0, 0, 16, 0, 0, 8, 0, 0, 4, 0, 0, -4, 0, 0, -8, 0, 0, -16,
        0x52, 0xf014, 0x51, 0xf000, 0x3e, 4, 0, 0x7fff, 0, 0, 0, 150, 151, 152, 153,
        0x3e, 4, 0, 0x8001, 0, 0, 0, 150, 151, 152, 153,
        15, 154, 16, 155, 15, 156, 16, 157, 15, 158, 16, 159, 0x22,
        26, 0x96, 4, 10, 5, 0, -10, 5, 0, 0, 5, 0, 0, -25, 0,
        0x51, 0xf00f, 15, 150, 16, 151, 15, 152, 16, 153, 0x22
    }
};

static bool RefreshEfis();
static bool SaveEfisStation();
static bool GetEfisStation(LATLONALT*& station, unsigned long& bearing, unsigned short& depth);
static void SetEfisDirection();
static void StartEfisDrift();
static void DrawEfisDrift();
static void FindEfisOrigin();
static void DrawEfisMarker();
static void DrawEfisCommands(EfisCommands* commands);
static void CheckEfisStation();

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x20936180
// FUNCTION: MAIN 0x20936180
void DrawEfis()
{
    GLOBAL* state = ImportTable.global.state;
    const VIEWBLOCK* view = state->pcurrent_viewblock;
    if (!view || view->view_type != VIEW_TYPE_NORMAL ||
        view->view_mode > VIEW_MODE_VIRTUAL_COCKPIT || view->view_dir != VIEW_DIR_FORWARD)
        return;

    CheckEfisStation();
    if ((state->efis_init_flag & 1) && !RefreshEfis())
        return;

    g_efis.type = state->efis_type;
    if (g_efis.drifting) {
        if (state->efis_init_flag & 2)
            DrawEfisDrift();
        else
            g_efis.drifting = 0;
    }
    if (state->efis_mode == 2)
        g_efis.station.alt.i = (short)state->efis_altit;

    UtilityLinkage* utilities = ImportTable.utilities.link;
    utilities->copyPosition(&g_efis.point, &g_efis.station);
    DrawEfisMarker();
    unsigned long initialBias = state->rbias;
    utilities->addPositions(&g_efis.point, &g_efis.point, &g_efis.direction);
    DrawEfisMarker();
    if (initialBias >= state->rbias)
        g_efis.refresh = 1;

    unsigned count = 3;
    if (state->efis_depth == 1)
        count = 7;
    if (state->efis_depth == 2)
        count = 15;
    for (unsigned i = 0; i < count; ++i) {
        utilities->addPositions(&g_efis.point, &g_efis.point, &g_efis.direction);
        DrawEfisMarker();
    }
    utilities->copyPosition(&g_efis.point, &g_efis.station);
    utilities->subtractPositions(&g_efis.point, &g_efis.point, &g_efis.direction);
    DrawEfisMarker();
    if (initialBias >= state->rbias)
        g_efis.refresh = 1;

    for (i = 0; i < count; ++i) {
        utilities->subtractPositions(&g_efis.point, &g_efis.point, &g_efis.direction);
        DrawEfisMarker();
    }
    if (g_efis.refresh)
        FindEfisOrigin();
}

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x209363ca
// FUNCTION: MAIN 0x209363ca
static bool RefreshEfis()
{
    if (!SaveEfisStation())
        return false;
    SetEfisDirection();
    FindEfisOrigin();

    GLOBAL* state = ImportTable.global.state;
    if (state->efis_init_flag & 2) {
        if (state->efis_mode == 2)
            g_efis.station.alt.i = (short)state->efis_altit;
        StartEfisDrift();
    }
    state->efis_init_flag &= ~1;
    return true;
}

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x2093640b
// FUNCTION: MAIN 0x2093640b
static bool SaveEfisStation()
{
    LATLONALT* station;
    if (!GetEfisStation(station, g_efis.bearing, g_efis.depth))
        return false;
    UtilityLinkage* utilities = ImportTable.utilities.link;
    utilities->copyPosition(&g_efis.lastStation, station);
    utilities->copyPosition(&g_efis.station, station);
    return true;
}

#pragma pack(push, 1)
struct EfisNavaid {
    unsigned char unknown00[24];
    unsigned short active;
    short reference;
    unsigned char flags;
    unsigned char unknown1D;
    short bearing;
    unsigned char unknown20[33];
    unsigned char position[8];
    unsigned char unknown49;
    short depth;
};

struct VOR_ADF_INFO {
    EfisNavaid* stations[2];
};
#pragma pack(pop)

// Retail returns the position in EBX, bearing in EAX, depth in CX and failure in carry.
// Retail is hand-written assembly.
// Original: MAIN.DLL 0x20936470
// FUNCTION: MAIN 0x20936470
static bool GetEfisStation(LATLONALT*& station, unsigned long& bearing, unsigned short& depth)
{
    GLOBAL* state = ImportTable.global.state;
    VOR_ADF_INFO* info = state->vor_info_ptr;
    short radial = (short)state->vor1_obi;
    EfisNavaid* navaid = info->stations[0];
    if (state->efis_mode != 4) {
        if (state->efis_mode != 2)
            return false;
        if (state->efis_navaid) {
            radial = (short)state->vor2_obi;
            navaid = info->stations[1];
        }
    }
    if (!navaid || !navaid->active)
        return false;

    unsigned __int64 scaled = (unsigned __int64)(unsigned long)radial * g_efis.bearingScale;
    unsigned long angle = (unsigned long)scaled - navaid->reference;
    unsigned short range = (unsigned short)(scaled >> 32);
    if (state->efis_mode == 4) {
        if (!(navaid->flags & 0x80))
            return false;
        range = (unsigned short)((navaid->depth * g_efis.depthScale) >> 8);
        angle = navaid->bearing;
        ImportTable.utilities.link->convertPosition24(navaid->position, &g_efis.convertedStation);
        station = &g_efis.convertedStation;
    } else {
        if (navaid->flags & 0x80)
            return false;
        station = (LATLONALT*)navaid;
    }
    depth = range;
    bearing = angle << 16;
    return true;
}

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x2093652c
// FUNCTION: MAIN 0x2093652c
static void SetEfisDirection()
{
    GLOBAL* state = ImportTable.global.state;
    unsigned shift = state->efis_density < 3 ? 3 - state->efis_density : 0;
    UtilityLinkage* utilities = ImportTable.utilities.link;
    utilities->sinCos((short)(g_efis.bearing >> 16), &g_efis.sine, &g_efis.cosine);

    LATLONALT& delta = g_efis.direction;
    long latitude = g_efis.cosine * (256 << shift);
    delta.lat.f = (unsigned short)latitude;
    delta.lat.i = latitude >> 16;
    long longitude = g_efis.sine * (256 << shift);
    delta.lon.lo = (unsigned short)longitude;
    delta.lon.hi = longitude >> 16;
    utilities->metersToLongitude(&delta.lon, &state->plane0time.lla.lat, &delta.lon);
    long altitude = -g_efis.depth * (16 << shift);
    delta.alt.f = (unsigned short)altitude;
    delta.alt.i = altitude >> 16;
}

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x2093661e
// FUNCTION: MAIN 0x2093661e
static void StartEfisDrift()
{
    UtilityLinkage* utilities = ImportTable.utilities.link;
    utilities->copyPosition(&g_efis.start, &g_efis.station);
    utilities->subtractPositions(&g_efis.drift, &g_efis.station,
                      &ImportTable.global.state->plane0time.lla);
    utilities->shiftRight48(&g_efis.drift.lat, &g_efis.drift.lat, 4);
    utilities->shiftRight48(&g_efis.drift.lon, &g_efis.drift.lon, 4);
    utilities->shiftRight48(&g_efis.drift.alt, &g_efis.drift.alt, 4);
    g_efis.drifting = 1;
}

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x20936712
// FUNCTION: MAIN 0x20936712
static void DrawEfisDrift()
{
    UtilityLinkage* utilities = ImportTable.utilities.link;
    utilities->copyPosition(&g_efis.point, &g_efis.start);
    DrawEfisMarker();
    if (ImportTable.global.state->rbias <= 0x40000) {
        g_efis.drifting = 0;
        return;
    }
    unsigned long bearing = g_efis.bearing;
    g_efis.bearing += 0x40000000;
    for (int i = 0; i < 15; ++i) {
        utilities->subtractPositions(&g_efis.point, &g_efis.point, &g_efis.drift);
        DrawEfisMarker();
    }
    g_efis.bearing = bearing;
}

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x209367b1
// FUNCTION: MAIN 0x209367b1
static void FindEfisOrigin()
{
    GLOBAL* state = ImportTable.global.state;
    UtilityLinkage* utilities = ImportTable.utilities.link;
    utilities->copyPosition(&g_efis.point, &g_efis.station);
    DrawEfisCommands(&g_efisOrigin);

    unsigned long bias = state->rbias;
    bool moved = false;
    for (;;) {
        utilities->addPositions(&g_efis.point, &g_efis.point, &g_efis.direction);
        DrawEfisCommands(&g_efisOrigin);
        if (bias == state->rbias || (bias < state->rbias && moved))
            break;
        if (bias < state->rbias) {
            utilities->copyPosition(&g_efis.point, &g_efis.station);
            bias = state->rbias;
            for (;;) {
                utilities->subtractPositions(&g_efis.point, &g_efis.point, &g_efis.direction);
                DrawEfisCommands(&g_efisOrigin);
                if (bias <= state->rbias)
                    break;
                utilities->copyPosition(&g_efis.station, &g_efis.point);
                bias = state->rbias;
            }
            break;
        }
        utilities->copyPosition(&g_efis.station, &g_efis.point);
        bias = state->rbias;
        moved = true;
    }
    g_efis.refresh = 0;
}

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x20936943
// FUNCTION: MAIN 0x20936943
static void DrawEfisMarker()
{
    g_efisMarker.header.words[8] = g_efis.point.alt.i >= (ImportTable.global.state->ground_alt >> 8)
        ? 0x3b : 0x22;
    DrawEfisCommands(&g_efisMarker.header);
}

// Retail takes the scenery commands in ESI.
// Retail is hand-written assembly.
// Original: MAIN.DLL 0x20936974
// FUNCTION: MAIN 0x20936974
static void DrawEfisCommands(EfisCommands* commands)
{
    GLOBAL* state = ImportTable.global.state;
    unsigned short visibility = state->average_visib_filtered.visib;
    state->average_visib_filtered.visib = 0x7fff;
    ImportTable.graphics3d.link->runScenery(commands);
    state->average_visib_filtered.visib = visibility;
}

// Retail is hand-written assembly.
// Original: MAIN.DLL 0x209369af
// FUNCTION: MAIN 0x209369af
static void CheckEfisStation()
{
    LATLONALT* station;
    unsigned long bearing;
    unsigned short depth;
    if (!GetEfisStation(station, bearing, depth) ||
        ImportTable.utilities.link->equalPositions(station, &g_efis.lastStation) != 1 ||
        bearing != g_efis.bearing || depth != g_efis.depth)
        ImportTable.global.state->efis_init_flag |= 1;
}
