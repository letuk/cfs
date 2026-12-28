#ifndef MAIN_SERVICES_H
#define MAIN_SERVICES_H

#include <fs6/fs6link.h>
#include <fs6/global.h>
#include <fs6/app_window.h>

// Callback tables of the modules in MAIN's import table. Offsets come from the
// retail call sites, argument counts from the stack cleanup of the retail
// targets named in the comments. The member names are reconstructions from the
// callers and from the code of the targets.
typedef void (*EventHandler)(unsigned value, unsigned data);

// CHAIN.DLL, module 4.
typedef struct EventLinkage {
    FS6LINK header;
    int (*add)(unsigned event, EventHandler handler); // +0x18, retail target 0x206d1070
    int (*remove)(unsigned event, EventHandler handler); // +0x1c, retail target 0x206d11e0
    void (*post)(unsigned event, unsigned value, unsigned data); // +0x20, retail target 0x206d12e0
} EventLinkage;
typedef char CheckEventLinkage[sizeof(EventLinkage) == 0x24 ? 1 : -1];

// DEMO.DLL, module 7.
typedef struct DemoLinkage {
    FS6LINK header;
    int (*playFrame)(void); // +0x18, plays the next frame of a recorded demo, retail target 0x20712537
    void* unknown1c[7];
    int (*listDemos)(int* count, void** demos); // +0x38, lists the demos, retail target 0x20714940
} DemoLinkage;
typedef char CheckDemoLinkage[sizeof(DemoLinkage) == 0x3c ? 1 : -1];

// SLEW.DLL, module 9.
typedef struct SlewLinkage {
    FS6LINK header;
    int (*update)(void); // +0x18, moves the aircraft in slew mode, retail target 0x20a71020
} SlewLinkage;
typedef char CheckSlewLinkage[sizeof(SlewLinkage) == 0x1c ? 1 : -1];

// WINDOW.DLL, module 10.
typedef struct WindowLinkage {
    FS6LINK header;
    int (*closeViews)(void); // +0x18, closes all view windows, retail target 0x20ad1150
    int (*update)(void); // +0x1c, draws the visible windows, retail target 0x20ad1160
    int (*setViewDirection)(VIEWBLOCK* view, int direction); // +0x20, retail target 0x20ad6727
    void* unknown24[6];
    int (*closeView)(AWIND* window, int force); // +0x3c, force also closes the last view, retail target 0x20ad2d30
    void* unknown40;
    int (*activateView)(AWIND* window); // +0x44, makes a view the active one, retail target 0x20ad2ec0
    int (*showInstrumentPanel)(AWIND* window, int redraw); // +0x48, forward view with the instrument panel, retail target 0x20ad2fb0
    int (*showHud)(AWIND* window, int redraw); // +0x4c, forward view with the head-up display, retail target 0x20ad3030
    int (*showForwardMaximized)(AWIND* window, int redraw); // +0x50, forward view without a panel, retail target 0x20ad30a0
    void* unknown54;
    int (*restoreWindow)(AWIND* window, int force); // +0x58, clears the maximized flag, retail target 0x20ad2f70
    int (*toggleMaximized)(AWIND* window, int redraw); // +0x5c, toggles the maximized flag, retail target 0x20ad3110
    int (*setViewMode)(AWIND* window, int viewMode); // +0x60, retail target 0x20ad3360
    int (*setViewType)(AWIND* window, int viewType); // +0x64, retail target 0x20ad2f10
    void* unknown68[2];
    void (*showWindow)(AWIND* window); // +0x70, sets the visible flag, retail target 0x20ad12a0
    void (*hideWindow)(AWIND* window); // +0x74, clears the visible flag, retail target 0x20ad1280
    void (*setLowResolution)(AWIND* window); // +0x78, sets the low resolution flag, retail target 0x20ad34a0
    void (*clearLowResolution)(AWIND* window); // +0x7c, clears the low resolution flag, retail target 0x20ad34c0
    int (*createAppWindow)(AWIND** window, char* title, int type); // +0x80, creates a window, retail target 0x20ad1330
    int (*destroyAppWindow)(AWIND** window); // +0x84, frees a window, retail target 0x20ad1530
    int (*listWindows)(AWIND*** windows, int* count, int type); // +0x88, lists the windows of a type, retail target 0x20ad1610
    void* unknown8c[2];
    AWIND* (*findWindow)(unsigned id, int type); // +0x94, finds a window, retail target 0x20ad1840
    int (*setMapMode)(AWIND* window, int mapMode); // +0x98, retail target 0x20ad3480
} WindowLinkage;
typedef char CheckWindowLinkage[sizeof(WindowLinkage) == 0x9c ? 1 : -1];

