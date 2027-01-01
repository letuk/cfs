#include "weather/weather_object.h"
#include "module/imports.h"

// Allocates the pointer slot that holds a list of weather blocks.
// Original: WEATHERM.DLL 0x20ac2aa0
// FUNCTION: WEATHERM 0x20ac2aa0
void AllocateWeatherObject(void** output)
{
    ImportTable.api.link->memory_alloc(1, 4, output, 0);
}

// Destroys every weather block of a list and frees the pointer slot.
// Original: WEATHERM.DLL 0x20ac2ac0
// FUNCTION: WEATHERM 0x20ac2ac0
void FreeWeatherBlock(WeatherBlock** block)
{
    RemoveWeatherBlock((WeatherBlock**)*block, NULL);
    ImportTable.api.link->memory_free(block);
}

// Creates a weather block, adds one item of type 4, 5 and 6 and appends it to
// the block list.
// Original: WEATHERM.DLL 0x20ac2ae0
// FUNCTION: WEATHERM 0x20ac2ae0
WeatherBlock* CreateWeatherBlock(WeatherBlock** list)
{
    WeatherBlock* block = NULL;

    if (list != NULL) {
        ImportTable.api.link->memory_alloc(1, 0xc0, (void**)&block, 0);
        if (block != NULL) {
            block->field4 = 1;
            CreateWeatherItem(block, 4);
            CreateWeatherItem(block, 5);
            CreateWeatherItem(block, 6);
        }
        AppendWeatherBlock(list, block);
    }
    return block;
}

// Removes one block, or all blocks of the list, and destroys its items.
// Original: WEATHERM.DLL 0x20ac2b60
// FUNCTION: WEATHERM 0x20ac2b60
void RemoveWeatherBlock(WeatherBlock** list, WeatherBlock* block)
{
    WeatherBlock* current = NextWeatherBlock(list, NULL);
    WeatherBlock* next;
    WeatherBlock* previous;

    if (block != NULL) {
        if (block == current) {
            current = NextWeatherBlock(list, current);
            *list = current;
        } else {
            previous = current;
            while (current != NULL) {
                current = NextWeatherBlock(list, current);
                if (block == current)
                    break;
                previous = current;
            }
            if (current != NULL) {
                current = NextWeatherBlock(list, current);
                previous->next = current;
            }
        }
        RemoveWeatherItem(block, NULL, 0);
        ImportTable.api.link->memory_free((void**)&block);
    } else {
        while (current != NULL) {
            next = NextWeatherBlock(list, current);
            RemoveWeatherItem(current, NULL, 0);
            ImportTable.api.link->memory_free((void**)&current);
            current = next;
        }
        *list = NULL;
    }
}

// Replaces the contents of a block with a copy of another block. The link to
// the following block is preserved.
// Original: WEATHERM.DLL 0x20ac2c30
// FUNCTION: WEATHERM 0x20ac2c30
void CopyWeatherBlock(const WeatherBlock* source, WeatherBlock* destination)
{
    WeatherBlock* next = destination->next;
    unsigned char* input;
    int offset;
    int i;

    RemoveWeatherItem(destination, NULL, 0);
    input = (unsigned char*)source;
    offset = (int)((unsigned char*)destination - input);
    for (i = 0; i != 0xc0; ++i, ++input)
        input[offset] = *input;
    destination->next = next;
    destination->lists[0] = NULL;
    destination->lists[1] = NULL;
    destination->lists[2] = NULL;
    destination->lists[3] = NULL;
    ApplyWeatherItems((WeatherBlock*)source, destination, NULL, 0, 1);
}

// Returns the following block, or the first block when block is null.
// Original: WEATHERM.DLL 0x20ac2c90
// FUNCTION: WEATHERM 0x20ac2c90
WeatherBlock* NextWeatherBlock(WeatherBlock** list, WeatherBlock* block)
{
    if (list != NULL) {
        if (block != NULL)
            return block->next;
        return *list;
    }
    return NULL;
}

// Appends a block to the list.
// Original: WEATHERM.DLL 0x20ac2cb0
// FUNCTION: WEATHERM 0x20ac2cb0
void AppendWeatherBlock(WeatherBlock** list, WeatherBlock* block)
{
    WeatherBlock* last;
    WeatherBlock* next;

    if (list != NULL && block != NULL) {
        if (*list != NULL) {
            last = *list;
            next = last->next;
            while (next != NULL) {
                last = next;
                next = last->next;
            }
            last->next = block;
        } else {
            *list = block;
        }
    }
}

