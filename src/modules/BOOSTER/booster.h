#ifndef BOOSTER_BOOSTER_H
#define BOOSTER_BOOSTER_H

#include "module/imports.h"
#include "priority_queue.h"

// Performance booster: scenery of a CD-ROM whose files are copied to a cache on the
// hard disk while the aircraft is near them. FE.DLL owns the entries.
#pragma pack(push, 1)
struct BoosterEntry {
    BOUNDBOX bounds;
    unsigned short started; // +0x10
    char cachePath[260]; // +0x12, also the path of the scenery area
    char sourcePath[260]; // +0x116
    unsigned char flushPolicy; // +0x21a
    unsigned char active; // +0x21b
    unsigned short cacheSize; // +0x21c, kilobytes
    unsigned char disabled; // +0x21e
    unsigned char failed; // +0x21f, set when the user cancels copying
};
typedef char CheckBoosterEntry[sizeof(BoosterEntry) == 0x220 ? 1 : -1];

enum FlushPolicy {
    FLUSH_AT_EXIT = 0, // Also flushed on stop. Only this policy checks space on each update.
    FLUSH_AT_STOP = 1
};

// File BSTINFO in the cache directory: this header, then records up to a type of 0.
struct BoosterInfo {
    BOUNDBOX bounds;
    unsigned short titleOffset; // +0x10, FE shows the title
    unsigned short unknown12;
    unsigned short recordOffset; // +0x14
    unsigned short stepSize; // +0x16, half kilobytes of cache for each step of the copy radius
};
typedef char CheckBoosterInfo[sizeof(BoosterInfo) == 0x18 ? 1 : -1];

enum InfoRecordType {
    RECORD_TEXTURE_LIST = 1, // Numbers of files in FILES
    RECORD_TEXTURE_GRID = 2, // Rows and columns of files in GRID
    RECORD_ALTITUDE_LIMITS = 3, // For all records that follow
    RECORD_SCENERY_GRID = 4, // As 2, with a BGL file for each texture
    RECORD_SCENERY_LIST = 5 // As 1, with a BGL file for each texture
};

struct InfoRecord {
    unsigned char type;
    unsigned short size; // +0x01, with this header
};

struct AltitudeRecord : InfoRecord {
    long minimum; // +0x03
    long maximum; // +0x07
};

// Latitude in 24 bits (2 meters), longitude in the upper 24 bits of 32
struct Latitude24 {
    unsigned short low;
    signed char high;
};
struct Longitude24 {
    unsigned short low;
    unsigned char high;
};

struct AreaRecord : InfoRecord {
    Latitude24 north; // +0x03
    Latitude24 south; // +0x06
    Longitude24 east; // +0x09
    Longitude24 west; // +0x0c
    unsigned short radius; // +0x0f, 256 meters
    unsigned short region; // +0x11, first number of the file names
};

struct ListRecord : AreaRecord {
    unsigned short files[1]; // +0x13, up to the size of the record; 12 bits number, FILE_IS_CACHED
};

struct GridRecord : AreaRecord {
    unsigned short columns; // +0x13
    short rows; // +0x15
    unsigned char tiles[1]; // +0x17, 4 bits for each tile: exists, is cached
};
#pragma pack(pop)
typedef char CheckListRecord[offsetof(ListRecord, files) == 0x13 ? 1 : -1];
typedef char CheckGridRecord[offsetof(GridRecord, tiles) == 0x17 ? 1 : -1];

#define FILE_NUMBER 0x0fff
#define FILE_IS_CACHED 0x2000

// Kind of a file in the upper 4 bits of g_region
enum FileKind {
    KIND_TEXTURE = 0, // .TXR
    KIND_SCENERY = 0x1000, // .BGL, registered with FE
    KIND_PALETTE = 0x2000, // .PAL
    KIND_HAZE = 0x3000 // .HAZ
};

// Active boosters, a ring
struct Booster {
    BoosterEntry* entry;
    unsigned area; // +0x04, scenery area of FE
    BoosterInfo* info; // +0x08
    unsigned radiusStep; // +0x0c
    unsigned cachedBytes; // +0x10
    UINT64 freeBytes; // +0x14
    unsigned char reduction; // +0x1c, steps by which a full cache reduces the radius
    unsigned char fullTime; // +0x1d, updates since the cache is full, 0 if it is not
    Booster* next; // +0x20
};
typedef char CheckBooster[offsetof(Booster, freeBytes) == 0x14 && sizeof(Booster) == 0x24 ? 1 : -1];

