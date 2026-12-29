#ifndef WINMSG_SERVICES_H
#define WINMSG_SERVICES_H

#include <fs6/app_window.h>
#include <fs6/fs6link.h>
#include <fs6/pixrect.h>

// Callback tables of the modules in WINMSG's import table. Offsets come from the
// retail call sites, prototypes from the sources of the modules.

// CHAIN.DLL, module 4. Prototypes from src/modules/CHAIN/module/linkage.h.
typedef void (*EventHandler)(unsigned value, unsigned data);
typedef struct EventLinkage {
    FS6LINK header;
    int (*add)(unsigned chain, EventHandler handler); // +0x18
    int (*remove)(unsigned chain, EventHandler handler); // +0x1c
    void (*post)(unsigned chain, unsigned value, unsigned data); // +0x20
} EventLinkage;
typedef char CheckEventLinkage[sizeof(EventLinkage) == 0x24 ? 1 : -1];

// FLIGHT.DLL, module 44. Types from src/modules/FLIGHT/module/flight_file.h.
typedef struct FlightFile FlightFile;

#define VARIABLE_RECORD 3 // The location is an offset in the record.
#define VARIABLE_FLAG_INT 11 // The conversion is the mask.
#define VARIABLE_INT_ARRAY 19 // The conversion is the number of elements.

typedef struct FlightVariable {
    const char* name;
    unsigned location;
    int storage;
    int format;
    unsigned conversion;
    int source; // Set by loadVariables.
} FlightVariable;
typedef char CheckFlightVariable[sizeof(FlightVariable) == 0x18 ? 1 : -1];

typedef struct FlightLinkage {
    FS6LINK header;
    void* unknown18[11];
    int (*loadVariables)(const char* section, FlightVariable* variables, void* record, const FlightFile* file); // +0x44
    int (*saveVariables)(const char* section, FlightVariable* variables, void* record, const FlightFile* file); // +0x48
} FlightLinkage;
typedef char CheckFlightLinkage[sizeof(FlightLinkage) == 0x4c ? 1 : -1];

// WINDOW.DLL, module 10.
typedef struct WindowLinkage {
    FS6LINK header;
    void* unknown18[26];
    int (*createAppWindow)(AWIND** window, char* title, int type); // +0x80, retail target 0x20ad1330
    int (*destroyAppWindow)(AWIND** window); // +0x84, retail target 0x20ad1530
} WindowLinkage;
typedef char CheckWindowLinkage[sizeof(WindowLinkage) == 0x88 ? 1 : -1];

#endif
