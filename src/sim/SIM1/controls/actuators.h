#ifndef SIM1_ACTUATOR_SUPPLY_H
#define SIM1_ACTUATOR_SUPPLY_H

#include <stddef.h>

#pragma pack(push, 4)
struct ActuatorSource {
    int drive, stopped;
    double output;
    int leaking;
    double loss;
    unsigned char unknown1c[4];
};
#pragma pack(pop)
typedef char CheckSourceLayout[offsetof(ActuatorSource, loss) == 0x14 ? 1 : -1];

extern ActuatorSource* g_actuatorSources[4];
void UpdateActuatorSources();

#endif
