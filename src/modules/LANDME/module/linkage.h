#ifndef LANDME_LINKAGE_H
#define LANDME_LINKAGE_H

#include "module/imports.h"

void ModuleInit(void);
void ModuleDeinit(void);
void Update(void);

typedef struct LandMeLinkage {
    FS6LINK header;
    void (*update)(void); // +0x18
} LandMeLinkage;
typedef char CheckLandMeLinkage[sizeof(LandMeLinkage) == 0x1c ? 1 : -1];

extern __declspec(dllexport) LandMeLinkage Linkage;

#endif
