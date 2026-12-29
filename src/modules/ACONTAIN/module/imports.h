#ifndef ACONTAIN_IMPORTS_H
#define ACONTAIN_IMPORTS_H

#include <fs6/fs6api.h>
#include <fs6/global.h>
#include "module/services.h"

// Writable import table filled by the loader. Each record pairs a module ID
// with the address of that module's Linkage data. Module 2 supplies the shared
// simulator state. The member types select the table without casts at each use.
typedef struct AircraftImports {
    struct { int module; FS6API* link; } api;
    struct { int module; GLOBAL* state; } global;
    struct { int module; EventLinkage* link; } events;
    struct { int module; Graphics2DLinkage* link; } graphics2d;
    struct { int module; Graphics3DLinkage* link; } graphics3d;
    struct { int module; PanelLinkage* link; } panels;
    struct { int module; UtilityLinkage* link; } utility;
    struct { int module; WindowLinkage* link; } windows;
    ModuleImport end;
} AircraftImports;
typedef char CheckAircraftImports[sizeof(AircraftImports) == 0x48 ? 1 : -1];

extern __declspec(dllexport) AircraftImports ImportTable;

#endif
