#ifndef BGL_EDIT_IMPORTS_H
#define BGL_EDIT_IMPORTS_H

#include <fs6/fs6api.h>
#include "module/services.h"

// Writable import table filled by the loader. Each record pairs a module ID with the
// address of that module's Linkage data. Module 2 supplies the shared simulator state.
typedef struct LayoutImports {
    struct { int module; FS6API* link; } api;
    struct { int module; GLOBAL* state; } global;
    struct { int module; EventLinkage* link; } events; // +0x10
    struct { int module; SceneryLinkage* link; } scenery; // +0x18
    struct { int module; Graphics3DLinkage* link; } graphics3D; // +0x20
    struct { int module; NumericLinkage* link; } numeric; // +0x28
    struct { int module; UtilityLinkage* link; } utility; // +0x30
    struct { int module; WindowLinkage* link; } window; // +0x38
    ModuleImport end;
} LayoutImports;
typedef char CheckLayoutImports[sizeof(LayoutImports) == 0x48 ? 1 : -1];

extern __declspec(dllexport) LayoutImports ImportTable;

typedef struct LayoutLinkage {
    FS6LINK header;
    void (*unused18)(void); // +0x18
    void* unused1c;
} LayoutLinkage;
typedef char CheckLayoutLinkage[sizeof(LayoutLinkage) == 0x20 ? 1 : -1];

extern __declspec(dllexport) LayoutLinkage Linkage;

#endif
