#include "module/linkage.h"

// GLOBAL: FE 0x20740000
__declspec(dllexport) FeImports ImportTable = {
    { 1, 0 }, { 2, 0 }, { 34, 0 }, { 4, 0 }, { 37, 0 }, { 14, 0 }, { 17, 0 }, { 20, 0 }, { 0, 0 }
};

// GLOBAL: FE 0x20740048
__declspec(dllexport) FeLinkage Linkage = {
    { 18, ModuleInit, ModuleDeinit, 0, 0xd0000000, 0 },
    ReadScenery,
    ReadTexture,
    NextSceneryRecord,
    FindComStation,
    FindNdbStation,
    FindVorStation,
    GetMagneticVariation,
    NextFacilityGroup,
    NextFacility,
    ReadLibraryObject,
    NextLibraryObject,
    NextComArea,
    ResetSearches,
    SetGridDetail,
    UpdateDatabase,
    BeginFacilityGroup,
    SetSearchBounds,
    BoundsOverlap,
    BoundsContain,
    LatitudeToCell,
    CellToLatitude,
    LongitudeToCell,
    CellToLongitude,
    AddSceneryFile,
    RemoveSceneryFile,
    ShowSceneryLibrary,
    GetIndexedFiles,
    ReadFacilityNameIndex,
    ReadFacilityRecords,
    ReadFacilityGroup,
    ReadLinkedFacility,
    FindFacilitiesByName,
    FindFacilities,
    FindFacilitiesInBounds,
    FindNearestFacilities,
    FindFacilitiesNear,
    FindFacilitiesWithin,
    FindGroupOfFacility
};
