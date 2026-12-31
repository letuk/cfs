#include "module/linkage.h"

// GLOBAL: SYM_MAPPER 0x20a95000
__declspec(dllexport) SymMapperImports ImportTable = {
    { 1, 0 }, { 2, 0 }, { 4, 0 }, { 18, 0 }, { 13, 0 }, { 14, 0 }, { 3, 0 }, { 35, 0 }, { 17, 0 },
    { 20, 0 }, { 10, 0 }, { 0, 0 }
};

// GLOBAL: SYM_MAPPER 0x20a95060
__declspec(dllexport) SymMapperLinkage Linkage = {
    { 43, ModuleInit, ModuleInit, 0, 0, 0 },
    PrepareMapView,
    DrawMapView,
    GetMapAltitude,
    InitMap,
    Unused28
};

// Original: SYM_MAPPER.DLL 0x20a91020
// FUNCTION: SYM_MAPPER 0x20a91020
void ModuleInit(void)
{
}
