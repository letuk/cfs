#ifndef SIM1_TANKS_H
#define SIM1_TANKS_H

#include <stddef.h>

// Runtime tank fields used by flow, level and external tank callbacks.
// The packed double at +0x1c requires the original four-byte alignment.
#pragma pack(push, 4)
struct FuelTank {
    unsigned unknown;
    double position[3];
    double capacity;
    unsigned char unknown24[12];
    double quantity;
    double minimum;
    unsigned flags;
    unsigned mask;
};
#pragma pack(pop)

typedef char CheckTankPosition[offsetof(FuelTank, position) == 4 ? 1 : -1];
typedef char CheckMask[offsetof(FuelTank, mask) == 0x44 ? 1 : -1];

extern FuelTank g_leftMain, g_leftAux, g_leftTip;
extern FuelTank g_rightMain, g_rightAux, g_rightTip;
extern FuelTank g_center, g_center2, g_center3, g_external1, g_external2;

void ConfigureTanks();
void RefillTanks();

#endif