// G2D.DLL, module 13.
typedef struct Graphics2DLinkage {
    FS6LINK header;
    int (*updatePalette)(void); // +0x18, applies pending palette changes, retail target 0x2077106b
    int (*pixel)(IMAGE* image, int x, int y); // +0x1c, retail target 0x207710f2
    void* unknown20[5];
    int (*line)(IMAGE* image, int x0, int y0, int x1, int y1); // +0x34, retail target 0x2077148b
    void* unknown38[12];
    int (*selectColorTable)(int shade); // +0x68, rebuilds the color table if the shade changed, retail target 0x20772338
    void* unknown6c[3];
    int (*getColorEntry)(int color, unsigned short* entry); // +0x78, translates a color code to a palette entry, retail target 0x20772406
    void* unknown7c[2];
    int (*setFog)(int mode); // +0x84, prepares fog for the current visibility, retail target 0x20817020
    void* unknown88[4];
    unsigned char* data98; // +0x98, color index translation table, retail target 0x2083095e
    void* unknown9c[9];
    unsigned char* (*lockTexture)(int texture, int, int); // +0xc0, returns the pixels, retail target 0x2081c700
    int (*unlockTexture)(int texture, int flags); // +0xc4, retail target 0x2081c780
} Graphics2DLinkage;
typedef char CheckGraphics2DLinkage[sizeof(Graphics2DLinkage) == 0xc8 ? 1 : -1];

// G3D.DLL, module 14.
typedef struct Graphics3DLinkage {
    FS6LINK header;
    void* unknown18;
    int (*runScenery)(const void* commands); // +0x1c, resets the interpreter and runs scenery commands, retail target 0x208927c0
    int (*drawScenery)(const void* commands); // +0x20, runs scenery commands at the viewer position, retail target 0x20891573
    void* unknown24[3];
    int (*queueObject)(const void* position, const void* drawing); // +0x30, adds an object to the sorted drawing list, retail target 0x20896980
    void* unknown34[2];
    void* (*getVertices)(void); // +0x3c, returns the vertex buffer, retail target 0x20893bad
    void* unknown40[4];
    int (*testCrash)(const LATLONALT* position, int radius); // +0x50, returns a value for GLOBAL::crash_flag, retail target 0x208ad940
} Graphics3DLinkage;
typedef char CheckGraphics3DLinkage[sizeof(Graphics3DLinkage) == 0x54 ? 1 : -1];

// PANELS.DLL, module 15.
typedef struct PanelLinkage {
    FS6LINK header;
    void* unknown18[2];
    int (*showPanel)(AWIND* window); // +0x20, shows a panel, retail target 0x20a32fc0
    int (*hidePanel)(AWIND* window); // +0x24, hides a panel, retail target 0x20a33040
    void* unknown28[4];
    int (*isAnyVisible)(void); // +0x38, tests for a visible docked panel, retail target 0x20a33320
    void* unknown3c[28];
    int (*getFlags)(void); // +0xac, retail target 0x20a31020
} PanelLinkage;
typedef char CheckPanelLinkage[sizeof(PanelLinkage) == 0xb0 ? 1 : -1];

// CONTROLS.DLL, module 16.
typedef struct ControlLinkage {
    FS6LINK header;
    void* unknown18[13];
    int (*loadKeyboard)(void); // +0x4c, loads the KEYBOARD_MAIN and KEYBOARD_SLEW assignments, retail target 0x206ee1a0
    int (*unloadKeyboard)(void); // +0x50, saves and frees the assignments, retail target 0x206ee480
} ControlLinkage;
typedef char CheckControlLinkage[sizeof(ControlLinkage) == 0x54 ? 1 : -1];

// NUMERIC.DLL, module 17.
typedef struct NumericLinkage {
    FS6LINK header;
    int (*formatValue)(const void* value, int format, char* text); // +0x18, retail target 0x20a23e00
    int (*parseValue)(const char* text, int format, void* value); // +0x1c, retail target 0x20a211f8
    void* unknown20;
    int (*parseValueInRange)(const char* text, int format, void* value, const void* limits); // +0x24, retail target 0x20a21215
} NumericLinkage;
typedef char CheckNumericLinkage[sizeof(NumericLinkage) == 0x28 ? 1 : -1];

