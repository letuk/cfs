#ifndef FACILITIES_IMPORTS_H
#define FACILITIES_IMPORTS_H

#include <fs6/fs6api.h>
#include "module/services.h"

#ifdef __cplusplus
extern "C" {
#endif

// Writable import table filled by the loader. Each record pairs a module ID with the
// address of that module's Linkage data. Module 2 supplies the shared simulator state.
typedef struct FacilitiesImports {
    struct { int module; FS6API* link; } api;
    struct { int module; GLOBAL* state; } global;
    struct { int module; EventLinkage* link; } events; // +0x10
    struct { int module; SceneryLinkage* link; } scenery; // +0x18
    struct { int module; FlightLinkage* link; } flight; // +0x20
    struct { int module; MainLinkage* link; } main; // +0x28
    struct { int module; NumericLinkage* link; } numeric; // +0x30
    struct { int module; UtilityLinkage* link; } utility; // +0x38
    ModuleImport end;
} FacilitiesImports;
typedef char CheckFacilitiesImports[sizeof(FacilitiesImports) == 0x48 ? 1 : -1];

extern __declspec(dllexport) FacilitiesImports ImportTable;

#ifdef __cplusplus
}
#endif

#endif
