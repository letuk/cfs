#ifndef WINMSG_IMPORTS_H
#define WINMSG_IMPORTS_H

#include <fs6/fs6api.h>
#include <fs6/global.h>
#include "module/services.h"

// Writable import table filled by the loader. Each record pairs a module ID
// with the address of that module's Linkage data. Module 2 supplies the shared
// simulator state. The member types select the table without casts at each use.
typedef struct MessageImports {
    struct { int module; FS6API* link; } api;
    struct { int module; GLOBAL* state; } global;
    struct { int module; EventLinkage* link; } events;
    struct { int module; FlightLinkage* link; } flights;
    struct { int module; FS6LINK* link; } main; // Not used
    struct { int module; WindowLinkage* link; } windows;
    ModuleImport end;
} MessageImports;
typedef char CheckMessageImports[sizeof(MessageImports) == 0x38 ? 1 : -1];

extern __declspec(dllexport) MessageImports ImportTable;

#endif
