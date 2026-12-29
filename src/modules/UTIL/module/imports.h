#ifndef UTIL_IMPORTS_H
#define UTIL_IMPORTS_H

#include <fs6/fs6api.h>
#include <fs6/global.h>
#include "module/services.h"

// Writable import table filled by the loader. Each record pairs a module ID
// with the address of that module's Linkage data. Module 2 supplies the shared
// simulator state. The member types select the table without casts at each use.
typedef struct UtilityImports {
    struct { int module; FS6API* link; } api;
    struct { int module; GLOBAL* state; } global;
    struct { int module; NumericLinkage* link; } numeric;
    ModuleImport end;
} UtilityImports;
typedef char CheckUtilityImports[sizeof(UtilityImports) == 0x20 ? 1 : -1];

extern __declspec(dllexport) UtilityImports ImportTable;

#endif
