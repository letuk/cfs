#include "boosters/boosters.h"

enum { BOOSTERS_ADDED = 5 };

// Result of UtilityLinkage::message for the retry button.
enum { MESSAGE_RETRY = 0x10 };

// GLOBAL: FE 0x20741880
BoosterEntry* g_boosters;
// Size of the list in bytes.
// GLOBAL: FE 0x20741884
int g_boostersSize;
// GLOBAL: FE 0x20741888
BoosterEntry* g_currentBooster;
// GLOBAL: FE 0x2074188c
int g_boosterIndex;
// -1 while the list is loading.
// GLOBAL: FE 0x20741890
int g_boosterCount = -1;
// GLOBAL: FE 0x20741894
char g_boosterCachePath[256];
// GLOBAL: FE 0x20741994
char g_boosterInfoPath[256];
// GLOBAL: FE 0x20741a94
char g_shortSourcePath[256];
// GLOBAL: FE 0x20741b94
AFILE* g_boosterInfoFile;
// GLOBAL: FE 0x20741b98
char g_boosterInfoName[8] = "bstinfo";
// GLOBAL: FE 0x20741ba0
char g_boosterName[8] = "booster";
// GLOBAL: FE 0x20741ba8
MapPoint g_boosterPosition;
// GLOBAL: FE 0x20741bb0
unsigned long g_boosterTitleOffset;
// GLOBAL: FE 0x20741bb4
char g_boosterTitle[60];
// GLOBAL: FE 0x20741bf0
unsigned char g_boosterInfoByte;
// GLOBAL: FE 0x20741bf1
unsigned long g_boosterBytesRead;
// Set while the message about a missing cache directory is shown.
// GLOBAL: FE 0x20741bf5
unsigned char g_boosterMessageShown;

static BoosterEntry* NextBooster();
static BoosterEntry* GetCurrentBooster();
static void StopBooster(BoosterEntry* booster);
static unsigned short ReadWorldShort();
static void SkipWorldText(unsigned char end);
static unsigned char ReadBoosterInfoByte();

// Reconstruction helper. Looks for the source of a booster. If it is missing the
// user can insert the CD-ROM and retry. Its title comes from the copy of BSTINFO in
// the cache directory.
static bool FindBoosterSource(BoosterEntry* booster)
{
    FS6API* api = ImportTable.api.link;

    for (;;) {
        AFILE* file;
        api->file_path_make(g_boosterInfoPath, 0, booster->sourcePath, g_boosterInfoName);
        if (api->file_open(&file, g_boosterInfoPath, TYPE_NONE, OPEN_READ) == 0) {
            api->file_close(file);
            return true;
        }

        char* title;
        api->file_path_make(g_boosterInfoPath, 0, booster->cachePath, g_boosterInfoName);
        if (api->file_open(&g_boosterInfoFile, g_boosterInfoPath, TYPE_NONE, OPEN_READ) == 0) {
            api->file_position_set(g_boosterInfoFile, 0x10, POSITION_BEGINNING);
            // Two bytes, the upper half of the variable stays 0.
            api->file_read(g_boosterInfoFile, &g_boosterTitleOffset, 2, &g_boosterBytesRead);
            api->file_position_set(g_boosterInfoFile, g_boosterTitleOffset, POSITION_BEGINNING);
            api->file_read(g_boosterInfoFile, g_boosterTitle, sizeof(g_boosterTitle) - 1, &g_boosterBytesRead);
            g_boosterInfoByte = 0;
            api->file_close(g_boosterInfoFile);
            title = g_boosterTitle;
        } else {
            api->string_shrink(g_shortSourcePath, booster->sourcePath, 35);
            title = g_shortSourcePath;
        }
        if (ImportTable.utilities.link->message(0x12, 2, title, (char*)0xf424, 0, 0, 0, (char*)1) != MESSAGE_RETRY)
            return false;
    }
}

// Starts and stops the boosters for the position of the aircraft once per second.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20736070
// FUNCTION: FE 0x20736070
void HandleBoosterTimer(unsigned value, unsigned data)
{
    const GLOBAL* state = ImportTable.global.state;

    g_boosterIndex = -1;
    if (!g_boosters || g_boosterCount < 0)
        return;

    g_boosterPosition.latitude = state->plane0time.lla.lat.i;
    g_boosterPosition.longitude = state->plane0time.lla.lon.hi;
    // An empty list makes 65536 passes without a booster.
    unsigned short remaining = (unsigned short)g_boosterCount;
    do {
        BoosterEntry* booster = NextBooster();
        if (!booster || booster->disabled == 1)
            continue;
        if (booster->failed == 1) {
            booster->disabled = 1;
            StopBooster(booster);
        } else if (BoundsContain(&booster->bounds, &g_boosterPosition) != 1) {
            StopBooster(booster);
        } else if (!booster->started) {
            if (!FindBoosterSource(booster)) {
                booster->disabled = 1;
                continue;
            }
            ImportTable.api.link->file_path_make(g_boosterCachePath, 0, booster->cachePath, g_boosterName);
            int area = FindAreaByPath(booster->cachePath);
            if (area != -1) {
                ImportTable.boosters.link->start(booster, area);
                booster->started = 1;
            }
        }
    } while (--remaining != 0);
}

// No caller is known.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20736434
// FUNCTION: FE 0x20736434
void StopBoosters()
{
    int remaining = g_boosterCount;

    if (remaining < 0)
        return;
    g_boosterIndex = -1;
    do {
        BoosterEntry* booster = NextBooster();
        if (!booster)
            break;
        StopBooster(booster);
    } while (--remaining != 0);
}

