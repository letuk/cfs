#include "module/linkage.h"
#include "module/imports.h"

// GLOBAL: WINMSG 0x20ae4000
__declspec(dllexport) MessageImports ImportTable = {
    { 1, 0 }, { 2, 0 }, { 4, 0 }, { 44, 0 }, { 3, 0 }, { 10, 0 }, { 0, 0 }
};

// GLOBAL: WINMSG 0x20ae4038
__declspec(dllexport) MessageLinkage Linkage = {
    { 22, ModuleInit, ModuleDeinit, 0, 0, 0 },
    ShowMessage,
    HideMessages,
    ClearMessages,
    HasMessage
};
