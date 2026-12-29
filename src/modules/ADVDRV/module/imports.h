#ifndef ADVDRV_IMPORTS_H
#define ADVDRV_IMPORTS_H

#include <fs6/fs6api.h>
#include <fs6/global.h>
#include "module/services.h"

// Writable import table filled by the loader. Each record pairs a module ID
// with the address of that module's Linkage data. Module 2 supplies the shared
// simulator state. The member types select the table without casts at each use.
typedef struct AdventureImports {
    struct { int module; FS6API* link; } api;
    struct { int module; GLOBAL* state; } global;
    struct { int module; MissionLinkage* link; } missions;
    struct { int module; EventLinkage* link; } events;
    struct { int module; DemoLinkage* link; } demos;
    struct { int module; FlightLinkage* link; } flights;
    struct { int module; MainLinkage* link; } main;
    struct { int module; SoundLinkage* link; } sounds;
    struct { int module; UtilityLinkage* link; } utility;
    struct { int module; MessageLinkage* link; } messages;
    ModuleImport end;
} AdventureImports;
typedef char CheckAdventureImports[sizeof(AdventureImports) == 0x58 ? 1 : -1];

extern __declspec(dllexport) AdventureImports ImportTable;

#endif
