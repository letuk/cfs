#include "database/database.h"

struct FINDDATA {
    char filename[260];
    FILETYPE filetype;
    unsigned long filesize;
    int file_writable;
};
typedef char CheckFindData[sizeof(FINDDATA) == 0x110 ? 1 : -1];

// Bits of GLOBAL::database_reinterrogate.
enum DatabaseUpdate {
    UPDATE_AREAS = 0x01,
    UPDATE_BOOSTERS = 0x10,
    UPDATE_FILES = 0x20
};

// Head of the world file (*.VIS) with the offsets of its tables.
struct WorldTables {
    unsigned short unknown00[4];
    unsigned short worldSetOffset; // +0x08
    unsigned short areaOffset; // +0x0a
    unsigned short boosterOffset; // +0x0c
    unsigned short unknown0e[8];
};
typedef char CheckWorldTables[offsetof(WorldTables, boosterOffset) == 0x0c && sizeof(WorldTables) == 0x1e ? 1 : -1];

enum { AREA_CAPACITY_STEP = 10 };

// GLOBAL: FE 0x207401c1
void* g_areaSearch;
// GLOBAL: FE 0x207401c5
FINDDATA g_areaSearchResult;
// GLOBAL: FE 0x20740307
AFILE* g_worldFile;
// GLOBAL: FE 0x2074030b
WorldTables g_worldTables;
// GLOBAL: FE 0x20740329
unsigned char g_areaActive;
// GLOBAL: FE 0x2074033a
char g_areaDirectory[260];
// GLOBAL: FE 0x2074043e
char g_splitDrive[256];
// GLOBAL: FE 0x2074053e
char g_splitDirectory[256];
// GLOBAL: FE 0x2074063e
char g_splitName[256];
// GLOBAL: FE 0x2074093e
FILETYPE g_splitType;
// GLOBAL: FE 0x20740bb6
char g_areaFiles[900];

static void FindAreaFiles();
static void InsertAreaText(const char* text);
static void RemoveAreaCharacter();

