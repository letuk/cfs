#ifndef FE_DATABASE_H
#define FE_DATABASE_H

#include "module/functions.h"

// Shared state of the scenery database. Retail keeps it in one hand-written
// assembler data segment (0x207400f8 to 0x20741c00) with byte alignment. The
// definitions are in database_state.cpp. Names are reconstructions. The compiled
// name index code in index/ uses the same file list.

#ifdef __cplusplus
extern "C" {
#endif

typedef struct MapPoint {
    long latitude;
    unsigned long longitude;
} MapPoint;

#pragma pack(push, 1)

// First 0x76 bytes of a BGL file behind the world set number, plus the optional
// facility name index and the exclusion record. One entry per scenery file.
typedef struct SceneryFile {
    char name[256];
    BOUNDBOX bounds; // +0x100
    int vorSection; // +0x110, file offsets of the sections, 0 if absent
    unsigned short firstVorFrequency; // +0x114
    unsigned short lastVorFrequency; // +0x116
    int seedSections[8]; // +0x118, ground texture seeds of grid levels 8 to 15
    int objectSection; // +0x138
    int librarySection; // +0x13c
    int facilitySection; // +0x140
    int unknown144; // +0x144
    int comStationSection; // +0x148, variable-length COM records
    int ndbSection; // +0x14c
    int comSection; // +0x150
    unsigned __int64 firstLibraryId; // +0x154
    unsigned __int64 lastLibraryId; // +0x15c
    int recordSection; // +0x164, dynamic records such as markers and time zones
    int unknown168; // +0x168
    int variationSection; // +0x16c, magnetic variation
    int exclusionSection; // +0x170
    GUID id; // +0x174, this and the index are copied if the file has the 0x87654321 mark
    int unknown184[3]; // +0x184
    int nameIndex; // +0x190, 0 without a facility name index
    int unknown194[2]; // +0x194
    unsigned short exclusionFlags; // +0x19c
    BOUNDBOX exclusionBounds; // +0x19e
} SceneryFile;
typedef char CheckSceneryFile[offsetof(SceneryFile, objectSection) == 0x138 &&
    offsetof(SceneryFile, recordSection) == 0x164 && offsetof(SceneryFile, id) == 0x174 &&
    offsetof(SceneryFile, nameIndex) == 0x190 &&
    offsetof(SceneryFile, exclusionFlags) == 0x19c && sizeof(SceneryFile) == 0x1ae ? 1 : -1];

// Buffer for one record of a BGL section. The first byte is the record type.
// Type 20 redirects the reader to another offset of the section. Readers overlay
// their own packed record structures on the payload. The size covers the texture
// seeds for a full row of the grid (surface.h). Retail reserves only 200 bytes and
// lets them run on into g_areaFiles, which is idle at that time.
typedef struct SceneryRecord {
    unsigned char type;
    union {
        unsigned char data[3 + 45 * 7];
        int redirect;
        struct { short south; short north; int offset; } latitudeBand; // 9 bytes, cells of 512 units
    };
} SceneryRecord;
typedef char CheckSceneryRecord[sizeof(SceneryRecord) == 0x13f ? 1 : -1];

// Station position as UTIL.DLL +0x50 writes it: three 48-bit coordinates without
// the padding of LATLONALT, followed by the range of the station.
typedef struct StationPosition {
    unsigned short latitudeFraction;
    long latitude; // +0x02
    unsigned short longitudeFraction;
    unsigned long longitude; // +0x08
    unsigned short altitudeFraction;
    long altitude; // +0x0e
    unsigned short range; // +0x12, units of 0x800 meters
} StationPosition;
typedef char CheckStationPosition[offsetof(StationPosition, altitude) == 0x0e &&
    offsetof(StationPosition, range) == 0x12 && sizeof(StationPosition) == 0x14 ? 1 : -1];

// Object removed from other scenery files, 13 bytes in the file and in memory.
typedef struct ObjectExclusion {
    unsigned char type; // always 4
    MapPoint position;
    unsigned char flags; // 1: types 4 to 6, 2: types 7 to 9, 4: types 10 to 12
    unsigned char ids[3];
} ObjectExclusion;
typedef char CheckObjectExclusion[sizeof(ObjectExclusion) == 0xd ? 1 : -1];

#pragma pack(pop)

// One active area of the world file. Area 0 is the default scenery directory.
typedef struct SceneryArea {
    SceneryFile* files;
    unsigned filesSize; // bytes
    unsigned fileCount;
    char* path;
} SceneryArea;
typedef char CheckSceneryArea[sizeof(SceneryArea) == 0x10 ? 1 : -1];

// Horizontal distance and height above a station in meters.
typedef struct StationOffset {
    int distance;
    int height;
} StationOffset;

extern AFILE* g_databaseFile;
extern unsigned long g_bytesRead;
extern unsigned g_areaIndex;
extern unsigned g_fileIndex;
extern char* g_currentAreaPath;
extern unsigned g_scanArea;
extern unsigned g_scanFile;
extern int g_scanFileValid;
extern int g_scanInterrupted;
extern SceneryArea* g_areas;
extern unsigned g_areasSize;
extern unsigned g_areaCount;
extern SceneryFile* g_currentFile;
extern SceneryArea* g_currentArea;
extern unsigned short g_searchState;
extern StationOffset g_vorOffset;
extern StationOffset g_stationOffset;
extern char g_path[256];
extern char g_sceneryDirectory[256];
extern unsigned short g_scanState;
extern unsigned short g_scanCount;
extern int g_bandPosition;
extern int g_objectPosition;
extern int g_recordPosition;
extern int g_scanBandPosition;
extern const LATLONALT* g_searchPosition;
extern int g_sectionOffset;
extern int g_scanSectionOffset;
extern int g_recordOffset;
extern unsigned short g_gridBits;
extern int g_seedShift;
extern int g_gridColumns;
extern int g_gridRows;
extern struct GridCell* g_grid;
extern SceneryRecord g_record;
extern ObjectExclusion* g_exclusions;
extern unsigned short g_exclusionCount;
extern unsigned short g_loadAllWorldSets;
extern CRITICAL_SECTION g_databaseLock;
extern int g_indexedFileCount;
extern char g_textureDirectory[256];

#ifdef __cplusplus
}

