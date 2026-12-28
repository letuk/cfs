#ifndef SIM1_STATE_H
#define SIM1_STATE_H

#include <stddef.h>
#include <fs6/fs6link.h>
#include <fs6/global.h>

// Partial layout of the data returned for module ID 2. These are shared
// binary records, including fields the current code does not interpret.
#pragma pack(push, 4)
struct FuelFeed {
    unsigned selector;
    unsigned tankMask;
    unsigned tankCount;
    double hourlyFlow;
    int available;
};
#pragma pack(pop)

struct TankLevel {
    unsigned level;
    unsigned capacity;
};

struct EngineState {
    unsigned char controls[10];
    unsigned short n1, n2, fuelFlow;
    unsigned char parameters[0x70];
    FuelFeed feed;
};

struct PositionComponent {
    unsigned short low;
    unsigned short fraction;
    unsigned long whole;
};

struct SimulatorState {
    unsigned char beforeSpeed[0x2b4];
    unsigned groundSpeed;
    unsigned char beforeFuel[0x324 - 0x2b8];
    unsigned short checkFuel;
    unsigned char beforePosition[0x560 - 0x326];
    PositionComponent position[3];
    unsigned attitude[3];
    unsigned char beforeAircraft[0x600 - 0x584];
    int aircraftType;
    unsigned char unknown604;
    unsigned char engineType;
    unsigned char beforePositionFlags[0x82c - 0x606];
    unsigned short positionMode, holdPosition;
    unsigned char unknown830[8];
    int overrideHold;
    unsigned char beforeEngines[0x88c - 0x83c];
    EngineState engines[4];
    unsigned short engineCount;
    unsigned char beforeDensity[6];
    short fuelDensity;
    unsigned char beforeRate[0xc1a - 0xaf6];
    unsigned short simulationRate;
    unsigned char beforeLevels[0x120c - 0xc1c];
    TankLevel center, leftMain, leftAux, leftTip, rightMain, rightAux, rightTip;
    TankLevel center2, center3, external1, external2;
};

// The loader consumes a sequence of ModuleImport pairs. Only the second
// pair supplies the shared state used here, so give its pointer a type.
struct SimulatorImports {
    ModuleImport api;
    int stateId;
    union { SimulatorState* state; GLOBAL* global; };
    ModuleImport remaining[11];
};

extern "C" __declspec(dllexport) SimulatorImports ImportTable;

typedef char CheckImportSize[sizeof(SimulatorImports) == 0x68 ? 1 : -1];
typedef char CheckStatePointer[offsetof(SimulatorImports, state) == 0xc ? 1 : -1];
typedef char CheckEngineCount[offsetof(SimulatorState, engineCount) == offsetof(GLOBAL, number_of_engines) ? 1 : -1];
typedef char CheckEngineStride[sizeof(EngineState) == sizeof(ENG) ? 1 : -1];
typedef char CheckSharedState[
    offsetof(SimulatorState, engines) == offsetof(GLOBAL, eng1) &&
    offsetof(SimulatorState, groundSpeed) == offsetof(GLOBAL, ground_velocity) &&
    offsetof(SimulatorState, center) == offsetof(GLOBAL, fuel_tanks) ? 1 : -1];
typedef char CheckPosition[offsetof(SimulatorState, position) == 0x560 ? 1 : -1];
typedef char CheckExternal[offsetof(SimulatorState, external2) == 0x125c ? 1 : -1];

#endif
