#ifndef NUMERIC_IMPORTS_H
#define NUMERIC_IMPORTS_H

#include <fs6/fs6api.h>
#include "module/services.h"

// Writable import table filled by the loader. Each record pairs a module ID
// with the address of that module's Linkage data. Module 2 supplies the shared
// simulator state. The member types select the table without casts at each use.
typedef struct NumericImports {
    struct { int module; FS6API* link; } api;
    struct { int module; GLOBAL* state; } global;
    struct { int module; UtilityLinkage* link; } utilities;
    ModuleImport end;
} NumericImports;
typedef char CheckNumericImports[sizeof(NumericImports) == 0x20 ? 1 : -1];

extern __declspec(dllexport) NumericImports ImportTable;

#endif