// FE.DLL, module 18.
typedef struct FacilityLinkage {
    FS6LINK header;
    void* unknown18[2];
    int (*nextSceneryRecord)(unsigned short next, void** record, int* size); // +0x20, next 0 starts a search, retail target 0x207347c9
    int (*findComStation)(unsigned short frequency, const LATLONALT* position, void** record); // +0x24, retail target 0x207344c9
    int (*findNdbStation)(unsigned short frequency, unsigned char extension, const LATLONALT* position, void* record); // +0x28, retail target 0x20734250
    int (*findVorStation)(unsigned short frequency, const LATLONALT* position, void* record); // +0x2c, retail target 0x20734a3e
    int (*getMagneticVariation)(const LATLONALT* position); // +0x30, retail target 0x20735269
    void* unknown34[9];
    void (*setSearchBounds)(const LATLONALT* position, int radius, BOUNDBOX* bounds); // +0x58, retail target 0x20733397
    void* unknown5c[2];
    short (*latitudeToCell)(const long* latitude, unsigned short bits); // +0x64, retail target 0x2073324a
    void (*cellToLatitude)(short index, unsigned short bits, SIF48* latitude); // +0x68, retail target 0x207332b6
    unsigned short (*longitudeToCell)(const unsigned long* longitude, unsigned short bits); // +0x6c, retail target 0x20733348
    void (*cellToLongitude)(unsigned short index, unsigned short bits, ANGL48* longitude); // +0x70, retail target 0x20733369
    void* unknown74[2];
    int (*showSceneryLibrary)(void); // +0x7c, retail target 0x20736b20
} FacilityLinkage;
typedef char CheckFacilityLinkage[sizeof(FacilityLinkage) == 0x80 ? 1 : -1];

typedef struct DialogField DialogField;

// UTIL.DLL, module 20.
typedef struct UtilityLinkage {
    FS6LINK header;
    unsigned (*squareRoot64)(const __int64* square); // +0x18, retail target 0x20aa5a5b
    void* unknown1c[4];
    int (*sinCos)(unsigned short angle, short* sine, short* cosine); // +0x2c, 15 fraction bits, retail target 0x20aa5966
    void* unknown30[3];
    short (*angle)(int x, int y); // +0x3c, retail target 0x20aa5c6d
    void* unknown40;
    int (*metersToLongitude)(const void* meters, const SIF48* latitude, void* longitude); // +0x44, retail target 0x20aa5ce9
    int (*longitudeToMeters)(const void* longitude, const SIF48* latitude, void* meters); // +0x48, retail target 0x20aa5ddf
    void* unknown4c;
    int (*convertPosition24)(const void* source, LATLONALT* target); // +0x50, source has 24-bit coordinates, retail target 0x20aa6005
    void* unknown54[2];
    int (*random)(void); // +0x5c, returns 16 random bits, retail target 0x20aa6295
    int (*random32)(void); // +0x60, returns 32 random bits, retail target 0x20aa62bc
    int (*addPositions)(LATLONALT* sum, const LATLONALT* a, const LATLONALT* b); // +0x64, retail target 0x20aa62d4
    int (*subtractPositions)(LATLONALT* difference, const LATLONALT* a, const LATLONALT* b); // +0x68, retail target 0x20aa6329
    int (*copyPosition)(LATLONALT* target, const LATLONALT* source); // +0x6c, retail target 0x20aa637e
    int (*equalPositions)(const LATLONALT* a, const LATLONALT* b); // +0x70, retail target 0x20aa6398
    int (*shiftRight48)(void* target, const void* source, int bits); // +0x74, retail target 0x20aa63f5
    void (*transferFields)(const void* source, const struct FieldTransfer* fields, int count); // +0x78, retail target 0x20aa36b0
    int (*readDialogFields)(DialogField* fields, int count, void* dialog, int checkOnly); // +0x7c, dialog to variables, retail target 0x20aa2956
    int (*writeDialogFields)(DialogField* fields, int count, void* dialog); // +0x80, variables to dialog, retail target 0x20aa2fa4
    void* unknown84[4];
    int (*message)(int buttons, int icon, const char*, const char*, const char*, const char*, const char*, const char*); // +0x94, up to six texts or string IDs, retail target 0x20aa37c0
} UtilityLinkage;
typedef char CheckUtilityLinkage[sizeof(UtilityLinkage) == 0x98 ? 1 : -1];

// ACONTAIN.DLL, module 23.
typedef struct AircraftLinkage {
    FS6LINK header;
    void* unknown18[2];
    int (*listAircraft)(unsigned* count, void* titles, int, int); // +0x20, titles receives an allocated array, retail target 0x20602000
    void* unknown24[2];
    int (*loadAircraft)(const void* title); // +0x2c, retail target 0x20601980
    int (*unloadAircraft)(void); // +0x30, retail target 0x20601c20
    int (*getName)(AIRCRAFT_CONTAINER* container, int kind, char* name, unsigned size); // +0x34, retail target 0x20601c80
    void* unknown38[4];
    int (*getDescription)(char* text, const void* title, int size); // +0x48, see GetAircraftDescription, retail target 0x20602450
} AircraftLinkage;
typedef char CheckAircraftLinkage[sizeof(AircraftLinkage) == 0x4c ? 1 : -1];

