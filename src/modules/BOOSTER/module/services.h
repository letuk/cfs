#ifndef BOOSTER_SERVICES_H
#define BOOSTER_SERVICES_H

#include <fs6/fs6link.h>
#include <fs6/global.h>

typedef struct ProgressMessage ProgressMessage;

// Callback tables of the modules in BOOSTER's import table. Offsets come from the
// retail call sites, argument counts from the targets named in the comments.

// CHAIN.DLL, module 4.
typedef void (*EventHandler)(unsigned value, unsigned data);
typedef struct EventLinkage {
    FS6LINK header;
    void (*add)(unsigned chain, EventHandler handler); // +0x18, retail target 0x206d1070
    void (*remove)(unsigned chain, EventHandler handler); // +0x1c, retail target 0x206d11e0
} EventLinkage;
typedef char CheckEventLinkage[sizeof(EventLinkage) == 0x20 ? 1 : -1];

// UTIL.DLL, module 20. Prototypes from src/modules/UTIL/module/linkage.h.
typedef struct UtilityLinkage {
    FS6LINK header;
    void* unknown18[11];
    void (*metersToLongitude)(const SIF48* meters, const SIF48* latitude, ANGL48* longitude); // +0x44
    void (*longitudeToMeters)(const ANGL48* longitude, const SIF48* latitude, SIF48* meters); // +0x48
    void* unknown4c[18];
    int (*showMessage)(int buttons, int icon, const char*, const char*, const char*, const char*, const char*, int); // +0x94
    int (*showProgress)(ProgressMessage** progress, int icon, const char*, const char*, const char*, const char*, const char*, int); // +0x98
    int (*closeProgress)(ProgressMessage** progress); // +0x9c
} UtilityLinkage;
typedef char CheckUtilityLinkage[offsetof(UtilityLinkage, showMessage) == 0x94 && sizeof(UtilityLinkage) == 0xa0 ? 1 : -1];

// FE.DLL, module 18. Prototypes from src/modules/FE/module/linkage.h.
typedef struct FacilityLinkage {
    FS6LINK header;
    void* unknown18[23];
    int (*addSceneryFile)(unsigned area, char* name); // +0x74
    void (*removeSceneryFile)(unsigned area, char* name); // +0x78
} FacilityLinkage;
typedef char CheckFacilityLinkage[sizeof(FacilityLinkage) == 0x7c ? 1 : -1];

#endif
