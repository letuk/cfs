#ifndef MAIN_SKY_DATA_H
#define MAIN_SKY_DATA_H

#include "reference/environment/environment.h"
#include "reference/environment/daylight.h"

#pragma pack(push, 2)
struct SceneryBase {
    unsigned short opcode;
    unsigned short* commands;
};

struct SceneryCallback {
    unsigned short opcode;
    void (*function)();
};

struct TextureCommand {
    unsigned short opcode;
    unsigned short flags[7];
    char filename[14];
};

struct CloudTextureCommands {
    unsigned short setup;
    TextureCommand texture;
    unsigned short end;
};

struct SkyVertex {
    unsigned short opcode;
    unsigned short index;
    unsigned short shade;
    short x;
    short y;
    short z;
};

struct SkyBand {
    unsigned short opcode;
    unsigned short index;
    short x;
    short y;
    short z;
};

struct SkyCommands {
    SceneryBase base;
    unsigned short setup[6];
    SkyVertex vertices[12];
    unsigned short branch[4];
    SkyBand bands[4][7];
    unsigned short end;
};

struct CloudPlaneCommands {
    unsigned short setup;
    SceneryBase base;
    unsigned short position[10];
    SceneryCallback draw;
    unsigned short end;
};

struct CloudSurface {
    unsigned short setup;
    SceneryBase base;
    unsigned short position[10];
    SceneryCallback scale;
    unsigned short branch[4];
    TextureCommand texture;
    SceneryCallback select;
    unsigned short skip[4];
};

struct CloudSpan {
    SceneryBase base;
    unsigned short rectangle[5];
};

struct CloudStrip {
    unsigned short opcode;
    unsigned short texture;
    unsigned short start[2];
    unsigned short vertices[4][2];
};

struct CloudOverlay {
    CloudSurface surface;
    CloudSpan span;
    SceneryCallback visibility;
    unsigned short skip[2];
    SceneryCallback restore;
};

struct LowerCloudCommands {
    CloudSurface surface;
    CloudSpan span;
    unsigned short textureSwitch[6];
    SceneryCallback draw;
    unsigned short end;
    unsigned short branches[35];
    SceneryCallback fullBias;
    unsigned short colors[16];
    SceneryCallback restoreBias;
    CloudStrip strips[7];
    unsigned short reset[3];
    CloudStrip farStrips[5];
    unsigned short finish[3];
    SceneryCallback drawLayer;
    CloudOverlay overlays[2];
    unsigned short endOverlay;
};

struct LayeredCloudCommands {
    unsigned short setup;
    SceneryCallback lower;
    unsigned short restore[24];
    CloudSurface surface;
    CloudSpan span;
    unsigned short finish[3];
};

struct UpperCloudCommands {
    CloudSurface surface;
    CloudSpan span;
    SceneryCallback visibility;
    unsigned short skip[2];
    SceneryCallback restore;
    SceneryCallback draw;
    unsigned short end;
    unsigned short branch[2];
    SceneryCallback drawLayer;
    CloudOverlay overlay;
    unsigned short endOverlay;
};

struct HighCloudCommands {
    CloudSurface surface;
    CloudSpan span;
    unsigned short branch[2];
    SceneryCallback draw;
    unsigned short end;
    unsigned short skip[2];
    SceneryCallback drawLayer;
    CloudOverlay overlay;
    unsigned short endOverlay;
};

struct SkyOvercast {
    unsigned short setup;
    SceneryCallback clear;
    SceneryCallback scale;
    unsigned short mesh[50];
    SceneryCallback restore;
    unsigned short end;
    unsigned short flat[14];
    SceneryCallback restoreFlat;
    unsigned short close;
};

struct CloudWispCommands {
    unsigned short setup;
    SceneryBase base;
    unsigned short position[29];
    SceneryCallback clear;
    unsigned short branches[4];
    SceneryCallback restore;
    unsigned short end;
};

struct GroundCommands {
    unsigned short setup;
    unsigned short colorOpcode;
    unsigned short color;
    unsigned short position[17];
    unsigned short scale;
    unsigned short textureFlags[2];
    TextureCommand texture;
    SceneryBase base;
    unsigned short mesh[22];
    unsigned short simple[42];
    unsigned short paletteOpcode;
    char palette[14];
    unsigned short end;
};

struct CumulusPosition {
    unsigned short setup;
    SceneryBase base;
    unsigned short position[10];
};

struct CumulusDrawing {
    unsigned short setup;
    SceneryBase base;
    unsigned short position[8];
    SceneryCallback contact;
    unsigned short finish[4];
};

struct CumulusShape {
    SceneryCallback visibility;
    unsigned short branch[3];
    SceneryCallback restore;
    unsigned short end;
    unsigned short vertices[3];
    short corners[4][3];
    TextureCommand texture;
    unsigned short mesh[43];
};

// Scenery branches and variable indices are relative to addresses in this block.
struct SkyScenery {
    SkyCommands sky;
    unsigned short variables[25];
    CloudTextureCommands textureCommands[2];
    unsigned short restore[22];
    CloudPlaneCommands cloudPlanes[4];
    LowerCloudCommands lower;
    LayeredCloudCommands layered;
    UpperCloudCommands upper;
    HighCloudCommands high;
    SkyOvercast overcast;
    CloudWispCommands wisp;
    CloudScenery cloudScenery;
    GroundCommands ground;
    unsigned long cumulusScale;
    CumulusPosition cumulusPositions[16];
    CumulusShape cumulusShape;
    CumulusDrawing cumulusDrawings[16];
    unsigned short cumulusVisible[16];
};
#pragma pack(pop)

extern SkyScenery g_skyScenery;

void DrawLowerCloudTexture();
void DrawUpperCloudTexture();
void TestCumulusVisibility();

#endif