// Position in the list of scenery files. The assembler code returns the entry in
// ESI and EDI and reports the end of the list in the carry flag.
bool NextSceneryFile(); // 0x20733412, advances g_areaIndex and g_fileIndex, sets g_currentArea and g_currentFile
bool SelectSceneryFile(); // 0x2073346a, sets g_currentArea and g_currentFile from the indices
void OpenSceneryFile(); // 0x20731e79, opens g_currentFile as g_databaseFile
void CloseDatabaseFile(); // 0x207312fb
void ReleaseGrid(); // 0x2073133a
void BeginSearch(); // 0x20731e17, applies pending database changes and restarts the file list
int FindAreaByPath(char* path); // 0x20733bf5, -1 if there is no such area
int ReadWorldByte(); // 0x20731879, next byte of g_worldFile
void SeekWorldFile(short position); // 0x2073183a

// Reads size bytes at *position into g_record and follows redirections. The result
// is the record type, 0 at the end of the section. Private register arguments:
// ECX size, ESI position.
unsigned char ReadSceneryRecord(int* position, int size); // 0x207321f5
unsigned char ReadLatitudeBand(); // 0x207322b4, 9 bytes at g_bandPosition
unsigned char ReadScanLatitudeBand(); // 0x207322c3, 9 bytes at g_scanBandPosition
bool SkipLatitudeBand(); // 0x20733caa, true and g_bandPosition += 9 if the band misses the scan bounds
bool FileInScanBounds(const SceneryFile* file); // 0x20732ed0, false if the file misses the scan bounds
bool BoundsIntersect(const BOUNDBOX* a, const BOUNDBOX* b); // 0x20732e42
bool PointInBounds(const BOUNDBOX* bounds, const MapPoint* point); // 0x20732f10
bool Point24InBounds(const BOUNDBOX* bounds, const void* point); // 0x20732f2e, point is a MapPoint24
bool Bounds24InScanBounds(const void* bounds); // 0x20732e6d, MapBounds24 against the far scan bounds
unsigned char GetObjectDistance(); // 0x207330f3, distance class of the object in g_record
int GetObjectSize(int* header); // 0x20732ddd, size of the object in g_record, header receives CX

// Distance dependent signal of a station for g_searchPosition, 0 if it is excluded
// or out of range, at most 0x7fff. A VOR has the double range and its offset goes
// to g_vorOffset, all others to g_stationOffset. exclusionFlag is passed in AX.
int GetStationSignal(const StationPosition* station, unsigned short exclusionFlag, bool vor); // 0x20732fa1
bool IsPointExcluded(unsigned short flag, const MapPoint* point); // 0x207354a7, facilities/exclusions.cpp
bool IsStationExcluded(unsigned short flag, const StationPosition* station); // 0x207354af, facilities/exclusions.cpp
bool IsObjectExcluded(unsigned char type); // 0x2073555b, BL, object in g_record
#endif

#endif
