#ifndef ADVDRV_LINKAGE_H
#define ADVDRV_LINKAGE_H

#include <fs6/fs6link.h>
#include "adventure/adventure.h"
#include "dialogs/adventure_dialogs.h"

typedef struct AdventureLinkage {
    FS6LINK header;
    int (*isRunning)(FILETYPE* type); // +0x18
    void (*load)(char* path, FILETYPE type); // +0x1c
    void (*start)(void); // +0x20
    void (*stop)(void); // +0x24
    int (*selectAdventure)(void); // +0x28
    int (*selectAdventureAtStart)(void); // +0x2c
    int (*selectLesson)(void); // +0x30
    void (*ignoreFlightLoad)(int ignore); // +0x34
    int (*list)(FILETYPE type, unsigned* count, FoundFlight** adventures); // +0x38
} AdventureLinkage;
typedef char CheckAdventureLinkage[sizeof(AdventureLinkage) == 0x3c ? 1 : -1];

extern __declspec(dllexport) AdventureLinkage Linkage;

#endif
