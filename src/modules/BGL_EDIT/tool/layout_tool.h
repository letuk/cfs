#ifndef BGL_EDIT_LAYOUT_TOOL_H
#define BGL_EDIT_LAYOUT_TOOL_H

#include "module/imports.h"
#include "scenery/scenery_commands.h"

// Shared types, variables and functions of the layout tool. Names and meanings are
// reconstructions.

#define NO_OBJECT 0xffffffffu

// Object of a scenery library that can be placed.
typedef struct LibraryObject {
    char name[0x30];
    GUID id; // +0x30
    unsigned scale; // +0x40
    unsigned radius; // +0x44
    int category; // +0x48
} LibraryObject;
typedef char CheckLibraryObject[sizeof(LibraryObject) == 0x4c ? 1 : -1];

// Kind of the object that is being placed, also in PlacedObject::kind.
typedef enum ObjectKind {
    OBJECT_NONE = 0, // In PlacedObject: object of a library
    OBJECT_LIBRARY = 1,
    OBJECT_RUNWAY = 2,
    OBJECT_BUILDING = 3
} ObjectKind;

// Object found in the scenery file.
typedef struct PlacedObject {
    char text[0x50];
    union {
        GUID id;
        unsigned parameters[17]; // Runway or building
    } data; // +0x50
    unsigned scale; // +0x94
    unsigned short radius; // +0x98
    unsigned short unused9a;
    int kind; // +0x9c, ObjectKind
    int density; // +0xa0
    unsigned bandsOffset; // +0xa4, first latitude band
    unsigned bandOffset; // +0xa8, latitude band of the object
    unsigned recordOffset; // +0xac
    LATLONALT position; // +0xb0
    unsigned heading; // +0xc8
} PlacedObject;
typedef char CheckPlacedObject[sizeof(PlacedObject) == 0xcc ? 1 : -1];

// Copies an ID in four steps like InlineIsEqualGUID compares it.
#define COPY_ID(to, from) \
    (((PLONG)&(to))[0] = ((PLONG)&(from))[0], ((PLONG)&(to))[1] = ((PLONG)&(from))[1], \
        ((PLONG)&(to))[2] = ((PLONG)&(from))[2], ((PLONG)&(to))[3] = ((PLONG)&(from))[3])

#define EQUAL_ID(first, second) \
    (((PLONG)&(first))[0] == ((PLONG)&(second))[0] && ((PLONG)&(first))[1] == ((PLONG)&(second))[1] && \
        ((PLONG)&(first))[2] == ((PLONG)&(second))[2] && ((PLONG)&(first))[3] == ((PLONG)&(second))[3])

// Position without the altitude
typedef struct GroundPosition {
    SIF48 lat;
    ANGL48 lon;
} GroundPosition;

// Categories of library objects, for g_categories
#define CATEGORY_ALL -1
#define CATEGORY_HIDDEN 2 // Never in the lists
#define CATEGORY_GENERIC_BUILDINGS 0x101
#define CATEGORY_ENGLISH_BUILDINGS 0x102
#define CATEGORY_FRENCH_BUILDINGS 0x103
#define CATEGORY_GERMAN_BUILDINGS 0x104
#define CATEGORY_OTHER_LANDMARKS 0x201
#define CATEGORY_BERLIN 0x202
#define CATEGORY_LONDON 0x203
#define CATEGORY_PARIS 0x204
#define CATEGORY_VEHICLES 0x301
#define CATEGORY_SHIPS_AND_TRAINS 0x401
#define CATEGORY_AIRCRAFT 0x501
#define CATEGORY_LIMIT 30

// layout_tool.c, initialized variables
extern unsigned g_selectedObject; // 0x206ab0c8, index in g_libraryObjects or NO_OBJECT
extern int g_runwayLength; // 0x206ab0cc
extern int g_runwayWidth; // 0x206ab0d0
extern int g_runwayType; // 0x206ab0d4
extern unsigned short g_buildingType; // 0x206ab0d8, zero-based roof selection
extern int g_buildingLength; // 0x206ab0dc
extern int g_buildingWidth; // 0x206ab0e0
extern int g_lowerHeight; // 0x206ab0e4
extern int g_middleHeight; // 0x206ab0e8
extern int g_topHeight; // 0x206ab0ec
extern int g_bottomWidthRepeat; // 0x206ab0f0
extern int g_bottomLengthRepeat; // 0x206ab0f4
extern int g_middleWidthRepeat; // 0x206ab0f8
extern int g_middleHeightRepeat; // 0x206ab0fc
extern int g_middleLengthRepeat; // 0x206ab100
extern int g_topWidthRepeat; // 0x206ab104
extern int g_topLengthRepeat; // 0x206ab108
extern int g_confirmAdd; // 0x206ab10c
extern int g_confirmDelete; // 0x206ab110
extern char g_configurationSection[]; // 0x206ab118, "LAYOUT_TOOL"

