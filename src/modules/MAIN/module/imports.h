#ifndef MAIN_IMPORTS_H
#define MAIN_IMPORTS_H

#include <fs6/fs6api.h>
#include "module/services.h"

#ifdef __cplusplus
extern "C" {
#endif

// Writable import table filled by the loader. Each record pairs a module ID
// with the address of that module's Linkage data. Module 2 supplies the shared
// simulator state. The member types select the table without casts at each use.
typedef struct MainImports {
    struct { int module; FS6API* link; } api;
    struct { int module; GLOBAL* state; } global;
    struct { int module; AircraftLinkage* link; } aircraft;
    ModuleImport advancedDrivers; // 21
    struct { int module; AiPlayerLinkage* link; } aiPlayer;
    ModuleImport analysis; // 29
    ModuleImport module24;
    ModuleImport sceneryEditor; // 41
    struct { int module; EventLinkage* link; } events;
    struct { int module; ControlLinkage* link; } controls;
    struct { int module; DemoLinkage* link; } demo;
    ModuleImport module6;
    ModuleImport facilityData; // 37
    struct { int module; FacilityLinkage* link; } facilities;
    struct { int module; FlightLinkage* link; } flight;
    struct { int module; Graphics2DLinkage* link; } graphics2d;
    struct { int module; Graphics3DLinkage* link; } graphics3d;
    struct { int module; LandMeLinkage* link; } landMe;
    struct { int module; MultiplayerLinkage* link; } multiplayer;
    struct { int module; NumericLinkage* link; } numeric;
    struct { int module; PanelLinkage* link; } panels;
    struct { int module; SlewLinkage* link; } slew;
    struct { int module; SoundLinkage* link; } sound;
    struct { int module; UtilityLinkage* link; } utilities;
    struct { int module; WeatherLinkage* link; } weather;
    struct { int module; WindowLinkage* link; } windows;
    ModuleImport end;
} MainImports;
typedef char CheckMainImports[offsetof(MainImports, events) == 0x40 &&
    offsetof(MainImports, graphics2d) == 0x78 &&
    offsetof(MainImports, numeric) == 0x98 &&
    offsetof(MainImports, utilities) == 0xb8 &&
    offsetof(MainImports, windows) == 0xc8 && sizeof(MainImports) == 0xd8 ? 1 : -1];

extern __declspec(dllexport) MainImports ImportTable;

#ifdef __cplusplus
}
#endif

#endif