// Retail is hand-written assembly.
// Original: FE.DLL 0x207312fb
// FUNCTION: FE 0x207312fb
void CloseDatabaseFile()
{
    if (g_databaseFile) {
        ImportTable.api.link->file_close_abort(g_databaseFile);
        g_databaseFile = 0;
    }
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x2073133a
// FUNCTION: FE 0x2073133a
void ReleaseGrid()
{
    if (g_grid) {
        ImportTable.api.link->memory_free((void**)&g_grid);
        g_grid = 0;
    }
}

// Reconstruction helper. Adds the files of an active area to its list and makes
// room for the next one. g_areaDirectory is the path that the area is known by.
static void AddArea(bool active)
{
    if (active) {
        SceneryArea* area = &g_areas[g_areaIndex];
        ImportTable.api.link->memory_alloc(1, ImportTable.api.link->string_length(g_areaDirectory) + 1,
            (void**)&area->path, 0);
        ImportTable.api.link->string_copy(area->path, g_areaDirectory);
        FindAreaFiles();
    }

    ++g_areaIndex;
    if (g_areaIndex * sizeof(SceneryArea) >= g_areasSize) {
        const unsigned added = AREA_CAPACITY_STEP * sizeof(SceneryArea);
        g_areasSize += added;
        ImportTable.api.link->memory_realloc(1, g_areasSize, (void**)&g_areas);
        ImportTable.api.link->memory_set((char*)g_areas + g_areasSize - added, 0, added);
    }
}

// Reads the area table of the world file. An area is stored as the byte 1, its
// type, an active flag, its path and its title. "=:" in front of a path is
// skipped and "\=\" stands for the directory of the program. Position 0 selects
// the scenery directory of the program as the first area. The position arrives
// in CX.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20731378
// FUNCTION: FE 0x20731378
static void LoadAreas(unsigned short position)
{
    FS6API* api = ImportTable.api.link;

    if (position == 0) {
        g_areaFiles[0] = 0;
        api->file_app_dir(g_path);
        api->resource_string_get(0x9003, g_sceneryDirectory, sizeof(g_sceneryDirectory));
        api->file_path_make(g_path, 0, g_path, g_sceneryDirectory);
        g_splitType = TYPE_BGL;
        g_splitName[0] = '*';
        g_splitName[1] = 0;
        InsertAreaText(g_path);
        AddArea(true);
    } else {
        api->file_position_set_abort(g_worldFile, position, POSITION_BEGINNING);
    }

    while (ReadWorldByte() == 1) {
        ReadWorldByte();
        g_areaActive = (unsigned char)ReadWorldByte();

        char c = (char)ReadWorldByte();
        if (c == '=') {
            ReadWorldByte();
            c = (char)ReadWorldByte();
        }
        for (int length = 0; (g_areaFiles[length++] = c) != 0; )
            c = (char)ReadWorldByte();
        while (ReadWorldByte())
            ;

        if (g_areaFiles[0] == '\\' && g_areaFiles[1] == '=') {
            RemoveAreaCharacter();
            RemoveAreaCharacter();
            RemoveAreaCharacter();
            api->file_app_dir(g_path);
            api->file_path_make(g_path, 0, g_path, g_areaFiles);
            api->file_path_make(g_areaFiles, 0, 0, g_path);
        }
        api->file_path_split(g_areaFiles, g_splitDrive, g_splitDirectory, g_splitName, &g_splitType);
        api->file_path_make(g_path, g_splitDrive, g_splitDirectory, g_sceneryDirectory);
        api->file_path_make(g_areaDirectory, g_splitDrive, g_splitDirectory, 0);
        api->string_copy(g_areaFiles, g_path);

        ++g_areaCount;
        AddArea(g_areaActive != 0);
    }
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x2073178d
// FUNCTION: FE 0x2073178d
static void FindAreaFiles()
{
    FS6API* api = ImportTable.api.link;

    if (api->file_find_open(&g_areaSearch, g_areaFiles, g_splitName, TYPE_BGL) == 0) {
        while (api->file_find_next(g_areaSearch, &g_areaSearchResult) == 0)
            AddSceneryFile(g_areaIndex, g_areaSearchResult.filename);
        api->file_find_close(&g_areaSearch);
    }
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x2073183a
// FUNCTION: FE 0x2073183a
void SeekWorldFile(short position)
{
    ImportTable.api.link->file_position_set_abort(g_worldFile, position, POSITION_BEGINNING);
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x20731879
// FUNCTION: FE 0x20731879
int ReadWorldByte()
{
    unsigned char value;

    ImportTable.api.link->file_read_abort(g_worldFile, &value, sizeof(value), &g_bytesRead);
    return value;
}

// EDX holds the position, the result is returned in CX.
// Retail is hand-written assembly.
// Original: FE.DLL 0x207318c2
// FUNCTION: FE 0x207318c2
static unsigned short ReadWorldWord(int position)
{
    unsigned short value;

    ImportTable.api.link->file_position_set_abort(g_worldFile, position, POSITION_BEGINNING);
    ImportTable.api.link->file_read_abort(g_worldFile, &value, sizeof(value), &g_bytesRead);
    return value;
}

// Inserts text in front of g_areaFiles. ESI holds the text, EDI the position,
// which is 0 in the only call.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20731932
// FUNCTION: FE 0x20731932
static void InsertAreaText(const char* text)
{
    for (char* target = g_areaFiles; *text; ++text, ++target) {
        char* p = target;
        char moved = *text;
        do {
            char next = *p;
            *p++ = moved;
            moved = next;
        } while (moved);
        *p = 0;
    }
}

// Removes the first character of g_areaFiles. EDI holds the address.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20731954
// FUNCTION: FE 0x20731954
static void RemoveAreaCharacter()
{
    char* p = g_areaFiles;

    do {
        p[0] = p[1];
    } while (*p++);
}

static unsigned short ReadBoosterOffset();

// Retail is hand-written assembly.
// Original: FE.DLL 0x20731974
// FUNCTION: FE 0x20731974
static void UpdateBoosters()
{
    unsigned short position = ReadBoosterOffset();

    if (g_boosters)
        ReloadBoosters(position);
    else if (position)
        g_boosters = LoadBoosters(position);

    ImportTable.api.link->file_close_abort(g_worldFile);
    g_worldFile = 0;
    ImportTable.global.state->database_reinterrogate &= ~UPDATE_BOOSTERS;
}

// Reconstruction helper for a sequence that retail repeats.
static void OpenWorldFile()
{
    FS6API* api = ImportTable.api.link;

    api->file_app_dir(g_path);
    api->resource_string_get(0x9003, g_sceneryDirectory, sizeof(g_sceneryDirectory));
    api->file_path_make(g_path, 0, g_path, ImportTable.global.state->world_file);
    api->file_open_abort(&g_worldFile, g_path, TYPE_NONE, OPEN_READ);
}

// Leaves the world file open. The offset is returned in CX.
// Retail is hand-written assembly.
// Original: FE.DLL 0x207319eb
// FUNCTION: FE 0x207319eb
static unsigned short ReadBoosterOffset()
{
    if (!g_worldFile)
        OpenWorldFile();
    return ReadWorldWord(offsetof(WorldTables, boosterOffset));
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x20731acc
// FUNCTION: FE 0x20731acc
static void LoadWorld()
{
    FS6API* api = ImportTable.api.link;
    GLOBAL* state = ImportTable.global.state;
    const unsigned size = 3 * AREA_CAPACITY_STEP * sizeof(SceneryArea);

    ReleaseAreas();
    state->database_reinterrogate &= ~(UPDATE_AREAS | UPDATE_FILES);
    api->memory_alloc(1, size, (void**)&g_areas, 1);
    g_areaIndex = 0;
    g_fileIndex = 0;
    g_areasSize = size;

    OpenWorldFile();
    api->file_read_abort(g_worldFile, &g_worldTables, sizeof(g_worldTables), 0);
    api->file_position_set_abort(g_worldFile, g_worldTables.worldSetOffset, POSITION_BEGINNING);
    api->file_read_abort(g_worldFile, state->world_set_id, sizeof(state->world_set_id), 0);
    LoadAreas(g_worldTables.areaOffset);
    api->file_close_abort(g_worldFile);
    g_worldFile = 0;
    ImportTable.facilityData.link->reload();
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x20731d04
// FUNCTION: FE 0x20731d04
void ReleaseAreas()
{
    FS6API* api = ImportTable.api.link;

    if (g_areas) {
        SceneryArea* area = g_areas;
        for (unsigned remaining = g_areaCount; remaining; --remaining, ++area) {
            if (area->files)
                api->memory_free((void**)&area->files);
            if (area->path)
                api->memory_free((void**)&area->path);
        }
        api->memory_free((void**)&g_areas);
        g_areas = 0;
        g_areasSize = 0;
        g_areaCount = 0;
    }
    if (g_exclusions) {
        api->memory_free((void**)&g_exclusions);
        g_exclusions = 0;
        g_exclusionCount = 0;
    }
    g_indexedFileCount = 0;
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x20731e17
// FUNCTION: FE 0x20731e17
void BeginSearch()
{
    GLOBAL* state = ImportTable.global.state;

    CloseDatabaseFile();
    if (state->database_reinterrogate & UPDATE_BOOSTERS)
        UpdateBoosters();
    if (!g_areaCount || state->database_reinterrogate & (UPDATE_AREAS | UPDATE_FILES))
        LoadWorld();
    g_fileIndex = 0xffffffff;
    g_areaIndex = 0;
    g_searchState = 0;
    g_scanInterrupted = 1;
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x20731e79
// FUNCTION: FE 0x20731e79
void OpenSceneryFile()
{
    FS6API* api = ImportTable.api.link;

    SelectSceneryFile();
    api->file_path_make(g_path, 0, g_currentArea->path, g_sceneryDirectory);
    api->file_path_make(g_path, 0, g_path, g_currentFile->name);
    api->file_open_abort(&g_databaseFile, g_path, TYPE_BGL, OPEN_READ);
}
