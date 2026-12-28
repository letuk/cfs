#ifndef SIM1_PARAMETERS_H
#define SIM1_PARAMETERS_H

// Each block is a single destination of the AIR transfer table at 0x2201e3e8.
#pragma pack(push, 4)
struct ActuatorParameters {
    unsigned sourceCount;
    double outputResponse, nominalOutput, leakRate;
    int enabled, drive;
};
struct ThrustParameters {
    double thrustPerFlow, fullThrottleFlow;
};
struct ExhaustParameters {
    double gain, scale, response;
};
struct TemperatureParameters {
    double gain, cooling, reference, response;
};
struct PressureParameters {
    double gain, reference, response;
};
#pragma pack(pop)

extern unsigned short g_rpmRange, g_baseRpm, g_n1Scale;
extern unsigned short g_referenceSpeedKnots, g_airspeedScale, g_brakeStrength;

extern ActuatorParameters g_actuatorParameters;
extern ThrustParameters g_thrustParameters;
extern ExhaustParameters g_exhaustParameters;
extern TemperatureParameters g_headParameters, g_oilParameters, g_coolantParameters;
extern PressureParameters g_oilPressureParameters, g_fuelPressureParameters;

typedef char CheckParameterSizes[sizeof(ActuatorParameters) == 36 &&
    sizeof(ThrustParameters) == 16 && sizeof(ExhaustParameters) == 24 &&
    sizeof(TemperatureParameters) == 32 && sizeof(PressureParameters) == 24 ? 1 : -1];

#endif
