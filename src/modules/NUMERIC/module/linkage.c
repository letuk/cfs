#include "module/linkage.h"

// GLOBAL: NUMERIC 0x20a27000
__declspec(dllexport) NumericImports ImportTable = {
    { 1, 0 }, { 2, 0 }, { 20, 0 }, { 0, 0 }
};

// GLOBAL: NUMERIC 0x20a27020
__declspec(dllexport) NumericLinkage Linkage = {
    { 17, ModuleInit, ModuleDeinit, 0, 0, 0 },
    FormatValue,
    ParseValue,
    PrintText,
    ParseValueInRange
};
