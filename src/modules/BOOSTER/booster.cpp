#include <limits.h>
#include "booster.h"

#define CHAIN_1_HZ 3
#define CHAIN_NOTIFICATION 0x14
#define NOTIFY_REFRESH_CACHE 0x28
#define NOTIFY_REFRESH_CACHE_33 0x33
#define NOTIFY_REFRESH_CACHE_35 0x35

#define IDS_PROGRAM_TITLE 3
#define IDS_SCENERY_FOLDER 0x9003
#define IDS_TEXTURE_FOLDER 0x9006
#define IDS_COPY_PROGRESS 0xf420
#define IDS_LOW_DISK_SPACE 0xf421
#define IDS_COPY_ERROR 0xf429

#define RELOAD_FILES_NOW 0x04
#define RELOAD_FILES_PERIODIC 0x08
#define RELOAD_INTERVAL 150
#define FREE_BYTES_TO_RESUME (512 * 1024)
#define FULL_INTERVAL 60
#define MAX_REDUCTION 5

// GLOBAL: BOOSTER 0x206c4058
static char infoName[] = "bstinfo";
// GLOBAL: BOOSTER 0x206c40b0
static char separator[] = "\\";
// GLOBAL: BOOSTER 0x206c4120
char g_textureFolder[MAX_PATH];
// GLOBAL: BOOSTER 0x206c4338
char g_programTitle[32];
// GLOBAL: BOOSTER 0x206c4358
HANDLE g_copyThread;
// GLOBAL: BOOSTER 0x206c435c
DWORD g_copyThreadId;
// GLOBAL: BOOSTER 0x206c4360
HANDLE g_copiesDone;
// GLOBAL: BOOSTER 0x206c4470
CRITICAL_SECTION g_queueLock;
// GLOBAL: BOOSTER 0x206c4594
HANDLE g_boosterLock;
// GLOBAL: BOOSTER 0x206c4598
char g_sceneryFolder[MAX_PATH];
// GLOBAL: BOOSTER 0x206c46a0
char g_copyErrorText[256];
// GLOBAL: BOOSTER 0x206c48a0
Booster* g_booster;
// GLOBAL: BOOSTER 0x206c48a4
Booster* g_boosters;
// GLOBAL: BOOSTER 0x206c48bc
long g_minimumAltitude;
// GLOBAL: BOOSTER 0x206c48c0
long g_maximumAltitude;
// GLOBAL: BOOSTER 0x206c48e4
PriorityQueue<CopyRequest>* g_copyQueue;
// GLOBAL: BOOSTER 0x206c48e8
InfoRecord* g_record;
// GLOBAL: BOOSTER 0x206c48ec
unsigned long g_infoSize;
// GLOBAL: BOOSTER 0x206c48f4
int g_filesAdded;
// GLOBAL: BOOSTER 0x206c48f8
unsigned g_nextReload;

static void OnSecond(unsigned value, unsigned data);
static void OnNotification(unsigned value, unsigned data);
static void ReadBoosterInfo();

// Original: BOOSTER.DLL 0x206c1020
// FUNCTION: BOOSTER 0x206c1020
void ModuleInit()
{
    ImportTable.events.link->add(CHAIN_1_HZ, OnSecond);
    ImportTable.events.link->add(CHAIN_NOTIFICATION, OnNotification);
    PriorityQueue<CopyRequest>* queue = new PriorityQueue<CopyRequest>(512, 128);
    g_copyQueue = queue;

    char folder[MAX_PATH];
    ImportTable.api.link->resource_string_get(IDS_SCENERY_FOLDER, folder, sizeof(folder));
    ImportTable.api.link->string_copy(g_sceneryFolder, separator);
    ImportTable.api.link->string_concatenate(g_sceneryFolder, folder);
    ImportTable.api.link->string_concatenate(g_sceneryFolder, separator);
    ImportTable.api.link->resource_string_get(IDS_TEXTURE_FOLDER, folder, sizeof(folder));
    ImportTable.api.link->string_copy(g_textureFolder, separator);
    ImportTable.api.link->string_concatenate(g_textureFolder, folder);
    ImportTable.api.link->string_concatenate(g_textureFolder, separator);

    InitializeCriticalSection(&g_queueLock);
    g_boosterLock = CreateMutex(NULL, FALSE, NULL);
    g_copiesDone = CreateEvent(NULL, FALSE, FALSE, NULL);
    g_copyThread = CreateThread(NULL, 0, CopyThread, NULL, 0, &g_copyThreadId);
    ImportTable.api.link->resource_string_get(IDS_COPY_ERROR, g_copyErrorText, sizeof(g_copyErrorText));
    ImportTable.api.link->resource_string_get(IDS_PROGRAM_TITLE, g_programTitle, sizeof(g_programTitle));
}

