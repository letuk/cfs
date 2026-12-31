#ifndef SLEW_SERVICES_H
#define SLEW_SERVICES_H

#include <fs6/fs6link.h>
#include <fs6/global.h>

// Callback tables of the modules in SLEW's import table. Offsets come from the
// retail call sites and the reconstructed target modules.

// G3D.DLL, module 14.
// Slot +0x58 is G3D 0x20895d5f. It queries the elevation in meters at a
// position. The optional normal receives three doubles (0, 1, 0), the optional
// result receives 0xff or 1, and flags selects the lookups: bit 0 the scenery
// fallback, bit 1 an immediate result, bit 2 the terrain grid and bit 3 the
// object pass. SLEW passes 0xf.
typedef struct Graphics3DLinkage {
    FS6LINK header;
    void* unknown18[16];
    int (*queryGround)(const LATLONALT* position, double* elevation,
                       double* normal, int* result, int flags); // +0x58
} Graphics3DLinkage;
typedef char CheckGraphics3DLinkage[sizeof(Graphics3DLinkage) == 0x5c ? 1 : -1];

// UTIL.DLL, module 20. Prototypes from src/modules/UTIL/module/linkage.h.
typedef struct UtilityLinkage {
    FS6LINK header;
    unsigned (*squareRoot64)(const __int64* square); // +0x18
    void* unknown1c[4];
    void (*sinCos)(unsigned short angle, short* sine, short* cosine); // +0x2c
    void* unknown30[5];
    void (*metersToLongitude)(const SIF48* meters, const SIF48* latitude,
                              ANGL48* longitude); // +0x44
    void* unknown48[27];
    void (*doubleToLatitude)(const double* meters, SIF48* latitude); // +0xb4
} UtilityLinkage;
typedef char CheckUtilityLinkage[sizeof(UtilityLinkage) == 0xb8 ? 1 : -1];

// SIM1.sim, module 25. Only the slots used by the slew mode.
typedef struct SimulatorLinkage {
    FS6LINK header;
    void* unknown18[11];
    int (*GetInitialPitch)(void); // +0x44
    void* unknown48[18];
    void (*ResetAngularMotion)(void); // +0x90
    void (*ResetLinearMotion)(void); // +0x94
} SimulatorLinkage;
typedef char CheckSimulatorLinkage[sizeof(SimulatorLinkage) == 0x98 ? 1 : -1];

#endif
