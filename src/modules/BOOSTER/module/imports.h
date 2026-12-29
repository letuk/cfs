#ifndef BOOSTER_IMPORTS_H
#define BOOSTER_IMPORTS_H

#include <fs6/fs6api.h>
#include "module/services.h"

// Writable import table filled by the loader. Each record pairs a module ID
// with the address of that module's Linkage data. Module 2 supplies the shared
// simulator state. The member types select the table without casts at each use.
struct BoosterImports {
    struct { int module; FS6API* link; } api;
    struct { int module; GLOBAL* state; } global;
    struct { int module; EventLinkage* link; } events;
    struct { int module; FS6LINK* link; } numeric; // Not used
    struct { int module; UtilityLinkage* link; } utilities;
    struct { int module; FacilityLinkage* link; } facilities;
    ModuleImport end;
};
typedef char CheckBoosterImports[sizeof(BoosterImports) == 0x38 ? 1 : -1];

extern "C" __declspec(dllexport) BoosterImports ImportTable;

#endif