// Original: BOOSTER.DLL 0x206c1220
// FUNCTION: BOOSTER 0x206c1220
void ModuleDeinit()
{
    PostThreadMessage(g_copyThreadId, WM_QUIT, 0, 0);
    WaitForSingleObject(g_copyThread, INFINITE);
    CloseHandle(g_copyThread);
    CloseHandle(g_copiesDone);
    CloseHandle(g_boosterLock);
    DeleteCriticalSection(&g_queueLock);
    ImportTable.events.link->remove(CHAIN_1_HZ, OnSecond);
    ImportTable.events.link->remove(CHAIN_NOTIFICATION, OnNotification);
    delete g_copyQueue;

    if (g_boosters) {
        Booster* first = g_boosters;
        do {
            if (g_boosters->entry->flushPolicy == FLUSH_AT_EXIT) {
                g_booster = g_boosters;
                FlushCache();
            }
            ImportTable.api.link->memory_free((void**)&g_boosters->info);
            Booster* next = g_boosters->next;
            ImportTable.api.link->memory_free((void**)&g_boosters);
            g_boosters = next;
        } while (g_boosters != first);
    }
}

// Original: BOOSTER.DLL 0x206c1360
// FUNCTION: BOOSTER 0x206c1360
void StartBooster(BoosterEntry* entry, unsigned area)
{
    ImportTable.api.link->application_timer_disable();
    ProgressMessage* progress;
    ImportTable.utilities.link->showProgress(&progress, 0, (char*)IDS_COPY_PROGRESS, NULL, NULL, NULL, NULL, 0);
    WaitForSingleObject(g_boosterLock, INFINITE);

    Booster* booster;
    ImportTable.api.link->memory_alloc(1, sizeof(Booster), (void**)&booster, 0);
    if (!g_boosters) {
        g_booster = booster;
        g_booster->next = g_booster;
        g_boosters = g_booster;
    } else {
        booster->next = g_boosters->next;
        g_boosters->next = booster;
    }
    g_booster = g_boosters->next;
    g_booster->entry = entry;
    g_booster->area = area;
    g_booster->cachedBytes = 0;
    ForEachCachedFile(TYPE_ALL, AddFileSize);
    ReadFreeSpace();
    g_booster->reduction = 0;
    g_booster->fullTime = 0;
    ReadBoosterInfo();

    // Retail assumes BSTINFO loaded successfully and allows the step to wrap.
    Booster* current = g_booster;
    unsigned short step = current->info->stepSize;
    current->radiusStep = step == 0 ? 1 : current->entry->cacheSize * 2 / step - 1;
    UpdateBooster();
    if (!g_booster->freeBytes.hi && g_booster->entry->cacheSize * 1024U > g_booster->freeBytes.lo)
        ImportTable.utilities.link->showMessage(2, 0, (char*)IDS_LOW_DISK_SPACE, NULL, NULL, NULL, NULL, 1);

    // Retail waits even if the worker has yet to create its message queue.
    ResetEvent(g_copiesDone);
    PostThreadMessage(g_copyThreadId, WM_COPY_FILES, 0, 0);
    ReleaseMutex(g_boosterLock);
    WaitForSingleObject(g_copiesDone, INFINITE);
    ImportTable.utilities.link->closeProgress(&progress);
    ImportTable.api.link->application_timer_enable();
    if (g_filesAdded) {
        g_filesAdded = 0;
        ImportTable.global.state->database_reinterrogate |= RELOAD_FILES_NOW;
    }
}

// Original: BOOSTER.DLL 0x206c1520
// FUNCTION: BOOSTER 0x206c1520
static void CancelRequest(CopyRequest* request, Booster* booster)
{
    if (request->booster == booster)
        request->booster = NULL;
}

// Original: BOOSTER.DLL 0x206c1540
// FUNCTION: BOOSTER 0x206c1540
void StopBooster(BoosterEntry* entry)
{
    WaitForSingleObject(g_boosterLock, INFINITE);
    // Retail assumes a nonempty ring.
    Booster* previous = g_boosters;
    g_booster = g_boosters->next;
    while (g_booster->entry != entry) {
        previous = g_booster;
        g_booster = g_booster->next;
        if (previous == g_boosters)
            goto wakeWorker; // A failed search skips removal but still wakes the worker.
    }

    {
        unsigned char policy = g_booster->entry->flushPolicy;
        if (policy == FLUSH_AT_EXIT || policy == FLUSH_AT_STOP)
            FlushCache();
        ImportTable.api.link->memory_free((void**)&g_booster->info);

        // Retail walks the queue without the queue lock.
        PriorityQueue<CopyRequest>* queue = g_copyQueue;
        Booster* stopped = g_booster;
        for (unsigned i = 1; i <= queue->Count(); ++i)
            CancelRequest(queue->Item(i), stopped);

        previous->next = g_booster->next;
        if (previous != g_booster) {
            if (g_boosters == g_booster)
                g_boosters = g_booster->next;
        } else {
            g_boosters = NULL;
        }
        ImportTable.api.link->memory_free((void**)&g_booster);
    }

wakeWorker:
    if (g_copyQueue->Count())
        PostThreadMessage(g_copyThreadId, WM_COPY_FILES, 0, 0);
    ReleaseMutex(g_boosterLock);
}