// LANDME.DLL, module 26.
typedef struct LandMeLinkage {
    FS6LINK header;
    int (*update)(void); // +0x18, flies the automatic landing, retail target 0x20921080
} LandMeLinkage;
typedef char CheckLandMeLinkage[sizeof(LandMeLinkage) == 0x1c ? 1 : -1];

// WEATHERM.DLL, module 27.
typedef struct WeatherLinkage {
    FS6LINK header;
    void* unknown18;
    int (*update)(void); // +0x1c, updates the weather at the aircraft, retail target 0x20ac110e
    int (*createWeather)(void); // +0x20, creates clouds and winds if GLOBAL asks for it, retail target 0x20ac201b
} WeatherLinkage;
typedef char CheckWeatherLinkage[sizeof(WeatherLinkage) == 0x24 ? 1 : -1];

// MULTIPLAYER.DLL, module 35.
typedef struct MultiplayerLinkage {
    FS6LINK header;
    int (*showConnection)(int mode, int page); // +0x18, retail target 0x20a04bd0
    void* unknown1c[7];
    unsigned char (*getStatus)(void); // +0x38, status bits, retail target 0x20a11300
    void* unknown3c[10];
    int (*getDmeSpeed)(int* speed); // +0x64, retail target 0x20a11390
    int (*getDmeDistance)(int* distance); // +0x68, retail target 0x20a113d0
} MultiplayerLinkage;
typedef char CheckMultiplayerLinkage[sizeof(MultiplayerLinkage) == 0x6c ? 1 : -1];

// Option word copied into DLG_SETTINGS::bAllowRealismChanges by the settings dialog.
typedef struct SettingsDialogOptions {
    int allowRealismChanges;
} SettingsDialogOptions;

// Mission display switches behind the TOGGLE_* control events. The menu entries
// that MAIN checks from them give the meaning of each word.
typedef struct CombatDisplayOptions {
    int radar; // +0x00
    int enemyIndicator; // +0x04
    int aircraftLabels; // +0x08
    int unknown0c;
    int damageText; // +0x10
    int unknown14;
    int radio; // +0x18
} CombatDisplayOptions;

// AI_PLAYR.DLL, module 38.
typedef struct AiPlayerLinkage {
    FS6LINK header;
    void* unknown18;
    int (*showOpeningScreen)(int mode); // +0x1c, retail target 0x206360d0
    int (*showGoToDialog)(int mode); // +0x20, retail target 0x206352a0
    void* unknown24;
    int (*startMission)(const char* file, int gameMode, int); // +0x28, starts a mission, retail target 0x20645000
    void* unknown2c[8];
    int (*showAircraftDialog)(void); // +0x4c, retail target 0x20634340
    void* unknown50;
    int (*showTimeAndWeatherDialog)(void); // +0x54, retail target 0x20638020
    int (*showSettingsDialog)(SettingsDialogOptions* options); // +0x58, retail target 0x20637830
    CombatDisplayOptions* (*getDisplayOptions)(void); // +0x5c, retail target 0x20644730
    void* unknown60[45];
    int (*getGameMode)(void); // +0x114, retail target 0x206446d0
} AiPlayerLinkage;
typedef char CheckAiPlayerLinkage[sizeof(AiPlayerLinkage) == 0x118 ? 1 : -1];

// SOUND.DLL, module 39.
typedef struct SoundLinkage {
    FS6LINK header;
    int (*initialize)(void); // +0x18, retail target 0x20a81af0
    int (*shutdown)(void); // +0x1c, retail target 0x20a81ef0
    int (*update)(void); // +0x20, retail target 0x20a81fe0
    void* unknown24[8];
    int (*control)(int sound, const void* data); // +0x44, retail target 0x20a83f10
} SoundLinkage;
typedef char CheckSoundLinkage[sizeof(SoundLinkage) == 0x48 ? 1 : -1];

// FLIGHT.DLL, module 44.
typedef struct FlightLinkage {
    FS6LINK header;
    void* unknown18[4];
    int (*selectFlight)(char* path, const char* current); // +0x28, selects a flight file, retail target 0x20751f70
    int (*saveTemporaryFlight)(void); // +0x2c, saves the flight called Temporary Flight, retail target 0x20759160
    int (*deleteTemporaryFlight)(void); // +0x30, retail target 0x207591e0
    void* unknown34;
    int (*reloadFlight)(void); // +0x38, loads the current flight again, retail target 0x207584f0
    void* unknown3c;
    int (*saveFlight)(const char* title, const char* description); // +0x40, saves the flight, retail target 0x20758650
    int (*loadVariables)(const char* section, const void* table, int, unsigned file); // +0x44, retail target 0x20758840
    int (*saveVariables)(const char* section, const void* table, int, unsigned file); // +0x48, retail target 0x20758960
} FlightLinkage;
typedef char CheckFlightLinkage[sizeof(FlightLinkage) == 0x4c ? 1 : -1];

#endif
