#ifndef ACONTAIN_AIRCRAFT_H
#define ACONTAIN_AIRCRAFT_H

#include <windows.h>
#include <fs6/fs6link.h>
#include <fs6/global.h>

// Entries of an aircraft in its aircraft.cfg. The directories and files belong to
// the variation of the aircraft that the section [fltsim.<index>] describes.
typedef enum AircraftEntry {
    ENTRY_CONFIG = 0,
    ENTRY_TITLE = 1,
    ENTRY_FLIGHT_MODEL = 2, // .air file
    ENTRY_MODEL_DIRECTORY = 3,
    ENTRY_MODEL_CONFIG = 4,
    ENTRY_PANEL_DIRECTORY = 5,
    ENTRY_PANEL_CONFIG = 6,
    ENTRY_SOUND_DIRECTORY = 7,
    ENTRY_SOUND_CONFIG = 8,
    ENTRY_TEXTURE_DIRECTORY = 9,
    ENTRY_TEXTURE_CONFIG = 10,
    ENTRY_CHECKLISTS = 11,
    ENTRY_SECTION = 12, // Name of the section
    ENTRY_COUNT = 13
} AircraftEntry;

typedef enum ModelState {
    MODEL_NONE = 0,
    MODEL_NORMAL = 1,
    MODEL_CRASH = 2
} ModelState;

typedef enum PreviewAction {
    PREVIEW_OPEN = 1,
    PREVIEW_CLOSE = 2,
    PREVIEW_UPDATE = 3
} PreviewAction;

// Element of the list that ListAircraft allocates. UTIL.DLL fills records of
// the same layout for flights.
typedef struct AircraftInfo {
    char title[0x100];
    char description[0x400];
    char details[0x400]; // +0x500
    char flightModel[MAX_PATH]; // +0x900, .air file
    int unknowna04;
    unsigned category; // +0xa08
    int unknowna0c[8];
} AircraftInfo;
typedef char CheckAircraftInfo[offsetof(AircraftInfo, flightModel) == 0x900 &&
    offsetof(AircraftInfo, category) == 0xa08 && sizeof(AircraftInfo) == 0xa2c ? 1 : -1];

// Header in the .mdl file.
struct AIRCRAFT_VISUAL_MODEL_HDR {
    unsigned size; // 0x24
    void* drawing; // +0x04, scenery commands
    int unknown08;
    unsigned radius; // +0x0c
    void (*updateParameters)(AIRCRAFT_VISUAL_MODEL_PARAMS* parameters); // +0x10, may be missing
    int unknown14;
    unsigned parameterSize; // +0x18
    char id[4]; // +0x1c, FSIM, AAF5 or CBFS
    int unknown20;
};
typedef char CheckModelHeader[sizeof(AIRCRAFT_VISUAL_MODEL_HDR) == 0x24 ? 1 : -1];

#define MODEL_COLOR_COUNT 16

// Input of the model. The names of the unknown members are not needed here.
#pragma pack(push, 4)
struct AIRCRAFT_VISUAL_MODEL_PARAMS {
    unsigned size;
    LATLONALT position; // +0x04
    PBH32 direction; // +0x1c
    int unknown28[6];
    unsigned short colors[MODEL_COLOR_COUNT]; // +0x40
    unsigned short texture; // +0x60, GLOBAL::aircraft_texture
    char* textureDirectory; // +0x64
    unsigned options; // +0x68, GLOBAL::gen_model
};
#pragma pack(pop)
typedef char CheckModelParameters[offsetof(AIRCRAFT_VISUAL_MODEL_PARAMS, colors) == 0x40 &&
    offsetof(AIRCRAFT_VISUAL_MODEL_PARAMS, options) == 0x68 && sizeof(AIRCRAFT_VISUAL_MODEL_PARAMS) == 0x6c ? 1 : -1];

void ModuleInit(void); // 0x20601020
void ModuleDeinit(void); // 0x20601040

int OpenAircraft(AIRCRAFT_CONTAINER* aircraft, char* title); // 0x20601060
int CloseAircraft(AIRCRAFT_CONTAINER* aircraft); // 0x20601930
int LoadUserAircraft(char* title); // 0x20601980
int UnloadUserAircraft(void); // 0x20601c20
int GetAircraftEntry(AIRCRAFT_CONTAINER* aircraft, AircraftEntry entry, char* text, unsigned size); // 0x20601c80
int LoadModel(AIRCRAFT_CONTAINER* aircraft, ModelState state); // 0x20601d00
int UnloadModel(AIRCRAFT_CONTAINER* aircraft); // 0x20601f40
ModelState GetModelState(AIRCRAFT_CONTAINER* aircraft); // 0x20601fc0
void* GetModelDrawing(AIRCRAFT_CONTAINER* aircraft); // 0x20601fe0
int ListAircraft(unsigned* count, AircraftInfo** list, unsigned firstCategory, unsigned lastCategory); // 0x20602000
int ControlPreview(PreviewAction action, char* title, HWND dialog); // 0x20602450
int QueueAircraft(AIRCRAFT_CONTAINER* aircraft); // 0x20602f70
int DrawAircraft(AIRCRAFT_CONTAINER* aircraft); // 0x20602fa0
int CopyAircraft(AIRCRAFT_CONTAINER* source, AIRCRAFT_CONTAINER* target); // 0x20602fe0

#endif