// Original: BOOSTER.DLL 0x206c1670
// FUNCTION: BOOSTER 0x206c1670
static void OnSecond(unsigned, unsigned)
{
    // The retail test precedes the lock and only a timeout skips the update.
    if (!g_boosters || WaitForSingleObject(g_boosterLock, 0) == WAIT_TIMEOUT)
        return;

    if (g_filesAdded && ImportTable.global.state->frame_count > g_nextReload) {
        ImportTable.global.state->database_reinterrogate |= RELOAD_FILES_PERIODIC;
        g_filesAdded = 0;
        g_nextReload = ImportTable.global.state->frame_count + RELOAD_INTERVAL;
    }
    if (!g_boosters->entry->failed) {
        g_booster = g_boosters;
        UpdateBooster();
    }
    g_boosters = g_boosters->next;
    if (g_copyQueue->Count())
        PostThreadMessage(g_copyThreadId, WM_COPY_FILES, 0, 0);
    ReleaseMutex(g_boosterLock);
}

// Original: BOOSTER.DLL 0x206c1740
// FUNCTION: BOOSTER 0x206c1740
static void UpdateAllBoosters()
{
    if (g_boosters) {
        WaitForSingleObject(g_boosterLock, INFINITE);
        Booster* first = g_boosters;
        do {
            if (!g_boosters->entry->failed) {
                g_booster = g_boosters;
                UpdateBooster();
            }
            g_boosters = g_boosters->next;
        } while (g_boosters != first);

        ResetEvent(g_copiesDone);
        PostThreadMessage(g_copyThreadId, WM_COPY_FILES, 0, 0);
        ReleaseMutex(g_boosterLock);
        WaitForSingleObject(g_copiesDone, INFINITE);
    }
}

// Original: BOOSTER.DLL 0x206c17d0
// FUNCTION: BOOSTER 0x206c17d0
static void OnNotification(unsigned value, unsigned)
{
    if (g_boosters && (value == NOTIFY_REFRESH_CACHE ||
        (value > NOTIFY_REFRESH_CACHE_33 - 1 && value <= NOTIFY_REFRESH_CACHE_35))) {
        ImportTable.api.link->application_timer_disable();
        ProgressMessage* progress;
        ImportTable.utilities.link->showProgress(&progress, 0, (char*)IDS_COPY_PROGRESS, NULL, NULL, NULL, NULL, 0);
        UpdateAllBoosters();
        ImportTable.utilities.link->closeProgress(&progress);
        ImportTable.api.link->application_timer_enable();
        if (g_filesAdded) {
            g_filesAdded = 0;
            ImportTable.global.state->database_reinterrogate |= RELOAD_FILES_NOW;
        }
    }
}

// Original: BOOSTER.DLL 0x206c1860
// FUNCTION: BOOSTER 0x206c1860
static void ReadBoosterInfo()
{
    AFILE* file = NULL;
    unsigned long size;
    char path[MAX_PATH];
    ImportTable.api.link->file_path_make(path, NULL, g_booster->entry->cachePath, infoName);
    if (!ImportTable.api.link->file_open(&file, path, TYPE_NONE, OPEN_READ)) {
        ImportTable.api.link->file_size_get(file, &size);
        if (!ImportTable.api.link->memory_alloc(1, size, (void**)&g_booster->info, 0))
            ImportTable.api.link->file_read(file, g_booster->info, size, &g_infoSize);
        ImportTable.api.link->file_close(file);
    }
}

// Original: BOOSTER.DLL 0x206c1930
// FUNCTION: BOOSTER 0x206c1930
void ReadFreeSpace()
{
    if (ImportTable.api.link->file_disk_space_free(g_booster->entry->cachePath, &g_booster->freeBytes)) {
        g_booster->freeBytes.hi = 0;
        g_booster->freeBytes.lo = 0xffff;
    }
}

// Original: BOOSTER.DLL 0x206c1970
// FUNCTION: BOOSTER 0x206c1970
void UpdateBooster()
{
    g_minimumAltitude = LONG_MIN;
    g_maximumAltitude = LONG_MAX;
    if (g_booster->entry->flushPolicy == FLUSH_AT_EXIT) {
        ReadFreeSpace();
        if (g_booster->fullTime) {
            if (g_booster->entry->cacheSize * 1024U > g_booster->cachedBytes &&
                (g_booster->freeBytes.hi > 0 || g_booster->freeBytes.lo > FREE_BYTES_TO_RESUME)) {
                g_booster->reduction = 0;
                g_booster->fullTime = 0;
            }
            if (g_booster->fullTime) {
                ++g_booster->fullTime;
                if (g_booster->fullTime >= FULL_INTERVAL) {
                    ++g_booster->reduction;
                    if (g_booster->reduction >= MAX_REDUCTION)
                        g_booster->reduction = MAX_REDUCTION;
                    g_booster->fullTime = 1;
                }
            }
        }
    }

    g_record = (InfoRecord*)((char*)g_booster->info + g_booster->info->recordOffset);
    while (g_record->type) {
        switch (g_record->type) {
        case RECORD_ALTITUDE_LIMITS:
            g_minimumAltitude = ((AltitudeRecord*)g_record)->minimum;
            g_maximumAltitude = ((AltitudeRecord*)g_record)->maximum;
            break;
        case RECORD_TEXTURE_GRID:
        case RECORD_SCENERY_GRID:
            UpdateGrid();
            break;
        case RECORD_TEXTURE_LIST:
        case RECORD_SCENERY_LIST:
            UpdateList();
            break;
        default:
            return;
        }
        g_record = (InfoRecord*)((char*)g_record + g_record->size);
    }
}

