#ifndef REALITY_LINKAGE_H
#define REALITY_LINKAGE_H

#include "module/imports.h"

void ModuleInit(void); // 0x20a61020
void ModuleDeinit(void); // 0x20a61079
void ResetFailures(void); // 0x20a61752
void DrawCracks(void); // 0x20a61870

typedef struct RealityLinkage {
    FS6LINK header;
    void (*resetFailures)(void); // +0x18
    void (*drawCracks)(void); // +0x1c
} RealityLinkage;
typedef char CheckRealityLinkage[sizeof(RealityLinkage) == 0x20 ? 1 : -1];

extern __declspec(dllexport) RealityLinkage Linkage;

#endif
