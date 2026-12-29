#ifndef BGL_EDIT_OBJECT_TEMPLATES_H
#define BGL_EDIT_OBJECT_TEMPLATES_H

#include "scenery/scenery_commands.h"

#pragma pack(push, 1)

// Each template starts with an optional density test. With density zero the
// command stream starts at the crash test instead.
typedef struct RotatedBuildingTemplate {
    DensityCondition condition;
    BuildingCommands commands;
    unsigned short end;
} RotatedBuildingTemplate;

typedef struct BuildingTemplate {
    DensityCondition condition;
    CrashIndirect crash;
    unsigned short shadowCall;
    unsigned short shadowOffset;
    unsigned short addObject;
    unsigned short objectOffset;
    unsigned short jump;
    unsigned short jumpOffset;
    unsigned short scaleAgl;
    unsigned short scaleOffset;
    unsigned short unknown1a;
    unsigned short radius;
    unsigned short unknown1e;
    unsigned scale;
    SceneryPosition position;
    BuildingParameters building;
    unsigned short end;
} BuildingTemplate;

#pragma pack(pop)

typedef char CheckRotatedTemplate[sizeof(RotatedBuildingTemplate) == 0x74 ? 1 : -1];
typedef char CheckBuildingTemplate[sizeof(BuildingTemplate) == 0x68 ? 1 : -1];

// VC5 aligns separate globals on eight-byte boundaries. Keep the three streams
// together so that the rotated building starts immediately after the runway.
typedef struct ObjectTemplates {
    RunwayCommands runway; // 0x206ae210
    RotatedBuildingTemplate rotatedBuilding; // 0x206ae25c
    BuildingTemplate building; // 0x206ae2d0
} ObjectTemplates;

extern ObjectTemplates g_objectTemplates;
#define g_runwayCommands (g_objectTemplates.runway)
#define g_rotatedBuilding (g_objectTemplates.rotatedBuilding)
#define g_building (g_objectTemplates.building)

#endif