#define RELOAD_FILES_PERIODIC 0x08
#define UPDATE_BOOSTERS 0x10
#define UPDATE_FILES 0x20

// FS6 file search result, as in COMBATFS/files/file_search.h.
struct FINDDATA {
    char filename[MAX_PATH];
    FILETYPE filetype;
    unsigned long filesize;
    int file_writable;
};
typedef char CheckFindData[sizeof(FINDDATA) == 0x110 ? 1 : -1];

// GLOBAL: BOOSTER 0x206c4228
FINDDATA g_foundFile;
// GLOBAL: BOOSTER 0x206c48a8
void* g_fileSearch;

// Original: BOOSTER.DLL 0x206c1aa0
// FUNCTION: BOOSTER 0x206c1aa0
void FlushCache()
{
    unsigned short flags = ImportTable.global.state->database_reinterrogate;
    if ((flags & UPDATE_FILES) || !(flags & UPDATE_BOOSTERS)) {
        ForEachCachedFile(TYPE_ALL, DeleteCachedFile);
        ImportTable.global.state->database_reinterrogate |= RELOAD_FILES_PERIODIC;
    }
}

// Original: BOOSTER.DLL 0x206c1ad0
// FUNCTION: BOOSTER 0x206c1ad0
void DeleteCachedFile(char* path, FILETYPE type)
{
    if (type == TYPE_BGL) {
        char name[256];
        ImportTable.api.link->file_path_split(path, NULL, NULL, name, NULL);
        if (name[0] != 'f' && name[0] != 'g' && name[0] != 'F' && name[0] != 'G')
            return;
        // A cache name has two three-digit numbers after its prefix.
        if (name[1] < '0' || name[1] > '9' || name[2] < '0' || name[2] > '9' ||
            name[3] < '0' || name[3] > '9' || name[4] < '0' || name[4] > '9' ||
            name[5] < '0' || name[5] > '9' || name[6] < '0' || name[6] > '9' || name[7])
            return;
        ImportTable.facilities.link->removeSceneryFile(g_booster->area, name);
    }
    ImportTable.api.link->file_delete(path, type);
}

// Original: BOOSTER.DLL 0x206c1ba0
// FUNCTION: BOOSTER 0x206c1ba0
void AddFileSize(char* path, FILETYPE type)
{
    AFILE* file;
    unsigned long size;
    if (!ImportTable.api.link->file_open(&file, path, type, OPEN_READ)) {
        if (!ImportTable.api.link->file_size_get(file, &size))
            g_booster->cachedBytes += size;
        ImportTable.api.link->file_close(file);
    }
}

// Original: BOOSTER.DLL 0x206c1c00
// FUNCTION: BOOSTER 0x206c1c00
static void ForEachFile(char* directory, FILETYPE type, FileHandler handler)
{
    char path[256];
    if (!ImportTable.api.link->file_find_open(&g_fileSearch, directory, NULL, type) &&
        !ImportTable.api.link->file_find_next(g_fileSearch, &g_foundFile)) {
        do {
            if (g_foundFile.filetype != TYPE_DIRECTORY) {
                ImportTable.api.link->file_path_make(path, NULL, directory, g_foundFile.filename);
                handler(path, g_foundFile.filetype);
            }
        } while (!ImportTable.api.link->file_find_next(g_fileSearch, &g_foundFile));
    }
    ImportTable.api.link->file_find_close(&g_fileSearch);
}

// Original: BOOSTER.DLL 0x206c1cc0
// FUNCTION: BOOSTER 0x206c1cc0
void ForEachCachedFile(FILETYPE type, FileHandler handler)
{
    char path[MAX_PATH];
    ImportTable.api.link->file_path_make(path, NULL, g_booster->entry->cachePath, g_sceneryFolder);
    ForEachFile(path, type, handler);
    ImportTable.api.link->file_path_make(path, NULL, g_booster->entry->cachePath, g_textureFolder);
    ForEachFile(path, type, handler);
}

// GLOBAL: BOOSTER 0x206c48ac
long g_south;
// GLOBAL: BOOSTER 0x206c48b0
long g_north;
// GLOBAL: BOOSTER 0x206c48b4
unsigned g_west;
// GLOBAL: BOOSTER 0x206c48b8
unsigned g_east;
// GLOBAL: BOOSTER 0x206c48c4
unsigned g_radius;
// GLOBAL: BOOSTER 0x206c48c8
unsigned short g_fileNumber;
// GLOBAL: BOOSTER 0x206c48cc
unsigned short g_region;
// GLOBAL: BOOSTER 0x206c48d0
unsigned short g_isGrid;
// GLOBAL: BOOSTER 0x206c48d8
double g_distance;

#define TILE_PRESENT 0x01
#define TILE_CACHED 0x02
#define TILE_SHIFT 4