// Counts the blocks of a list.
// Original: WEATHERM.DLL 0x20ac2ce0
// FUNCTION: WEATHERM 0x20ac2ce0
unsigned short CountWeatherBlocks(WeatherBlock** list)
{
    unsigned short count = 0;
    WeatherBlock* block = NextWeatherBlock(list, NULL);

    while (block != NULL) {
        ++count;
        block = NextWeatherBlock(list, block);
    }
    return count;
}

// Creates an item of one of the six weather item types and appends it to the
// matching list of the block.
// Original: WEATHERM.DLL 0x20ac2d10
// FUNCTION: WEATHERM 0x20ac2d10
WeatherItem* CreateWeatherItem(WeatherBlock* block, int type)
{
    WeatherItem* item = NULL;
    WeatherItem* created;

    if (block != NULL) {
        switch (type) {
        case 1:
            ImportTable.api.link->memory_alloc(1, 0x14, (void**)&item, 0);
            if (item != NULL) {
                created = item;
                created->type = 1;
                created->value = 0;
                created->data[0] = 0xbea;
                created->data[1] = 0xd1b;
                created->data[2] = 3;
                created->data[3] = 0;
            }
            break;
        case 2:
            ImportTable.api.link->memory_alloc(1, 0x14, (void**)&item, 0);
            if (item != NULL) {
                created = item;
                created->type = 2;
                created->value = 0;
                created->data[0] = 0x1c9;
                created->data[1] = 0x2fa;
                created->data[4] = 0;
            }
            break;
        case 3:
            ImportTable.api.link->memory_alloc(1, 0xc, (void**)&item, 0);
            if (item != NULL) {
                created = item;
                created->type = 3;
                created->value = 0;
                created->data[0] = 0x2dc;
                created->data[1] = 0xfc1d;
            }
            break;
        case 4:
            ImportTable.api.link->memory_alloc(1, 0xc, (void**)&item, 0);
            if (item != NULL) {
                created = item;
                created->type = 4;
                created->value = 0x3f53;
                created->data[0] = 0;
            }
            break;
        case 6:
            ImportTable.api.link->memory_alloc(1, 8, (void**)&item, 0);
            if (item != NULL) {
                created = item;
                created->type = 6;
                created->value = 0x7d00;
            }
            break;
        case 5:
            ImportTable.api.link->memory_alloc(1, 0xc, (void**)&item, 0);
            if (item != NULL) {
                created = item;
                created->type = 5;
                created->value = 1;
                created->data[0] = 0xf3c7;
            }
            break;
        }
        AppendWeatherItem(block, item, type);
    }
    return item;
}

// Removes an item, or all items of a type, from a block.
// Original: WEATHERM.DLL 0x20ac2ec0
// FUNCTION: WEATHERM 0x20ac2ec0
int RemoveWeatherItem(WeatherBlock* block, WeatherItem* item, int type)
{
    WeatherItem** head;
    WeatherItem* current;
    WeatherItem* next;
    WeatherItem* previous;

    if (item != NULL) {
        current = *GetWeatherList(block, type);
        if (item == current) {
            current = NextWeatherItem(block, current, 0);
            *GetWeatherList(block, type) = current;
        } else if (current != NULL) {
            previous = current;
            while (current != NULL) {
                current = NextWeatherItem(block, current, 0);
                if (item == current)
                    break;
                previous = current;
            }
            if (current != NULL) {
                current = NextWeatherItem(block, current, 0);
                previous->next = current;
            }
        }
        ImportTable.api.link->memory_free((void**)&item);
        return 0;
    }

    if (type != 0) {
        head = GetWeatherList(block, type);
        if (head != NULL) {
            current = *head;
            previous = current;
            while (current != NULL) {
                next = NextWeatherItem(block, current, 0);
                if (ITEM_HEADER(current) == type) {
                    if (current == *head)
                        *head = next;
                    else
                        previous->next = next;
                    ImportTable.api.link->memory_free((void**)&current);
                }
                previous = current;
                current = next;
            }
        }
        return 0;
    }

    RemoveWeatherItem(block, NULL, 1);
    RemoveWeatherItem(block, NULL, 2);
    RemoveWeatherItem(block, NULL, 3);
    RemoveWeatherItem(block, NULL, 4);
    RemoveWeatherItem(block, NULL, 5);
    RemoveWeatherItem(block, NULL, 6);
    return 0;
}

