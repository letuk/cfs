#ifndef LANDME_IMPORTS_H
#define LANDME_IMPORTS_H

#include <fs6/fs6api.h>
#include "module/services.h"

typedef struct LandMeImports {
    struct { int module; FS6API* link; } api;
    struct { int module; GLOBAL* state; } global;
    struct { int module; MainLinkage* link; } main;
    struct { int module; EventLinkage* link; } events;
    struct { int module; FacilityLinkage* link; } facilities;
    struct { int module; UtilityLinkage* link; } utilities;
    struct { int module; MessageLinkage* link; } messages;
    ModuleImport end;
} LandMeImports;
typedef char CheckLandMeImports[sizeof(LandMeImports) == 0x40 ? 1 : -1];

extern __declspec(dllexport) LandMeImports ImportTable;

#endif