#define LIST ((ListRecord*)g_record)
#define GRID ((GridRecord*)g_record)
#define SET_FLAG(value, flag, set) ((value) = (set) ? (value) | (flag) : (value) & ~(flag))

// Each byte of a grid holds two tiles, the even one in the lower 4 bits.
#define IS_TILE_CACHED(number) ((number) & 1 ? GRID->tiles[(number) / 2] & (TILE_CACHED << TILE_SHIFT) \
                                             : GRID->tiles[(number) / 2] & TILE_CACHED)

// Original: BOOSTER.DLL 0x206c1d40
// FUNCTION: BOOSTER 0x206c1d40
void UpdateList()
{
    g_region = LIST->region;
    g_radius = LIST->radius << 8;
    g_isGrid = 0;
    unsigned margin = g_radius / 4;
    g_south = ((LIST->south.high << 16) | LIST->south.low) << 1;
    g_north = ((LIST->north.high << 16) | LIST->north.low) << 1;
    g_west = ((LIST->west.high << 16) | LIST->west.low) << 8;
    g_east = ((LIST->east.high << 16) | LIST->east.low) << 8;

    ScaleRadius();
    if (IsInRange()) {
        QueueCopy();
        return;
    }

    // Keep the cached files until the aircraft has also left a wider radius.
    g_radius += margin;
    if (!IsInRange()) {
        unsigned count = (g_record->size - offsetof(ListRecord, files)) / 2;
        while (count--) {
            if (LIST->files[count] & FILE_IS_CACHED) {
                g_fileNumber = LIST->files[count] & FILE_NUMBER;
                int cached = g_record->type == RECORD_TEXTURE_LIST ? RemoveFile() : RemoveSceneryPair();
                SET_FLAG(LIST->files[count], FILE_IS_CACHED, cached);
            }
        }
    }
}

// Original: BOOSTER.DLL 0x206c1e70
// FUNCTION: BOOSTER 0x206c1e70
int RemoveSceneryPair()
{
    g_region = (g_region & FILE_NUMBER) | KIND_SCENERY;
    RemoveFile();
    g_region &= FILE_NUMBER;
    RemoveFile();
    return 0;
}

// Original: BOOSTER.DLL 0x206c1ea0
// FUNCTION: BOOSTER 0x206c1ea0
void QueueCopy()
{
    // A list request carries the previous file number. CopyFiles replaces it.
    CopyRequest* request = new CopyRequest;
    request->booster = g_booster;
    request->record = g_record;
    request->distance = g_distance;
    request->number = g_fileNumber;
    EnterCriticalSection(&g_queueLock);
    g_copyQueue->Insert(request);
    LeaveCriticalSection(&g_queueLock);
}

// Original: BOOSTER.DLL 0x206c1f70
// FUNCTION: BOOSTER 0x206c1f70
void CopyFiles(CopyRequest* request)
{
    unsigned count;

    g_record = request->record;
    g_fileNumber = request->number;
    g_booster = request->booster;
    g_region = LIST->region;
    switch (g_record->type) {
    case RECORD_TEXTURE_LIST:
        count = (g_record->size - offsetof(ListRecord, files)) / 2;
        g_isGrid = 0;
        while (count--) {
            if (g_booster->entry->failed)
                return;
            if (!(LIST->files[count] & FILE_IS_CACHED)) {
                g_fileNumber = LIST->files[count] & FILE_NUMBER;
                SET_FLAG(LIST->files[count], FILE_IS_CACHED, FetchFile());
            }
        }
        break;
    case RECORD_SCENERY_LIST:
        count = (g_record->size - offsetof(ListRecord, files)) / 2;
        g_isGrid = 0;
        while (count--) {
            if (g_booster->entry->failed)
                return;
            if (!(LIST->files[count] & FILE_IS_CACHED)) {
                g_fileNumber = LIST->files[count] & FILE_NUMBER;
                g_region = (g_region & FILE_NUMBER) | KIND_SCENERY;
                if (FetchFile()) {
                    g_region &= FILE_NUMBER;
                    if (FetchFile()) {
                        LIST->files[count] |= FILE_IS_CACHED;
                    } else {
                        // The scenery is of no use without its texture.
                        g_region |= KIND_SCENERY;
                        RemoveFile();
                        LIST->files[count] &= ~FILE_IS_CACHED;
                    }
                }
            }
        }
        break;
    case RECORD_TEXTURE_GRID:
        g_isGrid = 1;
        if (!IS_TILE_CACHED(g_fileNumber)) {
            if (g_fileNumber & 1)
                SET_FLAG(GRID->tiles[g_fileNumber / 2], TILE_CACHED << TILE_SHIFT, FetchFile());
            else
                SET_FLAG(GRID->tiles[g_fileNumber / 2], TILE_CACHED, FetchFile());
        }
        break;
    case RECORD_SCENERY_GRID:
        g_isGrid = 1;
        if (!IS_TILE_CACHED(g_fileNumber)) {
            g_region = (g_region & FILE_NUMBER) | KIND_SCENERY;
            if (FetchFile()) {
                g_region &= FILE_NUMBER;
                if (FetchFile()) {
                    if (g_fileNumber & 1) {
                        unsigned tiles = GRID->tiles[g_fileNumber / 2];
                        tiles |= (TILE_CACHED << TILE_SHIFT);
                        GRID->tiles[g_fileNumber / 2] = tiles;
                    } else {
                        unsigned tiles = GRID->tiles[g_fileNumber / 2];
                        tiles |= TILE_CACHED;
                        GRID->tiles[g_fileNumber / 2] = tiles;
                    }
                } else {
                    g_region |= KIND_SCENERY;
                    RemoveFile();
                    if (g_fileNumber & 1) {
                        unsigned tiles = GRID->tiles[g_fileNumber / 2];
                        tiles &= ~(TILE_CACHED << TILE_SHIFT);
                        GRID->tiles[g_fileNumber / 2] = tiles;
                    } else {
                        unsigned tiles = GRID->tiles[g_fileNumber / 2];
                        tiles &= ~TILE_CACHED;
                        GRID->tiles[g_fileNumber / 2] = tiles;
                    }
                }
            }
        }
        break;
    }
}

