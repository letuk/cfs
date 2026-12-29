#include "module/linkage.h"

// GLOBAL: FLIGHT 0x2075b000
__declspec(dllexport) FlightImports ImportTable = {
    { 1, 0 }, { 2, 0 }, { 23, 0 }, { 4, 0 }, { 16, 0 }, { 37, 0 }, { 3, 0 },
    { 17, 0 }, { 20, 0 }, { 27, 0 }, { 0, 0 }
};

// GLOBAL: FLIGHT 0x2075b058
__declspec(dllexport) FlightLinkage Linkage = {
    { 44, ModuleInit, ModuleDeinit, 0, 0, 0 },
    ShowCreateFlightDialog,
    ShowSaveFlightDialog,
    ShowChallengeDialog,
    ShowSelectFlightDialog,
    SelectFlight,
    SaveTemporaryFlight,
    DeleteTemporaryFlight,
    LoadStartupFlight,
    ReloadFlight,
    LoadFlight,
    SaveFlight,
    LoadVariables,
    SaveVariables,
    LoadCurrentVariables,
    LoadVariable,
    SaveVariable,
    ReadValue,
    WriteValue
};
