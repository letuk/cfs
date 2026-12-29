#ifndef CHAIN_IMPORTS_H
#define CHAIN_IMPORTS_H

#include <fs6/fs6api.h>
#include <fs6/global.h>

// Writable import table filled by the loader. Each record pairs a module ID
// with the address of that module's Linkage data.
typedef struct ChainImports {
    struct { int module; FS6API* link; } api;
    struct { int module; GLOBAL* state; } global; // Not used
    ModuleImport end;
} ChainImports;
typedef char CheckChainImports[sizeof(ChainImports) == 0x18 ? 1 : -1];

extern __declspec(dllexport) ChainImports ImportTable;

#endif