// Original: BOOSTER.DLL 0x206c2350
// FUNCTION: BOOSTER 0x206c2350
DWORD WINAPI CopyThread(void* parameter)
{
    MSG message;
    while (GetMessage(&message, NULL, 0, 0)) {
        if (message.message != WM_COPY_FILES) {
            DispatchMessage(&message);
        } else {
            // Retail peeks without removing messages and only checks the first for WM_QUIT.
            while (!PeekMessage(&message, NULL, 0, 0, PM_NOREMOVE) || message.message != WM_QUIT) {
                // The mutex protects the shared current record and paths during copying.
                WaitForSingleObject(g_boosterLock, INFINITE);
                EnterCriticalSection(&g_queueLock);
                CopyRequest* request = g_copyQueue->RemoveFirst();
                LeaveCriticalSection(&g_queueLock);
                if (!request) {
                    ReleaseMutex(g_boosterLock);
                    break;
                }
                if (!request->booster) {
                    ReleaseMutex(g_boosterLock);
                    delete request;
                } else {
                    CopyFiles(request);
                    delete request;
                    ReleaseMutex(g_boosterLock);
                }
            }
            SetEvent(g_copiesDone);
        }
    }
    return 0;
}

// Original: BOOSTER.DLL 0x206c24f0
// FUNCTION: BOOSTER 0x206c24f0
void UpdateGrid()
{
    g_region = GRID->region;
    unsigned radius = GRID->radius << 8;
    g_isGrid = 1;
    long north = ((GRID->north.high << 16) | GRID->north.low) << 1;
    long south = ((GRID->south.high << 16) | GRID->south.low) << 1;
    long height = (north - south) / GRID->rows;
    unsigned west = ((GRID->west.high << 16) | GRID->west.low) << 8;
    unsigned east = ((GRID->east.high << 16) | GRID->east.low) << 8;
    unsigned width = (east - west) / GRID->columns;

    // From north to south, in each row from west to east
    g_fileNumber = 0;
    g_north = north;
    g_south = north;
    unsigned short rows = GRID->rows;
    do {
        g_west = west;
        g_east = west;
        g_south -= height;
        unsigned short columns = GRID->columns;
        do {
            g_east += width;
            if (GRID->tiles[g_fileNumber / 2] & (g_fileNumber & 1 ? TILE_PRESENT << TILE_SHIFT : TILE_PRESENT)) {
                g_radius = radius;
                UpdateTile();
            }
            g_west = g_east;
            ++g_fileNumber;
        } while (--columns);
        g_north = g_south;
    } while (--rows);
}

// Original: BOOSTER.DLL 0x206c2650
// FUNCTION: BOOSTER 0x206c2650
void UpdateTile()
{
    unsigned margin = g_radius / 4;
    ScaleRadius();
    if (IsInRange()) {
        QueueCopy();
        return;
    }
    g_radius += margin;
    if (!IsInRange() && IS_TILE_CACHED(g_fileNumber)) {
        int cached = g_record->type == RECORD_TEXTURE_GRID ? RemoveFile() : RemoveSceneryPair();
        if (g_fileNumber & 1)
            SET_FLAG(GRID->tiles[g_fileNumber / 2], TILE_CACHED << TILE_SHIFT, cached);
        else
            SET_FLAG(GRID->tiles[g_fileNumber / 2], TILE_CACHED, cached);
    }
}

// TEMPLATE: BOOSTER 0x206c2ea0
// PriorityQueue<CopyRequest>::SiftDown

// GLOBAL: BOOSTER 0x206c4060
static double g_radiusFactors[] = { 0.5, 1.0, 1.18, 1.36, 1.54 };
// Retail stores a second table here but never reads it.
// GLOBAL: BOOSTER 0x206c4088
static double g_unusedRadiusFactors[] = { 0.75, 1.25, 1.43, 1.61, 1.79 };

