#include "module/linkage.h"

// GLOBAL: REALITY 0x20a64038
__declspec(dllexport) RealityImports ImportTable = {
    { 1, 0 }, { 2, 0 }, { 38, 0 }, { 4, 0 }, { 16, 0 }, { 7, 0 }, { 44, 0 },
    { 13, 0 }, { 3, 0 }, { 17, 0 }, { 39, 0 }, { 20, 0 }, { 10, 0 }, { 22, 0 },
    { 0, 0 }
};

// GLOBAL: REALITY 0x20a640b0
__declspec(dllexport) RealityLinkage Linkage = {
    { 32, ModuleInit, ModuleDeinit, 0, 0, 0 },
    ResetFailures, DrawCracks
};
