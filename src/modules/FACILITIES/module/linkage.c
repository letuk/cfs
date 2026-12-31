#include "module/linkage.h"

// GLOBAL: FACILITIES 0x20728000
__declspec(dllexport) FacilitiesImports ImportTable = {
    { 1, 0 }, { 2, 0 }, { 4, 0 }, { 18, 0 }, { 44, 0 }, { 3, 0 }, { 17, 0 }, { 20, 0 }, { 0, 0 }
};

// GLOBAL: FACILITIES 0x20728048
__declspec(dllexport) FacilitiesLinkage Linkage = {
    { 37, ModuleInit, ModuleDeinit, 0, 0, 0 },
    FindFacilities,
    GetFacilityPath,
    ReadFacilityNode,
    ShowAirportDialog,
    ShowPositionDialog,
    UpdateFacilityDatabase,
    ShowFacilityDirectory,
    MoveToPosition
};

// Original: FACILITIES.DLL 0x20721020
// FUNCTION: FACILITIES 0x20721020
void ModuleInit(void)
{
    InitDatabase();
}

// Original: FACILITIES.DLL 0x20721030
// FUNCTION: FACILITIES 0x20721030
void ModuleDeinit(void)
{
    ShutDownDatabase();
}
