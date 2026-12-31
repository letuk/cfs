#ifndef SYM_MAPPER_IMPORTS_H
#define SYM_MAPPER_IMPORTS_H

#include <fs6/fs6api.h>
#include "module/services.h"

// Writable import table filled by the loader. Each record pairs a module ID with the
// address of that module's Linkage data. Module 2 supplies the shared simulator state.
typedef struct SymMapperImports {
    struct { int module; FS6API* link; } api;
    struct { int module; GLOBAL* state; } global;
    ModuleImport events; // +0x10, not used
    ModuleImport scenery; // +0x18, not used
    struct { int module; Graphics2DLinkage* link; } graphics2D; // +0x20
    struct { int module; Graphics3DLinkage* link; } graphics3D; // +0x28
    struct { int module; MainLinkage* link; } main; // +0x30
    ModuleImport multiplayer; // +0x38, not used
    ModuleImport numeric; // +0x40, not used
    struct { int module; UtilityLinkage* link; } utility; // +0x48
    struct { int module; WindowLinkage* link; } window; // +0x50
    ModuleImport end;
} SymMapperImports;
typedef char CheckSymMapperImports[sizeof(SymMapperImports) == 0x60 ? 1 : -1];

extern __declspec(dllexport) SymMapperImports ImportTable;

#endif
