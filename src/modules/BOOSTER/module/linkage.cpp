#include "module/linkage.h"

// GLOBAL: BOOSTER 0x206c4000
__declspec(dllexport) BoosterImports ImportTable = {
    { 1, 0 }, { 2, 0 }, { 4, 0 }, { 17, 0 }, { 20, 0 }, { 18, 0 }, { 0, 0 }
};

// GLOBAL: BOOSTER 0x206c4038
__declspec(dllexport) BoosterLinkage Linkage = {
    { 34, ModuleInit, ModuleDeinit, 0, 0, 0 },
    StartBooster,
    StopBooster
};
