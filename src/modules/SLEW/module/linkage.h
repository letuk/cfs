#ifndef SLEW_LINKAGE_H
#define SLEW_LINKAGE_H

#include "module/imports.h"

void ModuleInit(void); // 0x20a71650, also the ModuleDeinit of the table
void Update(void);

typedef struct SlewLinkage {
    FS6LINK header;
    void (*update)(void); // +0x18
} SlewLinkage;
typedef char CheckSlewLinkage[sizeof(SlewLinkage) == 0x1c ? 1 : -1];

extern __declspec(dllexport) SlewLinkage Linkage;

#endif
