#ifndef FLIGHT_SERVICES_H
#define FLIGHT_SERVICES_H

#include <fs6/fs6link.h>
#include <fs6/global.h>
#include <fs6/file_types.h>

typedef struct FlightVariable FlightVariable;
typedef struct VariableName VariableName;
typedef struct FoundFlight FoundFlight;

// Callback tables of the modules in FLIGHT's import table. Offsets come from the
// retail call sites, argument counts from the stack cleanup of the retail
// targets named in the comments. The member names are reconstructions from the
// callers and from the code of the targets.

// ACONTAIN.DLL, module 23.
typedef struct AircraftLinkage {
    FS6LINK header;
    void* unknown18[5];
    int (*loadAircraft)(const char* title); // +0x2c, retail target 0x20601980
    void* unknown30;
    int (*getName)(AIRCRAFT_CONTAINER* container, int kind, char* name, unsigned size); // +0x34, retail target 0x20601c80
} AircraftLinkage;
typedef char CheckAircraftLinkage[sizeof(AircraftLinkage) == 0x38 ? 1 : -1];

// CHAIN.DLL, module 4.
typedef struct EventLinkage {
    FS6LINK header;
    void* unknown18[2];
    void (*post)(unsigned event, unsigned value, unsigned data); // +0x20, retail target 0x206d12e0
} EventLinkage;
typedef char CheckEventLinkage[sizeof(EventLinkage) == 0x24 ? 1 : -1];

// CONTROLS.DLL, module 16. The meaning of the arguments is open.
typedef struct ControlLinkage {
    FS6LINK header;
    void* unknown18[4];
    int (*unknown28)(int); // +0x28, retail target 0x206ea4ef
    int (*unknown2c)(int); // +0x2c, retail target 0x206ea347
    int (*unknown30)(int); // +0x30, retail target 0x206ea57e
    int (*unknown34)(int); // +0x34, retail target 0x206ea27a
    int (*unknown38)(int, int); // +0x38, retail target 0x206ea07f
    void* unknown3c[3];
    int (*unknown48)(void); // +0x48, retail target 0x206e73e3
} ControlLinkage;
typedef char CheckControlLinkage[sizeof(ControlLinkage) == 0x4c ? 1 : -1];

// FACILITIES.DLL, module 37.
typedef struct FacilityDataLinkage {
    FS6LINK header;
    void* unknown18[3];
    int (*selectAirport)(void* selection, void*); // +0x24, retail target 0x207224e0
} FacilityDataLinkage;
typedef char CheckFacilityDataLinkage[sizeof(FacilityDataLinkage) == 0x28 ? 1 : -1];

// MAIN.DLL, module 3. Prototypes from src/modules/MAIN/module/linkage.h.
typedef struct MainLinkage {
    FS6LINK header;
    void* unknown18[9];
    void (*updateTimeZone)(int mode, unsigned short day); // +0x3c, retail target 0x209444ca
    void* unknown40[22];
    int (*showClockDialog)(void); // +0x98, retail target 0x20932f00
    void* unknown9c;
    char* (*formatClock)(void); // +0xa0, retail target 0x20932e70
    int (*showWeatherDialog)(void); // +0xa4, retail target 0x20945cf0
    void* unknowna8;
    int (*selectAircraft)(void); // +0xac, retail target 0x20931160
} MainLinkage;
typedef char CheckMainLinkage[sizeof(MainLinkage) == 0xb0 ? 1 : -1];

// NUMERIC.DLL, module 17.
typedef struct NumericLinkage {
    FS6LINK header;
    char* (*formatValue)(const void* value, int format, char* text); // +0x18, retail target 0x20a23e00
} NumericLinkage;
typedef char CheckNumericLinkage[sizeof(NumericLinkage) == 0x1c ? 1 : -1];

// UTIL.DLL, module 20. The variable services work on private profile files.
typedef struct UtilityLinkage {
    FS6LINK header;
    void* unknown18[28];
    // Lists the flights of up to two folders. A flight whose title cannot be read is left
    // out. Entries are sorted by title (order 1) or by path (order 2).
    int (*findFlights)(unsigned folderId, unsigned secondFolderId, FILETYPE type, unsigned* count, FoundFlight** flights,
        int (*readTitle)(char* path, char* title), int (*readDescription)(char* path, char* description),
        int (*readDetails)(char* path, char* details), int order); // +0x88, retail target 0x20aa24a0
    void* unknown8c[2];
    int (*message)(int buttons, int icon, const char*, const char*, const char*, const char*, const char*, int); // +0x94, up to five texts or string IDs, last argument unknown, retail target 0x20aa37c0
    void* unknown98[22];
    int (*saveVariables)(const char* section, FlightVariable* variables, void* record, const char* path, FILETYPE type); // +0xf0, retail target 0x20aa1090
    int (*loadVariable)(const char* section, FlightVariable* variable, void* record, const char* path, FILETYPE type); // +0xf4, -1 if the keyword is missing, retail target 0x20aa10e0
    int (*saveVariable)(const char* section, FlightVariable* variable, void* record, const char* path, FILETYPE type); // +0xf8, retail target 0x20aa1130
    int (*readValue)(const char* section, const char* keyword, void* value, int format, const void* conversion, const char* path, FILETYPE type); // +0xfc, retail target 0x20aa1170
    int (*writeValue)(const char* section, const char* keyword, const void* value, int format, const void* conversion, const char* path, FILETYPE type); // +0x100, retail target 0x20aa1aa0
    int (*convertName)(const VariableName* names, int* value, char* text, int parse); // +0x104, retail target 0x20aa1fc0
} UtilityLinkage;
typedef char CheckUtilityLinkage[offsetof(UtilityLinkage, findFlights) == 0x88 &&
    offsetof(UtilityLinkage, message) == 0x94 && offsetof(UtilityLinkage, saveVariables) == 0xf0 &&
    sizeof(UtilityLinkage) == 0x108 ? 1 : -1];

// WEATHERM.DLL, module 27.
typedef struct WeatherLinkage {
    FS6LINK header;
    void* unknown18[2];
    int (*createWeather)(void); // +0x20, creates clouds and winds if GLOBAL asks for it, retail target 0x20ac201b
} WeatherLinkage;
typedef char CheckWeatherLinkage[sizeof(WeatherLinkage) == 0x24 ? 1 : -1];

#endif