// Creates the items of a block from a template item, from the existing items
// of another block, or for all six types.
// Original: WEATHERM.DLL 0x20ac3020
// FUNCTION: WEATHERM 0x20ac3020
int ApplyWeatherItems(WeatherBlock* source, WeatherBlock* destination, WeatherItem* sourceItem,
    int type, int replace)
{
    WeatherItem* created;
    WeatherItem* item = sourceItem;

    if (replace == 0)
        RemoveWeatherItem(destination, NULL, type);

    if (item != NULL) {
        created = CreateWeatherItem(destination, type);
        if (created != NULL)
            CloneWeatherItem(item, created);
        return created == NULL;
    }

    if (type != 0) {
        item = NextWeatherItem(source, NULL, type);
        if (item != NULL) {
            do {
                created = CreateWeatherItem(destination, type);
                if (created != NULL)
                    CloneWeatherItem(item, created);
                item = NextWeatherItem(source, item, type);
            } while (item != NULL);
            return created == NULL;
        }
    } else {
        ApplyWeatherItems(source, destination, NULL, 1, replace);
        ApplyWeatherItems(source, destination, NULL, 2, replace);
        ApplyWeatherItems(source, destination, NULL, 3, replace);
        ApplyWeatherItems(source, destination, NULL, 4, replace);
        ApplyWeatherItems(source, destination, NULL, 5, replace);
        ApplyWeatherItems(source, destination, NULL, 6, replace);
    }
    return source == NULL;
}

// Copies the payload of an item according to its type. The link field of the
// destination is preserved.
// Original: WEATHERM.DLL 0x20ac3120
// FUNCTION: WEATHERM 0x20ac3120
void CloneWeatherItem(const WeatherItem* source, WeatherItem* destination)
{
    WeatherItem* next = destination->next;
    unsigned char* input;
    int offset;
    int size = 0;
    int i;

    switch (ITEM_HEADER(source)) {
    case 1:
    case 2:
        size = 0x14;
        break;
    case 3:
    case 4:
    case 5:
        size = 0xc;
        break;
    case 6:
        size = 8;
        break;
    }
    input = (unsigned char*)source;
    offset = (int)((unsigned char*)destination - input);
    for (i = 0; i != size; ++i, ++input)
        input[offset] = *input;
    destination->next = next;
}

// Returns the next item of a list, optionally restricted to a type.
// Original: WEATHERM.DLL 0x20ac3190
// FUNCTION: WEATHERM 0x20ac3190
WeatherItem* NextWeatherItem(WeatherBlock* block, WeatherItem* item, int type)
{
    WeatherItem** head;

    if (block == NULL) {
        item = NULL;
    } else if (item != NULL) {
        item = item->next;
        while (item != NULL) {
            if (type == 0 || type == ITEM_HEADER(item))
                break;
            item = item->next;
        }
    } else {
        head = GetWeatherList(block, type);
        if (head != NULL) {
            item = *head;
            if (item != NULL) {
                while (type != ITEM_HEADER(item)) {
                    item = item->next;
                    if (item == NULL)
                        break;
                }
            }
        } else {
            item = NULL;
        }
    }
    return item;
}

// Appends an item to the list of its type.
// Original: WEATHERM.DLL 0x20ac31f0
// FUNCTION: WEATHERM 0x20ac31f0
void AppendWeatherItem(WeatherBlock* block, WeatherItem* item, int type)
{
    WeatherItem** head;
    WeatherItem* last;
    WeatherItem* next;

    if (block != NULL && item != NULL) {
        head = GetWeatherList(block, type);
        if (head != NULL) {
            if (*head != NULL) {
                last = *head;
                next = last->next;
                while (next != NULL) {
                    last = next;
                    next = last->next;
                }
                last->next = item;
            } else {
                *head = item;
            }
        }
    }
}

// Maps an item type to the list that holds it.
// Original: WEATHERM.DLL 0x20ac3230
// FUNCTION: WEATHERM 0x20ac3230
WeatherItem** GetWeatherList(WeatherBlock* block, int type)
{
    switch (type) {
    case 1:
        return &block->lists[0];
    case 2:
        return &block->lists[1];
    case 3:
        return &block->lists[2];
    case 4:
    case 5:
    case 6:
        return &block->lists[3];
    }
    return NULL;
}
