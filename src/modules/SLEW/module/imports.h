#ifndef SLEW_IMPORTS_H
#define SLEW_IMPORTS_H

#include <fs6/fs6api.h>
#include "module/services.h"

// The slew mode imports FS6API, GLOBAL, G3D, SIM1 and UTIL. The API and SIM1
// records are present in the retail table but not read by the module; the
// simulation is reached through GLOBAL::sim_module_ptr.
typedef struct SlewImports {
    struct { int module; FS6API* link; } api;
    struct { int module; GLOBAL* state; } global;
    struct { int module; Graphics3DLinkage* link; } graphics3d;
    struct { int module; SimulatorLinkage* link; } sim;
    struct { int module; UtilityLinkage* link; } utilities;
    ModuleImport terminator;
} SlewImports;
typedef char CheckSlewImports[sizeof(SlewImports) == 0x30 ? 1 : -1];

extern __declspec(dllexport) SlewImports ImportTable;

#endif
