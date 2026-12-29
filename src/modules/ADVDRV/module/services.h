#ifndef ADVDRV_SERVICES_H
#define ADVDRV_SERVICES_H

#include <fs6/file_types.h>
#include <fs6/fs6link.h>
#include <fs6/global.h>

// Callback tables of the modules in ADVDRV's import table. Offsets come from the
// retail call sites, prototypes from the sources of the reconstructed modules and
// from the stack cleanup of the retail targets of all others.

// MAIN.DLL, module 3. Prototypes from src/modules/MAIN/module/linkage.h.
typedef struct MainLinkage {
    FS6LINK header;
    void* unknown18[8];
    void (*computeBearing)(const LATLONALT* origin, const LATLONALT* target, unsigned short* bearing, int* distance); // +0x38
    void (*updateTimeZone)(int localTimeChanged, unsigned short day); // +0x3c
    void* unknown40[2];
    int (*getDmeReading)(int reading, unsigned* value); // +0x48
    void* unknown4c[10];
    void (*updateClockReadout)(void); // +0x74
} MainLinkage;
typedef char CheckMainLinkage[sizeof(MainLinkage) == 0x78 ? 1 : -1];

// CHAIN.DLL, module 4. Prototypes from src/modules/CHAIN/module/linkage.h.
typedef int (*EventHandler)(unsigned value, unsigned data);

typedef struct EventLinkage {
    FS6LINK header;
    int (*add)(unsigned chain, EventHandler handler); // +0x18
    int (*remove)(unsigned chain, EventHandler handler); // +0x1c
} EventLinkage;
typedef char CheckEventLinkage[sizeof(EventLinkage) == 0x20 ? 1 : -1];

#define CHAIN_FRAME 1
#define CHAIN_18_HZ 2
#define CHAIN_1_HZ 3
#define CHAIN_6_HZ 5
#define CHAIN_COMMAND 11
#define CHAIN_NOTIFICATION 20

// Values of CHAIN_NOTIFICATION.
#define NOTIFY_FLIGHT_LOADED 0x28
#define NOTIFY_SHUTDOWN 0x37
#define NOTIFY_MESSAGE_END 0x50 // Data is the node of the message.
#define NOTIFY_END_FLIGHT 0x80

// DEMO.DLL, module 7.
typedef struct DemoLinkage {
    FS6LINK header;
    void* unknown18[4];
    int (*play)(char* path, int mode); // +0x28, retail target 0x2071238e
} DemoLinkage;
typedef char CheckDemoLinkage[sizeof(DemoLinkage) == 0x2c ? 1 : -1];

// UTIL.DLL, module 20. Prototypes from src/modules/UTIL/module/linkage.h.
typedef struct ProgressMessage ProgressMessage;

typedef struct FoundFlight {
    char title[0x100];
    char description[0x400];
    char details[0x400];
    char path[MAX_PATH]; // +0x900
    int editable;
    int unknowna08[9];
} FoundFlight;
typedef char CheckFoundFlight[sizeof(FoundFlight) == 0xa2c ? 1 : -1];

// Options of comparePositions
#define COMPARE_DISTANCE 1
#define COMPARE_LEVEL 8 // Ignores the altitudes

typedef struct UtilityLinkage {
    FS6LINK header;
    void* unknown18[12];
    void (*longitudeToMeters)(const ANGL48* longitude, const SIF48* latitude, SIF48* meters); // +0x48
    void* unknown4c[2];
    void (*comparePositions)(const LATLONALT* from, const LATLONALT* to, unsigned char options, unsigned* distance, unsigned short* bearing, unsigned char* scale); // +0x54
    void* unknown58[12];
    int (*findFlights)(unsigned folderId, unsigned secondFolderId, FILETYPE type, unsigned* count, FoundFlight** flights,
        int (*readTitle)(char* path, char* title), int (*readDescription)(char* path, char* description),
        int (*readDetails)(char* path, char* details), int order); // +0x88
    void* unknown8c[2];
    int (*showMessage)(int buttons, int icon, const char* text, const char*, const char*, const char*, const char*, int); // +0x94
    int (*showProgress)(ProgressMessage** progress, int icon, const char* text, const char*, const char*, const char*, const char*, int); // +0x98
    int (*closeProgress)(ProgressMessage** progress); // +0x9c
    int (*roundToInteger)(double value); // +0xa0
    unsigned (*roundToUnsigned)(double value); // +0xa4
    double (*randomFraction)(void); // +0xa8
    void* unknownac[23];
    unsigned (*calculateChecksum)(const unsigned char* data, unsigned size); // +0x108
} UtilityLinkage;
typedef char CheckUtilityLinkage[sizeof(UtilityLinkage) == 0x10c ? 1 : -1];

