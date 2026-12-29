#include "module/linkage.h"
#include "module/imports.h"

// GLOBAL: ADVDRV 0x2061a000
__declspec(dllexport) AdventureImports ImportTable = {
    { 1, 0 }, { 2, 0 }, { 38, 0 }, { 4, 0 }, { 7, 0 }, { 44, 0 }, { 3, 0 }, { 39, 0 }, { 20, 0 }, { 22, 0 }, { 0, 0 }
};

// GLOBAL: ADVDRV 0x2061a058
__declspec(dllexport) AdventureLinkage Linkage = {
    { 21, ModuleInit, ModuleDeinit, 0, 0, 0 },
    IsAdventureRunning,
    LoadAdventure,
    StartAdventure,
    StopAdventure,
    SelectAdventure,
    SelectAdventureAtStart,
    SelectLesson,
    IgnoreFlightLoad,
    ListAdventures
};
