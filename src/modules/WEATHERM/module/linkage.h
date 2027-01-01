#ifndef WEATHERM_LINKAGE_H
#define WEATHERM_LINKAGE_H

#include "module/imports.h"

#ifdef __cplusplus
extern "C" {
#endif

// WEATHERM.DLL, module 27. All function slots are implemented by the
// assembler weather object.
typedef struct WeatherBlock WeatherBlock;
typedef struct WeatherItem WeatherItem;

typedef struct WeatherLinkage {
    FS6LINK header;
    void (*updateAt)(const void* position); // +0x18
    void (*update)(void); // +0x1c
    void (*createWeather)(void); // +0x20
    void (*applyEffect)(const void* effect); // +0x24
    void (*allocator)(void** output); // +0x28
    void (*freeBlock)(WeatherBlock** block); // +0x2c
    WeatherBlock* (*createBlock)(WeatherBlock** list); // +0x30
    void (*removeBlock)(WeatherBlock** list, WeatherBlock* block); // +0x34
    void (*copyBlock)(const WeatherBlock* source, WeatherBlock* destination); // +0x38
    WeatherBlock* (*nextBlock)(WeatherBlock** list, WeatherBlock* block); // +0x3c
    void (*appendBlock)(WeatherBlock** list, WeatherBlock* block); // +0x40
    unsigned short (*countBlocks)(WeatherBlock** list); // +0x44
    WeatherItem* (*createItem)(WeatherBlock* block, int type); // +0x48
    int (*removeItem)(WeatherBlock* block, WeatherItem* item, int type); // +0x4c
    int (*applyItems)(WeatherBlock* source, WeatherBlock* destination, WeatherItem* sourceItem,
        int type, int replace); // +0x50
    WeatherItem* (*nextItem)(WeatherBlock* block, WeatherItem* item, int type); // +0x54
    void (*appendItem)(WeatherBlock* block, WeatherItem* item, int type); // +0x58
} WeatherLinkage;
typedef char CheckWeatherLinkage[sizeof(WeatherLinkage) == 0x5c ? 1 : -1];

extern __declspec(dllexport) WeatherLinkage Linkage;

void ModuleInit(void);
void ModuleDeinit(void);
void UpdateWeatherAt(const void* position);
void UpdateWeather(void);
void CreateWeather(void);
void ApplyWeatherEffect(const void* effect);
void AllocateWeatherObject(void** output);
void FreeWeatherBlock(WeatherBlock** block);
WeatherBlock* CreateWeatherBlock(WeatherBlock** list);
void RemoveWeatherBlock(WeatherBlock** list, WeatherBlock* block);
void CopyWeatherBlock(const WeatherBlock* source, WeatherBlock* destination);
WeatherBlock* NextWeatherBlock(WeatherBlock** list, WeatherBlock* block);
void AppendWeatherBlock(WeatherBlock** list, WeatherBlock* block);
unsigned short CountWeatherBlocks(WeatherBlock** list);
WeatherItem* CreateWeatherItem(WeatherBlock* block, int type);
int RemoveWeatherItem(WeatherBlock* block, WeatherItem* item, int type);
int ApplyWeatherItems(WeatherBlock* source, WeatherBlock* destination, WeatherItem* sourceItem,
    int type, int replace);
WeatherItem* NextWeatherItem(WeatherBlock* block, WeatherItem* item, int type);
void AppendWeatherItem(WeatherBlock* block, WeatherItem* item, int type);

#ifdef __cplusplus
}
#endif

#endif
