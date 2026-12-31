#include "module/linkage.h"

// GLOBAL: LANDME 0x209237f8
__declspec(dllexport) LandMeImports ImportTable = {
    { 1, 0 }, { 2, 0 }, { 3, 0 }, { 4, 0 },
    { 18, 0 }, { 20, 0 }, { 22, 0 }, { 0, 0 }
};

// GLOBAL: LANDME 0x20923838
__declspec(dllexport) LandMeLinkage Linkage = {
    { 26, ModuleInit, ModuleDeinit, 0, 0, 0 },
    Update
};
