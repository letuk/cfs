#ifndef SIM1_LINKAGE_H
#define SIM1_LINKAGE_H

#include "module/state.h"

struct AircraftState;
struct RuntimeEngine;
struct AirFile;
struct FlightSnapshot {
    LATLONALTPBH position;
    short worldX, worldY, worldZ, forward;
};
typedef char CheckSnapshotSize[sizeof(FlightSnapshot) == 44 ? 1 : -1];

// Writable FS6 module 25 ABI. The two instrument values are data pointers.
// Field names and signatures are reconstructed from the retail targets.
struct SimulatorLinkage {
    FS6LINK header;
    void (*GetLastFlightState)(FlightSnapshot*); // +0x18
    void (*ResetGroundPosition)(); // +0x1c
    double* indicatedPitchDegrees; // +0x20
    double* indicatedBankDegrees; // +0x24
    void (*GetAlphaUnits)(short*); // +0x28
    int (*GetElapsedTime)(double*); // +0x2c
    int (*GetWorldVelocity)(double*, double*, double*); // +0x30
    int (*GetWorldAngularVelocity)(double*, double*, double*); // +0x34
    int (*GetBodyAngularVelocity)(double*, double*, double*); // +0x38
    void (*SetForwardSpeed)(unsigned); // +0x3c
    double (*GetIndicatedKnots)(); // +0x40
    int (*GetInitialPitch)(); // +0x44
    void (*SetAttitude)(unsigned, unsigned, unsigned); // +0x48
    void (*SetPosition)(PositionComponent, PositionComponent, PositionComponent); // +0x4c
    int (*GetAircraftState)(AircraftState**); // +0x50
    int (*CopyEngineState)(RuntimeEngine*, unsigned); // +0x54
    double (*GetRatedRpm)(); // +0x58
    double (*EstimateMaximumSpeed)(); // +0x5c
    double (*GetReferenceSpeed)(); // +0x60
    void (*AddTransientForce)(const void*, double, double, double); // +0x64
    int (*LoadAirFile)(AIRCRAFT_CONTAINER*, AirFile*); // +0x68
    int (*SetGearPosition)(int); // +0x6c
    int (*SetFlapPosition)(int); // +0x70
    int (*SetFuelLevels)(double, int); // +0x74
    void (*RemoveExternalTanks)(); // +0x78
    void (*GetExternalTankMasks)(unsigned*, unsigned*); // +0x7c
    int (*EstimateFuelUse)(double*, unsigned*); // +0x80
    int (*ResetSystemFlags)(); // +0x84
    int (*ApplyEnginePreset)(unsigned, int, unsigned); // +0x88
    int (*AdjustSelectedIgnition)(int); // +0x8c
    void (*ResetAngularMotion)(); // +0x90
    void (*ResetLinearMotion)(); // +0x94
};
typedef char CheckSimulatorLinkage[sizeof(SimulatorLinkage) == 0x98 &&
    offsetof(SimulatorLinkage, indicatedPitchDegrees) == 0x20 &&
    offsetof(SimulatorLinkage, LoadAirFile) == 0x68 &&
    offsetof(SimulatorLinkage, ResetLinearMotion) == 0x94 ? 1 : -1];

extern "C" __declspec(dllexport) SimulatorLinkage Linkage;

#endif
