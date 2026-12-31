#ifndef SYM_MAPPER_SYMBOLIC_MAP_H
#define SYM_MAPPER_SYMBOLIC_MAP_H

#include "module/imports.h"

// Position on the map in pixels.
typedef struct MapPoint {
    int x;
    int y;
} MapPoint;

// map/symbolic_map.c
void GetAircraftPosition(int* position); // 0x20a91040, whole parts of the latitude, longitude and altitude
void UpdateMap(AWIND* window); // 0x20a910f0, called by the assembler part
void InitMap(AWIND* window); // 0x20a91320, Linkage +0x24
void DrawMapGrid(AWIND* window); // 0x20a91730
void DrawAirports(AWIND* window); // 0x20a921b0
void GetMapAltitude(AWIND* window, SIF48* altitude, SIF48* eyeAltitude); // 0x20a923f0, Linkage +0x20
void Unused28(int unused); // 0x20a92810, Linkage +0x28

// map/map_view.asm
void PrepareMapView(ROTMTRX* matrix); // 0x20a92c78, Linkage +0x18
void DrawMapView(AWIND* window); // 0x20a92da6, Linkage +0x1c
void GetZoomAltitude(const unsigned short* zoom, SIF48* altitude); // 0x20a92892

#endif
