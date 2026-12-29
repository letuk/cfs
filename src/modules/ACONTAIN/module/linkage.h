#ifndef ACONTAIN_LINKAGE_H
#define ACONTAIN_LINKAGE_H

#include <fs6/fs6link.h>
#include "aircraft/aircraft.h"

typedef struct AircraftLinkage {
    FS6LINK header;
    int (*queueAircraft)(AIRCRAFT_CONTAINER* aircraft); // +0x18
    int (*drawAircraft)(AIRCRAFT_CONTAINER* aircraft); // +0x1c
    int (*listAircraft)(unsigned* count, AircraftInfo** list, unsigned firstCategory, unsigned lastCategory); // +0x20
    int (*openAircraft)(AIRCRAFT_CONTAINER* aircraft, char* title); // +0x24
    int (*closeAircraft)(AIRCRAFT_CONTAINER* aircraft); // +0x28
    int (*loadUserAircraft)(char* title); // +0x2c
    int (*unloadUserAircraft)(void); // +0x30
    int (*getEntry)(AIRCRAFT_CONTAINER* aircraft, AircraftEntry entry, char* text, unsigned size); // +0x34
    int (*loadModel)(AIRCRAFT_CONTAINER* aircraft, ModelState state); // +0x38
    int (*unloadModel)(AIRCRAFT_CONTAINER* aircraft); // +0x3c
    ModelState (*getModelState)(AIRCRAFT_CONTAINER* aircraft); // +0x40
    void* (*getDrawing)(AIRCRAFT_CONTAINER* aircraft); // +0x44
    int (*controlPreview)(PreviewAction action, char* title, HWND window); // +0x48
    int (*copyAircraft)(AIRCRAFT_CONTAINER* source, AIRCRAFT_CONTAINER* target); // +0x4c
} AircraftLinkage;
typedef char CheckAircraftLinkage[sizeof(AircraftLinkage) == 0x50 ? 1 : -1];

extern __declspec(dllexport) AircraftLinkage Linkage;

#endif
