#include "module/functions.h"
#include <string.h>

// Smoke behind aircraft. Every trail keeps the last positions of its source and
// draws a textured quad at each of them.

enum { smokeTrailCount = 20 };
enum { smokeSegmentCount = 15 };

typedef struct SmokePoint {
    short x;
    short y;
    short z;
} SmokePoint;

// Part of the smoke model that depends on the trail.
typedef struct SmokeShape {
    SmokePoint points[4];
    short textureCommand;
    short textureParameters[4];
    char textureName[12]; // +0x22
    short drawing[29];
} SmokeShape;

// Quad in the scenery language. The words are opcodes with their arguments.
typedef struct SmokeModel {
    short placement[30];
    short pointCommand;
    short firstPoint;
    short pointCount;
    SmokeShape shape; // +0x42
} SmokeModel;
typedef char CheckSmokeModel[sizeof(SmokeModel) == 0xaa ? 1 : -1];

typedef struct SmokeTrail {
    const LATLONALTPBH* source; // Followed position
    LATLONALTPBH position; // +0x04, copy of the source from the last frame
    int type; // +0x28
    int active; // +0x2c
    unsigned short latitudeJitter; // +0x30, toggled in every other frame
    unsigned short longitudeJitter; // +0x32
    short width; // +0x34
    short turnHeight; // +0x36
    unsigned capacity; // +0x38
    unsigned used; // +0x3c
    LATLONALTTPO segments[smokeSegmentCount]; // +0x40, newest first. time is not used.
    SmokeModel* models[smokeSegmentCount]; // +0x298
} SmokeTrail;
typedef char CheckSmokeTrail[sizeof(SmokeTrail) == 0x2d4 ? 1 : -1];

typedef enum SmokeType {
    SMOKE_BLACK = 0,
    SMOKE_WHITE = 1
} SmokeType;

// Handles contain the index of the trail and this marker.
enum {
    SMOKE_HANDLE = 0xf0000,
    SMOKE_INDEX_MASK = 0xff
};

// Template of the models, display/smoke_model.asm. Its parts are separate symbols.
extern SmokeModel g_smokeModel;
extern SmokeShape g_smokeModelShape;
extern char g_smokeModelEnd[];

// Reconstruction helpers for the differences of these symbols.
#define SMOKE_MODEL_SIZE (g_smokeModelEnd - (char*)&g_smokeModel)
#define SMOKE_SHAPE_OFFSET ((char*)&g_smokeModelShape - (char*)&g_smokeModel)

// Texture of each smoke type.
// GLOBAL: MAIN 0x20950200
char* g_smokeTextures[] = { "smoke_bk.r8 ", "smoke_wt.r8 ", "smoke_wt.r8 ", "smoke_wt.r8 " };

// GLOBAL: MAIN 0x20952bf0
static SmokeTrail g_smokeTrails[smokeTrailCount] = { 0 };

// Shape of the model copy that is being changed.
// GLOBAL: MAIN 0x209565e0
SmokeShape* g_smokeShape;

// Starts a trail that follows the position. Returns 0 when it runs or -1.
// Original: MAIN.DLL 0x20942470
// FUNCTION: MAIN 0x20942470
int StartSmoke(const LATLONALTPBH* position, int type, int* handle)
{
    unsigned index = 0;
    unsigned i;

    if ((*handle & SMOKE_HANDLE) && g_smokeTrails[*handle & SMOKE_INDEX_MASK].active == 1)
        return 0;
    for (; index < smokeTrailCount; ++index) {
        if (!g_smokeTrails[index].active) {
            switch (type) {
            case SMOKE_BLACK:
                g_smokeTrails[index].width = 0x950;
                g_smokeTrails[index].turnHeight = 0x3000;
                g_smokeTrails[index].latitudeJitter = 0x10;
                g_smokeTrails[index].longitudeJitter = 0x100;
                break;
            case SMOKE_WHITE:
                g_smokeTrails[index].width = 0x254;
                g_smokeTrails[index].turnHeight = 0xc00;
                g_smokeTrails[index].latitudeJitter = 1;
                g_smokeTrails[index].longitudeJitter = 0x10;
                break;
            default:
                return -1;
            }

            g_smokeTrails[index].capacity = smokeSegmentCount;
            if (ImportTable.api.link->memory_alloc(1, SMOKE_MODEL_SIZE, (void**)&g_smokeTrails[index].models[0], 1))
                return -1;
            ImportTable.api.link->memory_copy(g_smokeTrails[index].models[0], &g_smokeModel, SMOKE_MODEL_SIZE);
            g_smokeShape = (SmokeShape*)((char*)g_smokeTrails[index].models[0] + SMOKE_SHAPE_OFFSET);
            ImportTable.api.link->memory_copy(g_smokeShape->textureName, g_smokeTextures[type], sizeof(g_smokeShape->textureName));
            for (i = 1; i < smokeSegmentCount; ++i) {
                if (ImportTable.api.link->memory_alloc(1, SMOKE_MODEL_SIZE, (void**)&g_smokeTrails[index].models[i], 1))
                    break;
                ImportTable.api.link->memory_copy(g_smokeTrails[index].models[i], g_smokeTrails[index].models[0], SMOKE_MODEL_SIZE);
            }

            g_smokeTrails[index].type = type;
            g_smokeTrails[index].source = position;
            g_smokeTrails[index].position = *position;
            g_smokeTrails[index].used = 0;
            g_smokeTrails[index].active = 1;
            *handle = index | SMOKE_HANDLE;
            return 0;
        }
    }
    return -1;
}

