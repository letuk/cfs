#include "module/linkage.h"

// GLOBAL: SLEW 0x20a73060
__declspec(dllexport) SlewImports ImportTable = {
    { 1, 0 }, { 2, 0 }, { 14, 0 }, { 25, 0 }, { 20, 0 }, { 0, 0 }
};

// GLOBAL: SLEW 0x20a73090
__declspec(dllexport) SlewLinkage Linkage = {
    { 9, ModuleInit, ModuleInit, 0, 0, 0 },
    Update
};

// Original: SLEW.DLL 0x20a71650
// FUNCTION: SLEW 0x20a71650
void ModuleInit(void)
{
}