// layout_tool.c, variables without an initial value
extern int g_initialized; // 0x206ae340
extern int g_editing; // 0x206ae344
extern char g_groupFile[0x104]; // 0x206ae348
extern char g_sceneryFile[0x104]; // 0x206ae450
extern int g_density; // 0x206ae554, 0 to 4
extern GUID g_objectId; // 0x206ae558
extern int g_objectKind; // 0x206ae568, ObjectKind
extern int g_tripleSize; // 0x206ae56c
extern unsigned short g_bottomTexture; // 0x206ae570
extern unsigned short g_windowTexture; // 0x206ae574
extern unsigned short g_topTexture; // 0x206ae578
extern unsigned short g_roofTexture; // 0x206ae57c
extern int g_sceneryChanged; // 0x206ae580
extern int g_waitForMove; // 0x206ae584, the position has to change before the next one
extern int g_startWithLastFile; // 0x206ae588
extern int g_categories[30]; // 0x206ae590
extern HINSTANCE g_module; // 0x206ae608
extern HWND g_addDialog; // 0x206ae60c
extern HWND g_runwayDialog; // 0x206ae610
extern HWND g_buildingDialog; // 0x206ae614
extern HWND g_placedObjectsDialog; // 0x206ae618
extern HWND g_editObjectDialog; // 0x206ae61c
extern HWND g_groupDialog; // 0x206ae620
extern HWND g_optionsDialog; // 0x206ae624
extern int g_categoryCount; // 0x206ae628
extern HWND g_headingDialog; // 0x206ae62c, dialog whose heading field follows the aircraft
extern int g_editingHeading; // 0x206ae630
extern int g_headingChanged; // 0x206ae634
extern int g_editingPlacedObject; // 0x206ae638
extern int g_hasHeading; // 0x206ae658
extern AWIND* g_sideView; // 0x206ae65c
extern int g_savedSlewDigGen; // 0x206ae660
extern AWIND* g_topView; // 0x206ae664
extern PlacedObject* g_placedObjects; // 0x206ae668
extern AWIND* g_savedCurrentWindow; // 0x206ae66c
extern int g_savedSlewActive; // 0x206ae670
extern unsigned g_placedObjectCount; // 0x206ae674
extern AWIND* g_savedActiveWindow; // 0x206ae678
extern LibraryDrawing g_libraryDrawing; // 0x206ae680
extern int g_savedImageComplexity; // 0x206ae6c4
extern int g_savedDrawUserAircraft; // 0x206ae6c8
extern LibraryObject* g_libraryObjects; // 0x206ae6cc
extern unsigned char* g_scenery; // 0x206ae6d0, contents of the scenery file
extern unsigned g_libraryObjectCount; // 0x206ae6d4
extern ANGL48 g_lastLongitude; // 0x206ae6d8
extern SIF48 g_runwayAltitude; // 0x206ae6e0
extern SIF48 g_lastLatitude; // 0x206ae6e8

void ModuleInit(void); // 0x206a1020
void ModuleDeinit(void); // 0x206a1040
void InitLayoutTool(void); // 0x206a1060
void CloseLayoutTool(void); // 0x206a12d0
void Unused18(void); // 0x206a1300
void AddLayoutMenu(unsigned value, unsigned data); // 0x206a1310
void HandleLayoutCommand(unsigned value, unsigned data); // 0x206a1360
void DrawEditedObject(unsigned value, unsigned data); // 0x206a1380
void ShowPosition(unsigned value, unsigned data); // 0x206a1560
void StartEditing(void); // 0x206a1700
void StopEditing(void); // 0x206a1910
void LoadLibraryObjects(void); // 0x206a1a00
unsigned FindObjectByName(const char* name, GUID* id); // 0x206a1b70
unsigned FindObjectById(const GUID* id); // 0x206a1c10
void FreeLibraryObjects(void); // 0x206a1c70
// OPEN_READ closes the file and returns 1 on success. OPEN_READ_WRITE leaves it open.
AFILE* ReadSceneryFile(FILEMODE mode, unsigned long* size); // 0x206a1ca0
void StorePosition(SceneryPosition* position); // 0x206a1dc0
void StoreBuildingParameters(BuildingParameters* building); // 0x206a1e10
void AddObjectToScenery(int isRunway); // 0x206a1ef0
void WriteObjectRecord(RecordPart* part, int size, int isRunway); // 0x206a21a0
void ExtendSceneryBounds(void); // 0x206a2500

#endif