// GLOBAL: BOOSTER 0x206c4368
char g_cachePath[260];
// GLOBAL: BOOSTER 0x206c4488
int g_isSceneryFile;
// GLOBAL: BOOSTER 0x206c4490
char g_sourcePath[260];
// GLOBAL: BOOSTER 0x206c47a0
char g_fileName[256];

#define MIN_FREE_BYTES (256 * 1024)

// Original: BOOSTER.DLL 0x206c2760
// FUNCTION: BOOSTER 0x206c2760
void ScaleRadius()
{
    // An unsigned underflow also selects the largest factor.
    unsigned step = g_booster->radiusStep - g_booster->reduction;
    if (step > 4)
        step = 4;
    g_radius = (unsigned)(g_radius * g_radiusFactors[step]);
}

// Inlined by retail. The size of the next file is not known here, so a copy can exceed the limit.
inline int CheckSpace()
{
    if (g_booster->cachedBytes >= g_booster->entry->cacheSize * 1024U ||
        (g_booster->freeBytes.hi == 0 && g_booster->freeBytes.lo < MIN_FREE_BYTES)) {
        g_booster->fullTime = 1;
        return 0;
    }
    return 1;
}

// Original: BOOSTER.DLL 0x206c27b0
// FUNCTION: BOOSTER 0x206c27b0
int FetchFile()
{
    if (g_booster->fullTime)
        return 0;
    if (!CheckSpace())
        return 0;
    MakeCachePath();
    MakeSourcePath();
    return CopyFileToCache();
}

// Original: BOOSTER.DLL 0x206c2800
// FUNCTION: BOOSTER 0x206c2800
DWORD CachedFileSize()
{
    HANDLE file = CreateFile(g_cachePath, GENERIC_READ, 0, NULL, OPEN_EXISTING,
                             FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE)
        return 0;
    DWORD size = GetFileSize(file, NULL);
    CloseHandle(file);
    return size == (DWORD)-1 ? 0 : size;
}

// Original: BOOSTER.DLL 0x206c2850
// FUNCTION: BOOSTER 0x206c2850
int RemoveFile()
{
    MakeCachePath();
    if (!CacheFileExists())
        return 0;
    if (g_isSceneryFile)
        ImportTable.facilities.link->removeSceneryFile(g_booster->area, g_fileName);
    DWORD size = CachedFileSize();
    if (DeleteFile(g_cachePath)) {
        g_booster->cachedBytes -= size;
        if (0xffffffffUL - g_booster->freeBytes.lo < size)
            ++g_booster->freeBytes.hi;
        g_booster->freeBytes.lo += size;
    }
    // The record is marked uncached even if deletion failed.
    return 0;
}

// Original: BOOSTER.DLL 0x206c28d0
// FUNCTION: BOOSTER 0x206c28d0
int CacheFileExists()
{
    return GetFileAttributes(g_cachePath) != (DWORD)-1;
}

// Original: BOOSTER.DLL 0x206c28f0
// FUNCTION: BOOSTER 0x206c28f0
int CopyFileToCache()
{
    // Retail uses unbounded formatting even for a full error string and path.
    char message[516];
    int exists = CacheFileExists();
    while (!exists) {
        if (CopyFile(g_sourcePath, g_cachePath, TRUE))
            break;
        wsprintf(message, "%s\n%s", g_copyErrorText, g_sourcePath);
        if (MessageBox(NULL, message, g_programTitle, MB_RETRYCANCEL) == IDCANCEL) {
            g_booster->entry->failed = 1;
            EnterCriticalSection(&g_queueLock);
            g_copyQueue->Clear();
            LeaveCriticalSection(&g_queueLock);
            return 0;
        }
        exists = CacheFileExists();
    }

    SetFileAttributes(g_cachePath, FILE_ATTRIBUTE_NORMAL);
    DWORD size = CachedFileSize();
    if (g_isSceneryFile && !exists) {
        // Retail ignores the registration result.
        unsigned area = g_booster->area;
        ImportTable.facilities.link->addSceneryFile(area, g_fileName);
        g_filesAdded = 1;
    }
    // Retail charges the file again even if it already existed.
    g_booster->cachedBytes += size;
    if (g_booster->freeBytes.lo < size)
        --g_booster->freeBytes.hi;
    g_booster->freeBytes.lo -= size;
    return 1;
}

// Original: BOOSTER.DLL 0x206c2a70
// FUNCTION: BOOSTER 0x206c2a70
void MakeCachePath()
{
    wsprintf(g_fileName, "%c%.3u%.3u", g_isGrid ? 'G' : 'F',
             g_region & FILE_NUMBER, g_fileNumber);
    wsprintf(g_cachePath, "%s%s%s%s", g_booster->entry->cachePath,
             FileFolder(), g_fileName, FileExtension());
}

// Original: BOOSTER.DLL 0x206c2ae0
// FUNCTION: BOOSTER 0x206c2ae0
void MakeSourcePath()
{
    unsigned region = g_region & FILE_NUMBER;
    const char* directory = g_isGrid ? "GRID" : "FILES";
    // Retail has an extra percent sign before the directory separator.
    wsprintf(g_sourcePath, "%s%s%s%.3u%\\%c%.3u%.3u%s", g_booster->entry->sourcePath,
             FileFolder(), directory, region, g_isGrid ? 'G' : 'F', region,
             g_fileNumber, FileExtension());
}

