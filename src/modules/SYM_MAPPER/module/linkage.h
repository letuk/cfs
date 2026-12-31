#ifndef SYM_MAPPER_LINKAGE_H
#define SYM_MAPPER_LINKAGE_H

#include "map/symbolic_map.h"

void ModuleInit(void); // 0x20a91020, also the ModuleDeinit of the table

typedef struct SymMapperLinkage {
    FS6LINK header;
    void (*prepareMapView)(ROTMTRX* matrix); // +0x18
    void (*drawMapView)(AWIND* window); // +0x1c
    void (*getMapAltitude)(AWIND* window, SIF48* altitude, SIF48* eyeAltitude); // +0x20
    void (*initMap)(AWIND* window); // +0x24
    void (*unused28)(int unused); // +0x28
} SymMapperLinkage;
typedef char CheckSymMapperLinkage[sizeof(SymMapperLinkage) == 0x2c ? 1 : -1];

extern __declspec(dllexport) SymMapperLinkage Linkage;

#endif