// WINMSG.DLL, module 22. Prototypes from src/modules/WINMSG/module/linkage.h.
typedef struct MessageLinkage {
    FS6LINK header;
    void* (*show)(char* text, int type, unsigned ticks, int append); // +0x18
    void (*hide)(int type); // +0x1c
    void (*clear)(void); // +0x20
} MessageLinkage;
typedef char CheckMessageLinkage[sizeof(MessageLinkage) == 0x24 ? 1 : -1];

// Types of messages in WINMSG.
#define MESSAGE_DISPLAY 5
#define MESSAGE_COM 6

// AI_PLAYR.DLL, module 38. Aircraft are numbered by the mission.
typedef struct MissionLinkage {
    FS6LINK header;
    void* unknown18[4];
    int (*startMission)(const char* file, int gameMode, int); // +0x28, retail target 0x20645000
    void* unknown2c;
    int (*endMission)(void); // +0x30, deletes the current mission, retail target 0x20643d20
    void* unknown34[12];
    const LATLONALT* (*getPosition)(int aircraft); // +0x64, retail target 0x20644320
    const PBH32* (*getAttitude)(int aircraft); // +0x68, retail target 0x20644350
    int (*getCounts)(int aircraft, unsigned* first, unsigned* second); // +0x6c, retail target 0x206443b0
    int (*getValue70)(int aircraft, double* value); // +0x70, retail target 0x20644290
    int (*getClosingSpeed)(int aircraft, double* speed); // +0x74, relative to the user's aircraft, retail target 0x20644140
    int (*getRelativeBearing)(int aircraft, double* degrees); // +0x78, seen from the user's aircraft, retail target 0x20644070
    int (*getValue7c)(void); // +0x7c, retail target 0x20644300
    void* unknown80[12];
    void (*setFlagB0)(int value); // +0xb0, can only be set, retail target 0x20650790
    void (*setFlagB4)(int value); // +0xb4, retail target 0x206507e0
    void (*getFlags)(int* flagB0, int* flagB4); // +0xb8, retail target 0x20650800
    void (*setValueBC)(int value); // +0xbc, retail target 0x20651980
    void* unknownc0;
    int (*getValueBC)(void); // +0xc4, retail target 0x20651970
} MissionLinkage;
typedef char CheckMissionLinkage[sizeof(MissionLinkage) == 0xc8 ? 1 : -1];

// SOUND.DLL, module 39.
typedef struct SoundLinkage {
    FS6LINK header;
    void* unknown18[5];
    long (*getVolume)(int group); // +0x2c, retail target 0x20a81460
    void* unknown30[5];
    int (*control)(int sound, const void* data); // +0x44, retail target 0x20a83f10
} SoundLinkage;
typedef char CheckSoundLinkage[sizeof(SoundLinkage) == 0x48 ? 1 : -1];

// FLIGHT.DLL, module 44. Types from src/modules/FLIGHT/module/flight_file.h.
typedef struct FlightReference {
    FILETYPE type;
    char path[MAX_PATH];
} FlightReference;
typedef char CheckFlightReference[sizeof(FlightReference) == 0x108 ? 1 : -1];

typedef struct FlightLinkage {
    FS6LINK header;
    void* unknown18[9];
    int (*loadFlight)(const FlightReference* flight); // +0x3c
} FlightLinkage;
typedef char CheckFlightLinkage[sizeof(FlightLinkage) == 0x40 ? 1 : -1];

// Simulation module, for example SIM1.sim. See GLOBAL::sim_module_ptr and
// src/sim/SIM1/module/linkage.h.
typedef struct SimulationLinkage {
    FS6LINK header;
    void* unknown18[4];
    void (*getAlphaUnits)(short* angle); // +0x28
} SimulationLinkage;
typedef char CheckSimulationLinkage[sizeof(SimulationLinkage) == 0x2c ? 1 : -1];

#endif