// A file or, for lists, all files of a record that the copy thread has to fetch
#pragma pack(push, 4)
struct CopyRequest {
    Booster* booster; // 0 if the booster has been stopped
    InfoRecord* record; // +0x04
    double distance; // +0x08, square of the distance to the aircraft
    unsigned short number; // +0x10

    int operator<(const CopyRequest& other) const {
        return distance < other.distance;
    }
};
#pragma pack(pop)
typedef char CheckCopyRequest[offsetof(CopyRequest, distance) == 8 && sizeof(CopyRequest) == 0x14 ? 1 : -1];

typedef void (*FileHandler)(char* path, FILETYPE type);

#define WM_COPY_FILES 0x401

// State of the module. The functions work on the current booster, record and file.
extern char g_textureFolder[260]; // 0x206c4120
extern FINDDATA g_foundFile; // 0x206c4228
extern char g_programTitle[32]; // 0x206c4338
extern HANDLE g_copyThread; // 0x206c4358
extern DWORD g_copyThreadId; // 0x206c435c
extern HANDLE g_copiesDone; // 0x206c4360, event
extern char g_cachePath[260]; // 0x206c4368
extern CRITICAL_SECTION g_queueLock; // 0x206c4470
extern int g_isSceneryFile; // 0x206c4488
extern char g_sourcePath[260]; // 0x206c4490
extern HANDLE g_boosterLock; // 0x206c4594, mutex
extern char g_sceneryFolder[260]; // 0x206c4598
extern char g_copyErrorText[256]; // 0x206c46a0
extern char g_fileName[256]; // 0x206c47a0
extern Booster* g_booster; // 0x206c48a0, current
extern Booster* g_boosters; // 0x206c48a4, rotating cursor in the ring
extern void* g_fileSearch; // 0x206c48a8
extern long g_south; // 0x206c48ac, area of the current record or tile
extern long g_north; // 0x206c48b0
extern unsigned g_west; // 0x206c48b4
extern unsigned g_east; // 0x206c48b8
extern long g_minimumAltitude; // 0x206c48bc
extern long g_maximumAltitude; // 0x206c48c0
extern unsigned g_radius; // 0x206c48c4, meters
extern unsigned short g_fileNumber; // 0x206c48c8
extern unsigned short g_region; // 0x206c48cc, with FileKind
extern unsigned short g_isGrid; // 0x206c48d0
extern double g_distance; // 0x206c48d8, squared distance, also written on some misses
extern PriorityQueue<CopyRequest>* g_copyQueue; // 0x206c48e4
extern InfoRecord* g_record; // 0x206c48e8
extern unsigned long g_infoSize; // 0x206c48ec, bytes read from BSTINFO
extern int g_filesAdded; // 0x206c48f4, scenery files that the simulator does not know yet
extern unsigned g_nextReload; // 0x206c48f8, frame count

void ModuleInit(); // 0x206c1020
void ModuleDeinit(); // 0x206c1220
void StartBooster(BoosterEntry* entry, unsigned area); // 0x206c1360
void StopBooster(BoosterEntry* entry); // 0x206c1540
void ReadFreeSpace(); // 0x206c1930
void UpdateBooster(); // 0x206c1970
void FlushCache(); // 0x206c1aa0
void DeleteCachedFile(char* path, FILETYPE type); // 0x206c1ad0
void AddFileSize(char* path, FILETYPE type); // 0x206c1ba0
void ForEachCachedFile(FILETYPE type, FileHandler handler); // 0x206c1cc0
void UpdateList(); // 0x206c1d40
int RemoveSceneryPair(); // 0x206c1e70
void QueueCopy(); // 0x206c1ea0
void CopyFiles(CopyRequest* request); // 0x206c1f70
DWORD WINAPI CopyThread(void* parameter); // 0x206c2350
void UpdateGrid(); // 0x206c24f0
void UpdateTile(); // 0x206c2650
void ScaleRadius(); // 0x206c2760
int FetchFile(); // 0x206c27b0
DWORD CachedFileSize(); // 0x206c2800
int RemoveFile(); // 0x206c2850, always 0
int CacheFileExists(); // 0x206c28d0
int CopyFileToCache(); // 0x206c28f0
void MakeCachePath(); // 0x206c2a70
void MakeSourcePath(); // 0x206c2ae0
char* FileFolder(); // 0x206c2b60
const char* FileExtension(); // 0x206c2b80
int IsInRange(); // 0x206c2bd0

#endif
