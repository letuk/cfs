#include "module/linkage.h"
#include "module/imports.h"

// GLOBAL: ACONTAIN 0x20605000
__declspec(dllexport) AircraftImports ImportTable = {
    { 1, 0 }, { 2, 0 }, { 4, 0 }, { 13, 0 }, { 14, 0 }, { 15, 0 }, { 20, 0 }, { 10, 0 }, { 0, 0 }
};

// GLOBAL: ACONTAIN 0x20605048
__declspec(dllexport) AircraftLinkage Linkage = {
    { 23, ModuleInit, ModuleDeinit, 0, 0, 0 },
    QueueAircraft,
    DrawAircraft,
    ListAircraft,
    OpenAircraft,
    CloseAircraft,
    LoadUserAircraft,
    UnloadUserAircraft,
    GetAircraftEntry,
    LoadModel,
    UnloadModel,
    GetModelState,
    GetModelDrawing,
    ControlPreview,
    CopyAircraft
};
