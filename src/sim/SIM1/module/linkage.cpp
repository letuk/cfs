#include "module/linkage.h"
#include "events.h"

void GetLastFlightState(FlightSnapshot*);
void ResetGroundPosition();
extern double g_indicatedPitchDegrees;
extern double g_indicatedBankDegrees;
void GetAlphaUnits(short*);
int GetElapsedTime(double*);
int GetWorldVelocity(double*, double*, double*);
int GetWorldAngularVelocity(double*, double*, double*);
int GetBodyAngularVelocity(double*, double*, double*);
void SetForwardSpeed(unsigned);
double GetIndicatedKnots();
int GetInitialPitch();
void SetAttitude(unsigned, unsigned, unsigned);
void SetPosition(PositionComponent, PositionComponent, PositionComponent);
int GetAircraftState(AircraftState**);
int CopyEngineState(RuntimeEngine*, unsigned);
double GetRatedRpm();
double EstimateMaximumSpeed();
double GetReferenceSpeed();
void AddTransientForce(const void*, double, double, double);
int LoadAirFile(AIRCRAFT_CONTAINER*, AirFile*);
int SetGearPosition(int);
int SetFlapPosition(int);
int SetFuelLevels(double, int);
void RemoveExternalTanks();
void GetExternalTankMasks(unsigned*, unsigned*);
int EstimateFuelUse(double*, unsigned*);
int ResetSystemFlags();
int ApplyEnginePreset(unsigned, int, unsigned);
int AdjustSelectedIgnition(int);
void ResetAngularMotion();
void ResetLinearMotion();

extern "C" {
// GLOBAL: SIM1 0x2201d068
__declspec(dllexport) SimulatorLinkage Linkage = {
    { 25, ModuleInit, ModuleDeinit, 0, 0, 0 },
    GetLastFlightState,
    ResetGroundPosition,
    &g_indicatedPitchDegrees,
    &g_indicatedBankDegrees,
    GetAlphaUnits,
    GetElapsedTime,
    GetWorldVelocity,
    GetWorldAngularVelocity,
    GetBodyAngularVelocity,
    SetForwardSpeed,
    GetIndicatedKnots,
    GetInitialPitch,
    SetAttitude,
    SetPosition,
    GetAircraftState,
    CopyEngineState,
    GetRatedRpm,
    EstimateMaximumSpeed,
    GetReferenceSpeed,
    AddTransientForce,
    LoadAirFile,
    SetGearPosition,
    SetFlapPosition,
    SetFuelLevels,
    RemoveExternalTanks,
    GetExternalTankMasks,
    EstimateFuelUse,
    ResetSystemFlags,
    ApplyEnginePreset,
    AdjustSelectedIgnition,
    ResetAngularMotion,
    ResetLinearMotion
};
}
