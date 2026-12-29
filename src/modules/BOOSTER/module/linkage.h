#ifndef BOOSTER_LINKAGE_H
#define BOOSTER_LINKAGE_H

#include "booster.h"

struct BoosterLinkage {
    FS6LINK header;
    void (*start)(BoosterEntry* booster, unsigned area); // +0x18
    void (*stop)(BoosterEntry* booster); // +0x1c
};
typedef char CheckBoosterLinkage[sizeof(BoosterLinkage) == 0x20 ? 1 : -1];

extern "C" __declspec(dllexport) BoosterLinkage Linkage;

#endif
