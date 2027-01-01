#ifndef WEATHERM_IMPORTS_H
#define WEATHERM_IMPORTS_H

#include <fs6/fs6api.h>
#include <fs6/global.h>
#include "module/services.h"

// Writable import table filled by the loader. Each record pairs a module ID
// with the address of that module's Linkage data. Module 2 supplies the shared
// simulator state. The member types select the table without casts at each use.
typedef struct WeatherImports {
    struct { int module; FS6API* link; } api;
    struct { int module; GLOBAL* state; } global;
    struct { int module; EventLinkage* link; } events;
    struct { int module; FlightLinkage* link; } flights;
    struct { int module; Graphics3DLinkage* link; } graphics3D;
    struct { int module; MainLinkage* link; } main;
    struct { int module; UtilityLinkage* link; } utility;
    ModuleImport end;
} WeatherImports;
typedef char CheckWeatherImports[sizeof(WeatherImports) == 0x40 ? 1 : -1];

extern __declspec(dllexport) WeatherImports ImportTable;

#endif
