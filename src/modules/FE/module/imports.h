#ifndef FE_IMPORTS_H
#define FE_IMPORTS_H

#include <fs6/fs6api.h>
#include "module/services.h"

#ifdef __cplusplus
extern "C" {
#endif

// Writable import table filled by the loader. Each record pairs a module ID
// with the address of that module's Linkage data. Module 2 supplies the shared
// simulator state. The member types select the table without casts at each use.
typedef struct FeImports {
    struct { int module; FS6API* link; } api;
    struct { int module; GLOBAL* state; } global;
    struct { int module; BoosterLinkage* link; } boosters;
    struct { int module; EventLinkage* link; } events;
    struct { int module; FacilityDataLinkage* link; } facilityData;
    ModuleImport graphics3d; // 14, not used
    struct { int module; NumericLinkage* link; } numeric;
    struct { int module; UtilityLinkage* link; } utilities;
    ModuleImport end;
} FeImports;
typedef char CheckFeImports[offsetof(FeImports, boosters) == 0x10 &&
    offsetof(FeImports, facilityData) == 0x20 && offsetof(FeImports, numeric) == 0x30 &&
    offsetof(FeImports, utilities) == 0x38 && sizeof(FeImports) == 0x48 ? 1 : -1];

extern __declspec(dllexport) FeImports ImportTable;

#ifdef __cplusplus
}
#endif

#endif
