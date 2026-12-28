#ifndef SIM1_PAYLOAD_H
#define SIM1_PAYLOAD_H

// Partial layouts from the aircraft pointer chain and the two independent
// array strides in UpdateMassProperties. Distances in this table are metres.
#include <stddef.h>

#pragma pack(push, 4)
struct LoadType {
    unsigned char unknown[0x34];
    unsigned category;
};

struct LoadStation {
    unsigned kind, typeIndex;
    unsigned char unknown08[0x48 - 8];
    double position[3];
    unsigned char unknown60[0x78 - 0x60];
    unsigned groupCount;
    unsigned char unknown7c[0x288 - 0x7c];
    double unitWeight;
};

struct StationState {
    unsigned char unknown[0xfc];
    unsigned counts[8];
};

struct LoadConfiguration {
    unsigned char unknown[0x1c];
    unsigned typeCount;
    LoadType* types;
    unsigned char unknown24[8];
    unsigned body;
    unsigned coolingSystem, oilSystem;
    unsigned engines[4];
    unsigned actuatorSystem;
    unsigned char unknown4c[8];
    unsigned centerTanks, unknown58, leftTanks;
    unsigned char unknown60[8];
    unsigned rightTanks;
    unsigned char unknown6c[0x88 - 0x6c];
    unsigned innerLeft;
    unsigned unknown8c, leftFlap, unknown94, leftGear;
    unsigned outerLeft, leftAileron, innerRight;
    unsigned unknownA8, rightFlap, unknownB0, rightGear;
    unsigned outerRight, rightAileron;
    unsigned fin, stabilizer;
    unsigned leftElevator, rightElevator, rudder;
    unsigned centerGear;
    unsigned char unknownD8[0xe4 - 0xd8];
    unsigned stationCount;
    LoadStation* stations;
};

struct AircraftData {
    unsigned char unknown[0x25c];
    double referenceSpeedKnots;
    unsigned char unknown264[0x8e4 - 0x264];
    LoadConfiguration* loads;
};
struct SurfaceState {
    unsigned short unknown, lossPercent;
    // UpdateHeadTemperature reads the full word at offset 4.
    unsigned short flags, reserved;
};

// Partial record returned by the module callback at 0x220168a0.
struct AircraftState {
    unsigned unknown;
    AircraftData* data;
    unsigned char unknown08[0x38c - 8];
    double terrainElevation;
    unsigned char unknown394[0xa2c - 0x394];
    unsigned defaultState[(0xbb0 - 0xa2c) / 4];
    SurfaceState* surfaces;
    unsigned* state;
    unsigned char unknownBB8[8];
    int controlsEnabled;
    unsigned unknownBC4;
    StationState* stations;
};

#pragma pack(pop)

extern AircraftState g_aircraft;
int GetAircraftState(AircraftState** state);

typedef char CheckAircraftState[offsetof(AircraftState, data) == 4 &&
    offsetof(AircraftData, referenceSpeedKnots) == 0x25c &&
    offsetof(AircraftData, loads) == 0x8e4 &&
    offsetof(AircraftState, defaultState) == 0xa2c && offsetof(AircraftState, state) == 0xbb4 &&
    offsetof(AircraftState, terrainElevation) == 0x38c &&
    offsetof(AircraftState, surfaces) == 0xbb0 && offsetof(AircraftState, controlsEnabled) == 0xbc0 &&
    offsetof(AircraftState, stations) == 0xbc8 ? 1 : -1];

typedef char CheckStationLayout[sizeof(LoadStation) == 0x290 && sizeof(StationState) == 0x11c &&
    sizeof(LoadType) == 0x38 && offsetof(LoadStation, unitWeight) == 0x288 &&
    offsetof(LoadConfiguration, centerTanks) == 0x54 && offsetof(LoadConfiguration, leftTanks) == 0x5c &&
    offsetof(LoadConfiguration, rightTanks) == 0x68 &&
    sizeof(SurfaceState) == 8 && offsetof(LoadConfiguration, leftFlap) == 0x90 &&
    offsetof(LoadConfiguration, rightFlap) == 0xac &&
    offsetof(LoadConfiguration, leftGear) == 0x98 && offsetof(LoadConfiguration, rightGear) == 0xb4 &&
    offsetof(LoadConfiguration, centerGear) == 0xd4 &&
    offsetof(LoadConfiguration, stationCount) == 0xe4 ? 1 : -1];

#endif
