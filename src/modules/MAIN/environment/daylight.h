#ifndef MAIN_DAYLIGHT_H
#define MAIN_DAYLIGHT_H

#include "module/functions.h"

extern SIF48 g_cloudLatitudeStep;
extern ANGL48 g_cloudLongitudeStep;
extern short g_seasonSine;
extern short g_seasonCosine;
short MultiplyFraction(short a, short b);

struct CloudTextureOffset {
    long x;
    long z;
};
extern CloudTextureOffset g_layerOffsets[2];

#pragma pack(push, 1)
struct LayerHeader {
    unsigned short call;
    unsigned short* commands;
    unsigned short place;
    unsigned short length;
    unsigned short unknown0A[3];
    unsigned short scale;
    unsigned short unknown12[2];
};

struct LayerPolygon {
    unsigned short first;
    unsigned short count;
    short coordinates[6][3];
    unsigned short color;
    unsigned short colorCode;
    unsigned short opacity;
    unsigned short alpha;
    unsigned short outline;
    unsigned short mask;
    unsigned short points[6][2];
};

struct LayerPatch {
    unsigned short branch;
    unsigned short skip;
    short unknown04;
    unsigned short unknown06;
    unsigned short limit;
    unsigned short unknown0A;
    unsigned short color;
    unsigned short colorCode;
    LayerPolygon polygon;
};

struct LayerScenery {
    LayerHeader header;
    LayerPatch patches[9];
    unsigned short end;
};

struct OvercastScenery {
    LayerHeader header;
    unsigned short vertices;
    unsigned short first;
    unsigned short count;
    short coordinates[4][3];
    unsigned short color;
    unsigned short colorCode;
    unsigned short opacity;
    unsigned short alpha;
    unsigned short outline;
    unsigned short mask;
    unsigned short points[4][2];
    unsigned short end;
};
struct CloudScenery {
    OvercastScenery overcast;
    LayerScenery layer;
};
#pragma pack(pop)

void DrawCumulus();
void UpdateCloudSeeds(unsigned, unsigned);
void DrawLowerCloudLayer();
void DrawUpperCloudLayer();
void SelectLowerCloudTexture();
void SetCloudScale();
void SelectUpperCloudTexture();
void GetCloudWind(unsigned short altitude, long& x, long& z);
void AdvanceCloudTextures();
void LimitCloudVisibility();
void MaximizeCloudVisibility();
void SetFullRenderBias();
void ClearRenderBias();
void RestoreRenderBias();
void SetInsideCloudVisibility();
void RestoreCloudVisibility();
void UpdateCloudContact();
void DrawCloudTexture(unsigned short layer);
bool TestCloudContact(unsigned short layer, short& distance, unsigned short& sampledCell);

#endif
