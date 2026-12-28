#ifndef FS6_FS6LINK_H
#define FS6_FS6LINK_H

#include <windows.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Original C ABI names and field layouts from english/FrontUI.pdb. Each module
// exports writable Linkage data. Its callbacks are stdcall free functions;
// this is a concrete module ABI, not a C++ vtable or an inferred class hierarchy.
typedef struct DLGTBL DLGTBL;
struct DLGTBL
{
    int DialogID;
    void* (*DialogInit)(void*, void*);
    int DialogFlags;
};

typedef struct FS6LINK FS6LINK;
struct FS6LINK
{
    int ModuleID;
    void (*ModuleInit)();
    void (*ModuleDeinit)();
    ULONG ModuleFlags;
    ULONG ModulePriority;
    DLGTBL* DialogTable;
};

// Reconstructed names for ImportTable's two-word records, verified by loader
// accesses. The zero ModuleID record terminates the table.
typedef struct ModuleImport ModuleImport;
struct ModuleImport
{
    int moduleId;
    FS6LINK* linkage;
};

#ifdef __cplusplus
}
#endif

#endif
