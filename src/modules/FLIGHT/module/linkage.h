#ifndef FLIGHT_LINKAGE_H
#define FLIGHT_LINKAGE_H

#include "module/functions.h"

typedef struct FlightLinkage {
    FS6LINK header;
    int (*showCreateFlightDialog)(void); // +0x18
    int (*showSaveFlightDialog)(void); // +0x1c
    int (*showChallengeDialog)(void); // +0x20
    int (*showSelectFlightDialog)(void); // +0x24
    int (*selectFlight)(char* path, char* current); // +0x28
    int (*saveTemporaryFlight)(void); // +0x2c
    int (*deleteTemporaryFlight)(void); // +0x30
    int (*loadStartupFlight)(void); // +0x34
    int (*reloadFlight)(void); // +0x38
    int (*loadFlight)(const FlightReference* flight); // +0x3c
    int (*saveFlight)(const char* title, const char* description); // +0x40
    int (*loadVariables)(const char* section, FlightVariable* variables, void* record, const FlightFile* file); // +0x44
    int (*saveVariables)(const char* section, FlightVariable* variables, void* record, const FlightFile* file); // +0x48
    int (*loadCurrentVariables)(const char* section, FlightVariable* variables, void* record); // +0x4c
    void (*loadVariable)(const char* section, FlightVariable* variable, void* record, const FlightFile* file); // +0x50
    int (*saveVariable)(const char* section, FlightVariable* variable, void* record, const FlightFile* file); // +0x54
    void (*readValue)(const char* section, const char* keyword, void* value, int format, const void* conversion, const FlightFile* file); // +0x58
    int (*writeValue)(const char* section, const char* keyword, const void* value, int format, const void* conversion, const FlightFile* file); // +0x5c
} FlightLinkage;
typedef char CheckFlightLinkage[sizeof(FlightLinkage) == 0x60 ? 1 : -1];

extern __declspec(dllexport) FlightLinkage Linkage;

#endif