// Original: BOOSTER.DLL 0x206c2b60
// FUNCTION: BOOSTER 0x206c2b60
char* FileFolder()
{
    switch (g_region >> 12) {
    case KIND_SCENERY >> 12:
        return g_sceneryFolder;
    default:
        return g_textureFolder;
    }
}

// Original: BOOSTER.DLL 0x206c2b80
// FUNCTION: BOOSTER 0x206c2b80
const char* FileExtension()
{
    unsigned kind = g_region;
    g_isSceneryFile = 0;
    switch (kind >> 12) {
    case KIND_TEXTURE >> 12:
        return ".TXR";
    case KIND_SCENERY >> 12:
        g_isSceneryFile = 1;
        return ".BGL";
    case KIND_PALETTE >> 12:
        return ".PAL";
    default:
        return ".HAZ";
    }
}

// Corner of the area that is next to an aircraft west or east of it
enum Corner {
    SOUTH_WEST = 1,
    NORTH_WEST,
    SOUTH_EAST,
    NORTH_EAST
};

// Reconstruction-only helper.
inline double Square(double value)
{
    return value * value;
}

// Whether the aircraft is within g_radius of the current area
// Original: BOOSTER.DLL 0x206c2bd0
// FUNCTION: BOOSTER 0x206c2bd0
int IsInRange()
{
#define AIRCRAFT ImportTable.global.state->plane0time.lla
    if (AIRCRAFT.alt.i < g_minimumAltitude || AIRCRAFT.alt.i > g_maximumAltitude)
        return 0;

    int southOffset = g_south - AIRCRAFT.lat.i;
    int northOffset = g_north - AIRCRAFT.lat.i;
    int westOffset = g_west - AIRCRAFT.lon.hi;
    int eastOffset = g_east - AIRCRAFT.lon.hi;
    SIF48 radius;
    ANGL48 longitudeRadius;
    ANGL48 longitude;
    SIF48 meters;
    radius.i = g_radius;
    radius.f = 0;
    ImportTable.utilities.link->metersToLongitude(&radius, &AIRCRAFT.lat, &longitudeRadius);

    unsigned char nearest;
    unsigned latitudeDistance;
    unsigned longitudeDistance;
    double distance;
    if (g_west >= AIRCRAFT.lon.hi) {
        nearest = SOUTH_WEST;
        if (g_south >= AIRCRAFT.lat.i)
            goto corner;
        nearest = NORTH_WEST;
        if (AIRCRAFT.lat.i >= g_north)
            goto corner;
        if (westOffset <= (int)longitudeRadius.hi) {
            longitude.hi = westOffset;
            longitude.lo = 0;
            ImportTable.utilities.link->longitudeToMeters(&longitude, &AIRCRAFT.lat, &meters);
            g_distance = Square(meters.i);
            return 1;
        }
    } else if (g_east <= AIRCRAFT.lon.hi) {
        nearest = SOUTH_EAST;
        if (g_south >= AIRCRAFT.lat.i)
            goto corner;
        nearest = NORTH_EAST;
        if (AIRCRAFT.lat.i >= g_north) {
            // Retail has one copy of this block, between the west and the east side.
            // All four corners jump to it.
corner:
            switch (nearest) {
            case SOUTH_WEST:
                latitudeDistance = g_south - AIRCRAFT.lat.i;
                longitudeDistance = g_west - AIRCRAFT.lon.hi;
                break;
            case SOUTH_EAST:
                latitudeDistance = g_south - AIRCRAFT.lat.i;
                longitudeDistance = AIRCRAFT.lon.hi - g_east;
                break;
            case NORTH_WEST:
                latitudeDistance = AIRCRAFT.lat.i - g_north;
                longitudeDistance = g_west - AIRCRAFT.lon.hi;
                break;
            case NORTH_EAST:
                latitudeDistance = AIRCRAFT.lat.i - g_north;
                longitudeDistance = AIRCRAFT.lon.hi - g_east;
                break;
            }
            longitude.hi = longitudeDistance;
            longitude.lo = 0;
            ImportTable.utilities.link->longitudeToMeters(&longitude, &AIRCRAFT.lat, &meters);
            distance = Square(latitudeDistance) + Square((unsigned)meters.i);
            if (distance <= Square(g_radius)) {
                g_distance = distance;
                return 1;
            }
        } else if (-eastOffset <= (int)longitudeRadius.hi) {
            longitude.hi = eastOffset;
            longitude.lo = 0;
            ImportTable.utilities.link->longitudeToMeters(&longitude, &AIRCRAFT.lat, &meters);
            g_distance = Square(meters.i);
            return 1;
        }
    } else {
        // The distance to the north side replaces the one to the south side, even if that is nearer.
        g_distance = Square(southOffset);
        if (southOffset <= (int)g_radius) {
            g_distance = Square(northOffset);
            if (northOffset >= -(int)g_radius)
                return 1;
        }
    }
    return 0;
#undef AIRCRAFT
}
