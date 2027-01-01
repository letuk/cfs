#include "module/linkage.h"

// GLOBAL: WEATHERM 0x20ac5000
__declspec(dllexport) WeatherImports ImportTable = {
    { 1, 0 }, { 2, 0 }, { 4, 0 }, { 44, 0 }, { 14, 0 }, { 3, 0 }, { 20, 0 },
    { 0, 0 }
};

// GLOBAL: WEATHERM 0x20ac5040
__declspec(dllexport) WeatherLinkage Linkage = {
    { 27, ModuleInit, ModuleDeinit, 0, 0, 0 },
    UpdateWeatherAt,
    UpdateWeather,
    CreateWeather,
    ApplyWeatherEffect,
    AllocateWeatherObject,
    FreeWeatherBlock,
    CreateWeatherBlock,
    RemoveWeatherBlock,
    CopyWeatherBlock,
    NextWeatherBlock,
    AppendWeatherBlock,
    CountWeatherBlocks,
    CreateWeatherItem,
    RemoveWeatherItem,
    ApplyWeatherItems,
    NextWeatherItem,
    AppendWeatherItem
};
