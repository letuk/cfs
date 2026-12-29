#include "module/linkage.h"
#include "module/imports.h"

// GLOBAL: CHAIN 0x206d3000
__declspec(dllexport) ChainImports ImportTable = {
    { 1, 0 }, { 2, 0 }, { 0, 0 }
};

// GLOBAL: CHAIN 0x206d3018
__declspec(dllexport) ChainLinkage Linkage = {
    { 4, ModuleInit, ModuleDeinit, 0, 0xe0000000, 0 },
    AddEventHandler,
    RemoveEventHandler,
    PostEvent,
    AddContextEventHandler,
    RemoveContextEventHandler,
    CallAsync
};
