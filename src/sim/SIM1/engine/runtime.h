#ifndef SIM1_ENGINE_RUNTIME_H
#define SIM1_ENGINE_RUNTIME_H

#include <stddef.h>
#include "module/state.h"

// Private SIM1 engine data. The shared ENG records use a different layout.
#pragma pack(push, 4)
struct RuntimeEngine {
    double rpm;
    double manifoldPressure;
    double throttle, mixture, propeller;
    double coolingFlap, antiIce, unknown38, coolantLevel;
    int magneto1, magneto2;
    double starterSeconds;
    double fuelAirRatio;
    double shaftPower;
    double torque;
    unsigned char unknown70[8];
    double auxiliaryTorque;
    // The alternate turbine path writes a 32-bit float at the same offset.
    union {
        int running;
        float turbineCombustion;
    };
    int boostDisabled, boostActive;
    double boostSeconds;
    double boostControl;
    double bladeAngle;
    double thrust;
    double exhaustTemperature, unknownB4, headTemperature, oilTemperature;
    double coolantTemperature, oilPressure, oilLoss, fuelPressure, powerFraction;
    double slipstream;
    double systemLoss;
    double thrustArm, verticalArm;
    double longitudinalArm;
    FuelFeed feed;
};
#pragma pack(pop)
typedef char CheckEngineThrust[offsetof(RuntimeEngine, thrust) == 0xa4 &&
                              offsetof(RuntimeEngine, thrustArm) == 0x104 &&
                              offsetof(RuntimeEngine, feed) == 0x11c &&
                              sizeof(RuntimeEngine) == 0x134 ? 1 : -1];

extern RuntimeEngine g_engine1, g_engine2, g_engine3, g_engine4;
extern RuntimeEngine* g_engines[4];
extern ENG* g_sharedEngines[4];
extern unsigned short g_rpmScale;
extern double g_ratedRpm;
void UpdatePropellers();

#endif
