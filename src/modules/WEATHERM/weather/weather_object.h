#ifndef WEATHERM_WEATHER_OBJECT_H
#define WEATHERM_WEATHER_OBJECT_H

#include "module/services.h"

// A weather block begins with 0xb0 bytes of weather state and owns four item
// lists. Items 4, 5 and 6 share the last list.
typedef struct WeatherBlock WeatherBlock;
typedef struct WeatherItem WeatherItem;

struct WeatherBlock {
    WeatherBlock* next; // +0
    unsigned short field4; // +4, set to one by CreateWeatherBlock
    unsigned char state[0xaa]; // +6 through +0xaf
    WeatherItem* lists[4]; // +0xb0
};
typedef char CheckWeatherBlock[sizeof(WeatherBlock) == 0xc0 ? 1 : -1];

// The creator and the lookups disagree about the width of the type field:
// the creator stores two 16-bit values at +4 and +6, while the lookups compare
// the whole dword at +4. This is a retail defect and is preserved.
struct WeatherItem {
    WeatherItem* next; // +0
    unsigned short type; // +4
    unsigned short value; // +6
    unsigned short data[6]; // +8 through +0x13
};
typedef char CheckWeatherItem[sizeof(WeatherItem) == 0x14 ? 1 : -1];

#define ITEM_HEADER(item) (*(int*)&(item)->type)

WeatherItem** GetWeatherList(WeatherBlock* block, int type);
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
void CloneWeatherItem(const WeatherItem* source, WeatherItem* destination);
WeatherItem* NextWeatherItem(WeatherBlock* block, WeatherItem* item, int type);
void AppendWeatherItem(WeatherBlock* block, WeatherItem* item, int type);

#endif