// Moves the segments of all trails back by one frame and draws them.
// Original: MAIN.DLL 0x20942660
// FUNCTION: MAIN 0x20942660
void DrawSmoke(void)
{
    unsigned i;
    unsigned j;
    SmokeModel* model;
    unsigned long turn;
    unsigned long bank;
    short width;
    short height;

    for (i = 0; i < smokeTrailCount; ++i) {
        if (!g_smokeTrails[i].active)
            continue;
        model = g_smokeTrails[i].models[g_smokeTrails[i].capacity - 1];
        memmove(&g_smokeTrails[i].segments[1], &g_smokeTrails[i].segments[0], (g_smokeTrails[i].capacity - 1) * sizeof(LATLONALTTPO));
        memmove(&g_smokeTrails[i].models[1], &g_smokeTrails[i].models[0], (g_smokeTrails[i].capacity - 1) * sizeof(SmokeModel*));
        if (g_smokeTrails[i].used != g_smokeTrails[i].capacity)
            ++g_smokeTrails[i].used;
        g_smokeTrails[i].models[0] = model;
        g_smokeTrails[i].segments[0].llapbh = g_smokeTrails[i].position;

        // Seen from the side the quads lie along the flight path.
        height = g_smokeTrails[i].turnHeight;
        turn = ImportTable.global.state->visual_time.heading - g_smokeTrails[i].segments[0].heading;
        if (turn > 0x15540000 && turn < 0x6aa40000)
            bank = g_smokeTrails[i].segments[0].pitch + 0x3ffc0000;
        else if (turn > 0x954c0000 && turn < 0xea9c0000)
            bank = g_smokeTrails[i].segments[0].pitch - 0x3ffc0000;
        else {
            bank = 0;
            height = g_smokeTrails[i].width;
        }

        width = g_smokeTrails[i].width;
        for (j = 0; j < g_smokeTrails[i].used; ++j) {
            g_smokeTrails[i].segments[j].heading = ImportTable.global.state->visual_time.heading;
            g_smokeTrails[i].segments[j].pitch = ImportTable.global.state->visual_time.pitch - 0x7ff80000;
            g_smokeTrails[i].segments[j].bank = bank;
            g_smokeTrails[i].segments[j].alt.i += j / 13;
            if (j && (ImportTable.global.state->do_chain_6 & 1)) {
                g_smokeTrails[i].segments[j].lat.i ^= g_smokeTrails[i].latitudeJitter;
                g_smokeTrails[i].segments[j].lon.hi ^= g_smokeTrails[i].longitudeJitter;
            }
            g_smokeShape = (SmokeShape*)((char*)g_smokeTrails[i].models[j] + SMOKE_SHAPE_OFFSET);
            if (!bank)
                height = width;
            g_smokeShape->points[0].y = height / 4;
            g_smokeShape->points[1].y = -height * 2;
            g_smokeShape->points[2].y = -height * 2;
            g_smokeShape->points[3].y = height / 4;
            g_smokeShape->points[0].x = -width;
            g_smokeShape->points[1].x = -width;
            g_smokeShape->points[2].x = width;
            g_smokeShape->points[3].x = width;
            ImportTable.graphics3d.link->queueObject(g_smokeTrails[i].models[j], &g_smokeTrails[i].segments[j]);
            width += g_smokeTrails[i].width / 4;
            g_smokeTrails[i].position = *g_smokeTrails[i].source;
        }
    }
}

// Original: MAIN.DLL 0x209428e0
// FUNCTION: MAIN 0x209428e0
void StopSmoke(int* handle)
{
    int index = *handle & SMOKE_INDEX_MASK;

    if (g_smokeTrails[index].active) {
        g_smokeTrails[index].active = 0;
        *handle = 0;
    }
}