static void ReadBoosters();

// Reads the booster list at a position of the opened world file.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20736462
// FUNCTION: FE 0x20736462
BoosterEntry* LoadBoosters(short position)
{
    const int size = BOOSTERS_ADDED * sizeof(BoosterEntry);

    SeekWorldFile(position);
    ImportTable.api.link->memory_alloc(1, size, (void**)&g_boosters, 1);
    g_boostersSize = size;
    g_boosterCount = -1;
    g_boosterIndex = 0;
    ReadBoosters();
    g_boosterCount = g_boosterIndex;
    return g_boosters;
}

// Stops all boosters and replaces the list. Position 0 stands for a world without
// boosters.
// Retail is hand-written assembly.
// Original: FE.DLL 0x207364e0
// FUNCTION: FE 0x207364e0
void ReloadBoosters(short position)
{
    BoosterEntry* booster;

    g_boosterIndex = -1;
    while ((booster = NextBooster()) != 0)
        StopBooster(booster);
    ImportTable.api.link->memory_free((void**)&g_boosters);
    if (position)
        LoadBoosters(position);
}

// Reconstruction helper. Reads a path and removes a backslash at its end. The copy
// keeps the backslash.
static void ReadBoosterPath(char* path, char* copy)
{
    int length = 0;
    char c;

    do {
        c = (char)ReadWorldByte();
        path[length] = c;
        if (copy)
            copy[length] = c;
        ++length;
    } while (c);
    if (path[length - 2] == '\\')
        path[length - 2] = 0;
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x20736550
// FUNCTION: FE 0x20736550
static void ReadBoosters()
{
    FS6API* api = ImportTable.api.link;

    if (g_boosterMessageShown)
        return;
    while (ReadWorldByte() == 1) {
        if (!ReadWorldByte()) {
            // Not active.
            ReadWorldShort();
            ReadWorldShort();
            SkipWorldText(0);
            SkipWorldText(0);
            continue;
        }

        BoosterEntry* booster = GetCurrentBooster();
        if ((int)(g_boosterIndex * sizeof(BoosterEntry)) >= g_boostersSize) {
            g_boostersSize += BOOSTERS_ADDED * sizeof(BoosterEntry);
            api->memory_realloc(1, g_boostersSize, (void**)&g_boosters);
            booster = GetCurrentBooster();
        }
        booster->cacheSize = ReadWorldShort();
        unsigned short options = ReadWorldShort();
        booster->flushPolicy = (unsigned char)options;
        booster->active = (unsigned char)(options >> 8);
        ReadBoosterPath(booster->sourcePath, 0);
        ReadBoosterPath(booster->cachePath, g_boosterInfoPath);

        api->file_path_make(g_boosterInfoPath, 0, g_boosterInfoPath, g_boosterInfoName);
        if (api->file_open(&g_boosterInfoFile, g_boosterInfoPath, TYPE_NONE, OPEN_READ) != 0) {
            g_boosterMessageShown = 1;
            ImportTable.utilities.link->message(1, 2, booster->cachePath, (char*)0xf427, 0, 0, 0, (char*)1);
            g_boosterMessageShown = 0;
            booster->disabled = 1;
        } else {
            for (int i = 0; i != sizeof(booster->bounds); ++i)
                ((unsigned char*)&booster->bounds)[i] = ReadBoosterInfoByte();
            api->file_close(g_boosterInfoFile);
            booster->failed = 0;
            booster->disabled = 0;
        }
        booster->started = 0;
        ++g_boosterIndex;
    }
}

// The entry is returned in ESI, the carry flag is set at the end of the list.
// Retail is hand-written assembly.
// Original: FE.DLL 0x2073675b
// FUNCTION: FE 0x2073675b
static BoosterEntry* NextBooster()
{
    if ((unsigned)++g_boosterIndex >= (unsigned)g_boosterCount)
        return 0;
    return GetCurrentBooster();
}

// The entry is returned in ESI.
// Retail is hand-written assembly.
// Original: FE.DLL 0x2073676e
// FUNCTION: FE 0x2073676e
static BoosterEntry* GetCurrentBooster()
{
    g_currentBooster = &g_boosters[g_boosterIndex];
    return g_currentBooster;
}

// ESI holds the entry.
// Retail is hand-written assembly.
// Original: FE.DLL 0x2073678a
// FUNCTION: FE 0x2073678a
static void StopBooster(BoosterEntry* booster)
{
    if (booster->started) {
        booster->started = 0;
        ImportTable.boosters.link->stop(booster);
    }
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x207367ba
// FUNCTION: FE 0x207367ba
static unsigned short ReadWorldShort()
{
    int low = ReadWorldByte();
    return (unsigned short)(low | ReadWorldByte() << 8);
}

// CL holds the last character.
// Retail is hand-written assembly.
// Original: FE.DLL 0x207367cd
// FUNCTION: FE 0x207367cd
static void SkipWorldText(unsigned char end)
{
    while ((unsigned char)ReadWorldByte() != end)
        ;
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x207367d9
// FUNCTION: FE 0x207367d9
static unsigned char ReadBoosterInfoByte()
{
    ImportTable.api.link->file_read(g_boosterInfoFile, &g_boosterInfoByte, 1, &g_boosterBytesRead);
    return g_boosterInfoByte;
}
