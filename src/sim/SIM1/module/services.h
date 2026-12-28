#ifndef SIM1_SERVICES_H
#define SIM1_SERVICES_H

#include <fs6/fs6link.h>
#include <fs6/global.h>

// Module 20 returns the sample used to select a failure through ST(0).
struct SampleLinkage {
    FS6LINK header;
    void* other[18];
    int (*sampleInteger)();
    void* unknown64[12];
    void (*message)(int, int, const char*, int, int, int, int, int);
    void* unknown98[4];
    double (*sample)();
};
typedef char CheckSampleSlot[offsetof(SampleLinkage, sampleInteger) == 0x60 &&
                            offsetof(SampleLinkage, message) == 0x94 &&
                            offsetof(SampleLinkage, sample) == 0xa8 ? 1 : -1];

struct EngineMessages {
    FS6LINK header;
    void* other[2];
    void (*notify)(int, int, int);
};
typedef char CheckEngineMessageSlot[offsetof(EngineMessages, notify) == 0x20 ? 1 : -1];

struct AircraftModels {
    FS6LINK header;
    void* other[7];
    int (*getName)(AIRCRAFT_CONTAINER*, int, char*, unsigned);
    void (*set)(AIRCRAFT_CONTAINER*, int);
    void* unknown3c;
    int (*get)(AIRCRAFT_CONTAINER*);
};
typedef char CheckModelSlots[offsetof(AircraftModels, getName) == 0x34 &&
                            offsetof(AircraftModels, set) == 0x38 &&
                            offsetof(AircraftModels, get) == 0x40 ? 1 : -1];

#pragma pack(push, 4)
struct EngineSummary {
    unsigned size;
    double powerFraction, systemLoss;
    int boostActive, running;
};
#pragma pack(pop)
typedef char CheckEngineSummary[sizeof(EngineSummary) == 0x1c ? 1 : -1];

struct WarningNotifications {
    FS6LINK header;
    void* other[3];
    void (*airData)(int, int, int);
    void* unknown28[7];
    void (*set)(int, int);
    void (*frame)(int, int, const EngineSummary*, const LATLONALTPBH*);
};
struct SimulatorOutput {
    FS6LINK header;
    void (*configure)(const short*);
    void* other[16];
    // The second argument carries a scalar or a buffer address by event ID.
    void (*set)(int, LPARAM);
};
typedef char CheckWarningSlots[offsetof(WarningNotifications, airData) == 0x24 &&
                            offsetof(WarningNotifications, frame) == 0x48 &&
                            offsetof(WarningNotifications, set) == 0x44 &&
                            offsetof(SimulatorOutput, configure) == 0x18 &&
                            offsetof(SimulatorOutput, set) == 0x5c ? 1 : -1];

#endif
