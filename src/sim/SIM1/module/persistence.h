#ifndef SIM1_PERSISTENCE_H
#define SIM1_PERSISTENCE_H

#include "module/state.h"

struct VariableLabel {
    int value;
    const char* text;
};

// Observed slots in the module 20 callback table.
struct FlightUtilities {
    FS6LINK header;
    void* unknown18[9];
    short (*angle)(int, int);
    void* unknown40[49];
    int (*convertLabel)(const VariableLabel*, unsigned*, void*, int);
};
typedef char CheckUtilities[offsetof(FlightUtilities, angle) == 0x3c &&
    offsetof(FlightUtilities, convertLabel) == 0x104 ? 1 : -1];

extern double g_pitch, g_bank, g_heading, g_dynamicPressure, g_heightAboveGround, g_airframeIce;
extern double g_angleUnitsPerRadian, g_scale65535;
extern unsigned g_rawPitch, g_rawBank, g_rawHeading;

void RefreshFlightAngles();
void LoadFlightVariables(void* file);
void SaveFlightVariables(void* file);
void LoadEngineVariables(void* file);
void SaveEngineVariables(void* file);
void LoadFuelVariables(void* file);
void SaveFuelVariables(void* file);

#endif
