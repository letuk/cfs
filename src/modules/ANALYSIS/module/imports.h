#ifndef ANALYSIS_IMPORTS_H
#define ANALYSIS_IMPORTS_H

#include <fs6/fs6api.h>
#include "module/services.h"

// Writable import table filled by the loader. Each record pairs a module ID with the
// address of that module's Linkage data. Module 2 supplies the shared simulator state.
typedef struct AnalysisImports {
    struct { int module; FS6API* link; } api;
    struct { int module; GLOBAL* state; } global;
    struct { int module; EventLinkage* link; } events; // +0x10
    struct { int module; Graphics2DLinkage* link; } graphics2D; // +0x18
    struct { int module; Graphics3DLinkage* link; } graphics3D; // +0x20
    struct { int module; NumericLinkage* link; } numeric; // +0x28
    struct { int module; UtilityLinkage* link; } utility; // +0x30
    ModuleImport end;
} AnalysisImports;
typedef char CheckAnalysisImports[sizeof(AnalysisImports) == 0x40 ? 1 : -1];

extern __declspec(dllexport) AnalysisImports ImportTable;

#endif
