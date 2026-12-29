#ifndef FE_LIBRARY_H
#define FE_LIBRARY_H

#include "module/dialogs.h"
#include "module/functions.h"

#ifdef __cplusplus
extern "C" {
#endif

// Scenery library: the dialogs that edit the world files (*.VIS) and their file
// format. The dialog resources are in English/World.DLL. Names are
// reconstructions; the dialog texts give their meaning.

// State of the host's record arrays, see COMBATFS.EXE table_create_entry.
typedef struct RecordTable {
    int count;
    int capacity;
    int growth;
    unsigned recordSize;
    int iterationDepth;
    int hasPendingRemovals;
    void* records;
} RecordTable;
typedef char CheckRecordTable[sizeof(RecordTable) == 0x1c ? 1 : -1];

// Head of a world file. The offsets count from the start of the file.
typedef struct WorldFileHeader {
    unsigned short fileSize; // +0x00
    unsigned short unknown02;
    unsigned short titleOffset; // +0x04
    unsigned short descriptionOffset; // +0x06
    unsigned short worldSetOffset; // +0x08, zero terminated list of world set numbers
    unsigned short areaOffset; // +0x0a
    unsigned short boosterOffset; // +0x0c
    unsigned short unknown0e; // +0x0e, offset of the list with records of 0x100 bytes
    // Another 16 bytes on disk are discarded on read and zeroed on write.
} WorldFileHeader;
typedef char CheckWorldFileHeader[sizeof(WorldFileHeader) == 0x10 ? 1 : -1];

// Scenery area of a world file.
typedef struct LibraryArea {
    int layer;
    unsigned char type; // +0x04
    unsigned char flags; // +0x05, LibraryAreaFlag
    char path[260]; // +0x06
    char title[256]; // +0x10a
} LibraryArea;
typedef char CheckLibraryArea[offsetof(LibraryArea, title) == 0x10a && sizeof(LibraryArea) == 0x20c ? 1 : -1];

// Performance booster of a world file: scenery of a CD-ROM cached on the hard disk.
typedef struct LibraryBooster {
    char title[256];
    char description[256]; // +0x100
    unsigned char unknown200; // +0x200
    unsigned short cacheSize; // +0x202, kilobytes
    unsigned short recommendedSize; // +0x204, kilobytes
    unsigned char flushPolicy; // +0x206
    unsigned char active; // +0x207
    char sourcePath[260]; // +0x208
    char cachePath[260]; // +0x30c
} LibraryBooster;
typedef char CheckLibraryBooster[offsetof(LibraryBooster, cacheSize) == 0x202 &&
    offsetof(LibraryBooster, sourcePath) == 0x208 && sizeof(LibraryBooster) == 0x410 ? 1 : -1];

typedef struct AreaRow { DialogEdit path, title; DialogValue type, active, required; } AreaRow;

// world_file.c
int LoadLibraryStrings(void); // 0x2073a410
int ReadWorldFileHeader(AFILE* file, WorldFileHeader** header); // 0x2073a4c0
int ReadWorldTitle(AFILE* file, const WorldFileHeader* header, char* title); // 0x2073a7f0
int ReadWorldDescription(AFILE* file, const WorldFileHeader* header, char* description); // 0x2073a8b0
int ReadWorldFile(AFILE* file); // 0x2073b710
int WriteWorldFile(AFILE* file); // 0x2073b810
int ReadBoosterInformation(char* cachePath, char* title, char* description, unsigned short* recommendedSize); // 0x2073ba90
int FreeWorldFileData(void); // 0x2073bed0, always returns -1
int MoveLibraryRecord(unsigned from, unsigned to, void* records, unsigned size); // 0x2073bf10
int IsDuplicateAreaPath(char* path, unsigned count, AreaRow* rows, unsigned skip); // 0x2073bf90
int AreaPathExists(char* path); // 0x2073c1c0
int BoosterInformationExists(char* path); // 0x2073c480
int SceneryDirectoryExists(char* path); // 0x2073c4c0
int TextureDirectoryExists(char* path); // 0x2073c500
int IsSceneryDirectory(char* path); // 0x2073c7d0
int IsBglPath(char* path); // 0x2073c8f0
int IsLibraryDriveValid(const char* path); // 0x2073c930
void InitializeLibrary(void); // 0x2073c950
void ReleaseLibrary(void); // 0x2073c960

extern RecordTable* g_areaTable; // 0x20743360
extern RecordTable* g_boosterTable; // 0x20743364
extern char g_worldTitle[256]; // 0x20745f20
extern char g_worldDescription[256]; // 0x20745e20

// dialogs
extern unsigned g_searchAreaCount; // 0x207442f8
extern void* g_searchAreaRows; // 0x20744510
extern RecordTable g_searchDrives; // 0x20744518
extern FoundFile* g_searchFiles; // 0x20744850
extern unsigned g_searchFileCount; // 0x20744854
extern unsigned g_searchIndex; // 0x20744858
extern int g_duplicateArea; // 0x2074485c
int InsertAreaRow(void* row, unsigned layer, void** rows, unsigned* count); // 0x207380d0
int AddSearchResult(void* dialog); // 0x20738400
int AddSearchDirectory(void* dialog); // 0x20738500
int SearchDrive(void* dialog); // 0x20738640
int NextSearchFile(void* dialog); // 0x207387e0
int NextSearchDirectory(void* dialog); // 0x20738850
int AreaSearchHelp(void); // 0x20738bc0
int BuildSearchDriveList(void); // 0x20738380
int ShowEditAreaDialog(char* world, unsigned count, void* rows, int* result, void* row, unsigned layer, unsigned* newLayer); // 0x20739e20
int FinishAreaEdit(void); // 0x2073a0e0
int ShowAddAreaDialog(char* world, unsigned count, void* rows, int* result, void* row, unsigned* layer); // 0x2073a110
int ShowAreaDialog(int* result); // 0x20737890, resource 0x13080001
int ShowBoosterDialog(int* result); // 0x20738be0, resource 0x13080006
typedef struct BoosterRow { DialogEdit cachePath, sourcePath, title, description; DialogValue option; int sizeError; unsigned size; int unknown60[3]; char *minimum, *maximum; unsigned short recommended; DialogValue flushPolicy; } BoosterRow;
typedef struct BoosterDialog { int result; int (*initialize)(void*); int (*add)(struct BoosterDialog*); int (*edit)(struct BoosterDialog*); int (*remove)(struct BoosterDialog*); int (*flush)(struct BoosterDialog*); int (*help)(void); char* world; int count, selected; BoosterRow* rows; } BoosterDialog;
enum BoosterAction { BOOSTER_ADD = 0x1234, BOOSTER_EDIT = 0x1235 };
int IsDuplicateBoosterSource(char* path, int action, BoosterDialog* dialog); // 0x20739360
int IsDuplicateBoosterCache(char* path, int action, BoosterDialog* dialog); // 0x207393d0
int ShowEditBoosterDialog(char* world, BoosterRow* row, int* result, BoosterDialog* parent); // 0x20739440
int BoosterHelp(void); // 0x207399f0
int ShowAddBoosterDialog(char* world, BoosterRow* row, int* result, BoosterDialog* parent); // 0x20739a10
int ShowLayerDialog(char* world, AreaRow* rows, int count); // 0x207375a0, resource 0x13080005
int AcceptLibraryDialog(void* dialog); // 0x20736cb0, returns 0

#ifdef __cplusplus
}
#endif

#endif
