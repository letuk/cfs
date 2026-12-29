#ifndef FLIGHT_IMPORTS_H
#define FLIGHT_IMPORTS_H

#include <fs6/fs6api.h>
#include "module/services.h"

// Writable import table filled by the loader. Each record pairs a module ID
// with the address of that module's Linkage data. Module 2 supplies the shared
// simulator state. The member types select the table without casts at each use.
typedef struct FlightImports {
    struct { int module; FS6API* link; } api;
    struct { int module; GLOBAL* state; } global;
    struct { int module; AircraftLinkage* link; } aircraft;
    struct { int module; EventLinkage* link; } events;
    struct { int module; ControlLinkage* link; } controls;
    struct { int module; FacilityDataLinkage* link; } facilityData;
    struct { int module; MainLinkage* link; } main;
    struct { int module; NumericLinkage* link; } numeric;
    struct { int module; UtilityLinkage* link; } utilities;
    struct { int module; WeatherLinkage* link; } weather;
    ModuleImport end;
} FlightImports;
typedef char CheckFlightImports[offsetof(FlightImports, controls) == 0x20 &&
    offsetof(FlightImports, utilities) == 0x40 && sizeof(FlightImports) == 0x58 ? 1 : -1];

extern __declspec(dllexport) FlightImports ImportTable;

#endif
