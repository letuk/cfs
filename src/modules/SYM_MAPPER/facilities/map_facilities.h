#ifndef SYM_MAPPER_MAP_FACILITIES_H
#define SYM_MAPPER_MAP_FACILITIES_H

#include "module/imports.h"

// Built-in tables of airports and radio stations. Names are reconstructions.
typedef struct MapAirport {
    char name[64]; // padded with spaces
    char id[16];
    SIF48 latitude; // +0x50
    ANGL48 longitude; // +0x58
    unsigned long unknown60; // Opaque 32-bit value, no known use in the map
} MapAirport;
typedef char CheckMapAirport[sizeof(MapAirport) == 0x64 ? 1 : -1];

typedef struct MapStation {
    SIF48 latitude;
    ANGL48 longitude;
    char id[8];
    int type; // Station type code, meanings unknown
} MapStation;
typedef char CheckMapStation[sizeof(MapStation) == 0x1c ? 1 : -1];

typedef struct OutlinePoint {
    SIF48 latitude;
    ANGL48 longitude;
} OutlinePoint;

typedef struct MapOutline {
    char name[64];
    unsigned count; // 0x20a97858
    OutlinePoint* points; // 0x20a9785c
    unsigned long unknown[2]; // 0x20a97860, both zero
} MapOutline;
typedef char CheckMapOutline[sizeof(MapOutline) == 0x50 ? 1 : -1];

extern MapOutline g_airportOutline;

// Selects the airports or stations near the center of the map. The caller frees the array
// in map. scale is not used.
void SelectAirports(MAP_DATA* map, double scale, unsigned long* count); // 0x20a92f00
void SelectStations(MAP_DATA* map, double scale, unsigned long* count); // 0x20a92fc0
void AngleToDouble(const SIF48* angle, double* value); // 0x20a93090
// Clips a line at a rectangle. The result is 1 if nothing remains.
int ClipLine(int* fromX, int* fromY, int* toX, int* toY, int left, int top, int right, int bottom); // 0x20a93400

#endif
