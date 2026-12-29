#include "library/library.h"

// Public file search result, as in COMBATFS/files/file_search.h.
struct FINDDATA {
    char filename[MAX_PATH];
    FILETYPE filetype;
    ULONG filesize;
    int file_writable;
};

typedef struct WorldRow {
    int available;
    DialogEdit path;
    DialogEdit title;
    DialogEdit description;
} WorldRow;

typedef struct LibraryDialog {
    int result;
    int (*accept)(void*);
    int (*areas)(struct LibraryDialog*);
    int (*boosters)(struct LibraryDialog*);
    int (*help)(void);
    int count;
    WorldRow* worlds;
    int selected;
} LibraryDialog;

int InitializeLibraryDialog(void);
int SelectLibraryWorld(void);
int LoadWorldList(void);
int EnumerateWorlds(void);
int FreeWorldList(void);
int EditWorldAreas(LibraryDialog* dialog);
int EditWorldBoosters(LibraryDialog* dialog);
int CreateTemporaryWorld(char* path, char* temp, char* directory, AFILE** result);
int OpenLibraryWorld(char* path, AFILE** result);
int ReplaceLibraryWorld(char* path, char* temp);
int LibraryHelp(void);

// GLOBAL: FE 0x20742f58
LibraryDialog g_libraryDialog = {
    0, AcceptLibraryDialog, EditWorldAreas, EditWorldBoosters, LibraryHelp
};

// GLOBAL: FE 0x20743370
RecordTable g_worlds;

// GLOBAL: FE 0x2074338c
unsigned long g_skipLibraryWarning;

// Original: FE.DLL 0x20736b20
// FUNCTION: FE 0x20736b20
int ShowSceneryLibrary(void)
{
    int result = 2;

    if (!g_skipLibraryWarning) {
        ImportTable.api.link->configuration_int_get("PREFS", "SKIP_SCENERY_LIB_WARNING_DIALOG",
            &g_skipLibraryWarning);
        if (!g_skipLibraryWarning)
            result = ImportTable.utilities.link->message(6, 1, MAKEINTRESOURCE(0xf440),
                MAKEINTRESOURCE(0xf441), MAKEINTRESOURCE(0xf442), MAKEINTRESOURCE(0xf443), NULL, NULL);
    }
    if (result == 2) {
        g_worlds.count = 0;
        g_worlds.capacity = 0;
        g_worlds.growth = 32;
        g_worlds.recordSize = sizeof(WorldRow);
        g_worlds.iterationDepth = 0;
        g_worlds.hasPendingRemovals = 0;
        g_worlds.records = NULL;
        g_skipLibraryWarning = 1;

        result = InitializeLibraryDialog();
        if (!result) {
            result = ImportTable.api.link->dialog_show(0x1306, &g_libraryDialog);
            if (!result && g_libraryDialog.result == 1)
                result = SelectLibraryWorld();
        }
        FreeWorldList();
        ImportTable.api.link->table_delete_all(&g_worlds);
        return result;
    }
    return 0;
}

// Original: FE.DLL 0x20736c20
// FUNCTION: FE 0x20736c20
int InitializeLibraryDialog(void)
{
    int i = 0;
    if (LoadLibraryStrings())
        return -1;
    if (LoadWorldList())
        return -1;
    g_libraryDialog.count = g_worlds.count;
    g_libraryDialog.worlds = g_worlds.records;
    g_libraryDialog.selected = 0;
    for (; i < g_libraryDialog.count; ++i) {
        if (!ImportTable.api.link->string_compare_ignore_case(g_libraryDialog.worlds[i].path.text,
                ImportTable.global.state->world_file))
            g_libraryDialog.selected = i;
    }
    return 0;
}

// Original: FE.DLL 0x20736cb0
// FUNCTION: FE 0x20736cb0
int AcceptLibraryDialog(void* dialog)
{
    return 0;
}

// Original: FE.DLL 0x20736cc0
// FUNCTION: FE 0x20736cc0
int SelectLibraryWorld(void)
{
    if (ImportTable.api.link->string_compare_ignore_case(ImportTable.global.state->world_file,
            g_libraryDialog.worlds[g_libraryDialog.selected].path.text)) {
        ImportTable.api.link->string_copy(ImportTable.global.state->world_file,
            g_libraryDialog.worlds[g_libraryDialog.selected].path.text);
        ImportTable.global.state->database_reinterrogate |= 0x20;
        ImportTable.global.state->fs_clamp = 15;
    }
    return 0;
}

// Original: FE.DLL 0x20736d40
// FUNCTION: FE 0x20736d40
int LoadWorldList(void)
{
    return EnumerateWorlds() ? -1 : 0;
}

// Original: FE.DLL 0x20736d50
// FUNCTION: FE 0x20736d50
int EnumerateWorlds(void)
{
    void* search = NULL;
    char directory[MAX_PATH];
    FINDDATA found;
    AFILE* file;
    WorldFileHeader* header;
    WorldRow* row;

    ImportTable.api.link->resource_string_get(0x9003, directory, 256);
    if (ImportTable.api.link->file_find_open(&search, directory, NULL, TYPE_VIS))
        return -1;
    while (!ImportTable.api.link->file_find_next(search, &found)) {
        ++g_libraryDialog.count;
        row = ImportTable.api.link->table_create_entry(&g_worlds);
        if (ImportTable.api.link->memory_alloc(5, 257, (void**)&row->path.text, 1))
            return -1;
        if (ImportTable.api.link->memory_alloc(5, 257, (void**)&row->title.text, 1))
            return -1;
        if (ImportTable.api.link->memory_alloc(5, 257, (void**)&row->description.text, 1))
            return -1;
        ImportTable.api.link->file_path_make(row->path.text, NULL, directory, found.filename);
        if (ImportTable.api.link->file_open(&file, row->path.text, TYPE_VIS, OPEN_READ))
            return -1;
        ImportTable.api.link->string_concatenate(row->path.text, ".VIS");
        ReadWorldFileHeader(file, &header);
        if (!header)
            return -1;
        if (ReadWorldTitle(file, header, row->title.text))
            return -1;
        if (ReadWorldDescription(file, header, row->description.text))
            return -1;
        row->available = 1;
        if (ImportTable.api.link->file_close(file))
            return -1;
    }
    ImportTable.api.link->file_find_close(&search);
    return 0;
}

// Original: FE.DLL 0x20736f50
// FUNCTION: FE 0x20736f50
int FreeWorldList(void)
{
    unsigned count = g_worlds.count;
    if (count) {
        WorldRow* rows = g_worlds.records;
        unsigned i;
        for (i = count; i--; ) {
            if (rows[i].path.text && ImportTable.api.link->memory_free((void**)&rows[i].path.text))
                return -1;
            if (rows[i].title.text && ImportTable.api.link->memory_free((void**)&rows[i].title.text))
                return -1;
            if (rows[i].description.text && ImportTable.api.link->memory_free((void**)&rows[i].description.text))
                return -1;
        }
    }
    // Retail leaves the result of table_deinit in EAX. The caller ignores it.
    ImportTable.api.link->table_deinit(&g_worlds);
}

// GLOBAL: FE 0x20743390
char g_areaWorldDirectory[MAX_PATH];

// GLOBAL: FE 0x20743498
char g_areaTemp[MAX_PATH];

// Original: FE.DLL 0x20736ff0
// FUNCTION: FE 0x20736ff0
int EditWorldAreas(LibraryDialog* dialog)
{
    AFILE* file;
    AFILE* output;
    int changed = 0;

    if (dialog->selected >= dialog->count)
        return -1;
    if (!dialog->worlds[dialog->selected].available)
        return -1;
    if (OpenLibraryWorld(dialog->worlds[dialog->selected].path.text, &file))
        return -1;
    if (ReadWorldFile(file))
        return -1;
    if (ImportTable.api.link->file_close(file))
        return -1;
    if (ShowAreaDialog(&changed))
        return -1;
    if (changed) {
        if (CreateTemporaryWorld(dialog->worlds[dialog->selected].path.text,
                g_areaTemp, g_areaWorldDirectory, &output))
            return -1;
        if (WriteWorldFile(output)) {
            if (ImportTable.api.link->file_close(output))
                return -1;
            ImportTable.api.link->file_delete(g_areaTemp, TYPE_VIS);
            return -1;
        }
        if (ImportTable.api.link->file_close(output))
            return -1;
        if (ReplaceLibraryWorld(dialog->worlds[dialog->selected].path.text, g_areaTemp))
            return -1;
        ImportTable.api.link->string_copy(ImportTable.global.state->world_file,
            dialog->worlds[dialog->selected].path.text);
        ImportTable.global.state->database_reinterrogate |= 0x20;
    }
    FreeWorldFileData();
    return 0;
}

// GLOBAL: FE 0x207435a0
char g_boosterDirectory[MAX_PATH];

// GLOBAL: FE 0x207436a8
char g_boosterTemp[256];

// Original: FE.DLL 0x207371a0
// FUNCTION: FE 0x207371a0
int EditWorldBoosters(LibraryDialog* dialog)
{
    AFILE* file;
    AFILE* output;
    int changed = 0;

    if (dialog->selected >= dialog->count)
        return -1;
    if (!dialog->worlds[dialog->selected].available)
        return -1;
    if (OpenLibraryWorld(dialog->worlds[dialog->selected].path.text, &file))
        return -1;
    if (ReadWorldFile(file)) {
        ImportTable.api.link->file_close(file);
        return -1;
    }
    if (ImportTable.api.link->file_close(file))
        return -1;
    if (ShowBoosterDialog(&changed))
        return -1;
    if (changed) {
        if (CreateTemporaryWorld(dialog->worlds[dialog->selected].path.text,
                g_boosterTemp, g_boosterDirectory, &output))
            return -1;
        if (WriteWorldFile(output)) {
            if (ImportTable.api.link->file_close(output))
                return -1;
            ImportTable.api.link->file_delete(g_boosterTemp, TYPE_VIS);
            return -1;
        }
        if (ImportTable.api.link->file_close(output))
            return -1;
        if (ReplaceLibraryWorld(dialog->worlds[dialog->selected].path.text, g_boosterTemp))
            return -1;
        ImportTable.api.link->string_copy(ImportTable.global.state->world_file,
            dialog->worlds[dialog->selected].path.text);
        ImportTable.global.state->database_reinterrogate |= 0x30;
    }
    FreeWorldFileData();
    return 0;
}

// GLOBAL: FE 0x207437a8
char g_writeWorldDrive[256];
// GLOBAL: FE 0x207438a8
char g_writeWorldDirectory[256];
// GLOBAL: FE 0x207439a8
char g_writeWorldName[256];
// GLOBAL: FE 0x20743aa8
char g_writeWorldAppDir[MAX_PATH];
// GLOBAL: FE 0x20743bb0
char g_writeWorldPath[MAX_PATH];

// Original: FE.DLL 0x20737360
// FUNCTION: FE 0x20737360
int CreateTemporaryWorld(char* path, char* temp, char* directory, AFILE** result)
{
    AFILE* file;
    if (ImportTable.api.link->file_path_split(path, g_writeWorldDrive, g_writeWorldDirectory, g_writeWorldName, NULL))
        return -1;
    if (ImportTable.api.link->file_path_make(directory, g_writeWorldDrive, g_writeWorldDirectory, NULL))
        return -1;
    if (ImportTable.api.link->file_name_temp(temp, directory))
        return -1;
    if (ImportTable.api.link->file_app_dir(g_writeWorldAppDir))
        return -1;
    if (ImportTable.api.link->file_path_make(g_writeWorldPath, NULL, g_writeWorldAppDir, path))
        return -1;
    if (ImportTable.api.link->file_create(&file, temp, TYPE_VIS))
        return -1;
    *result = file;
    return 0;
}

// GLOBAL: FE 0x20743cb8
char g_readWorldDrive[256];
// GLOBAL: FE 0x20743db8
char g_readWorldDirectory[256];
// GLOBAL: FE 0x20743eb8
char g_readWorldName[256];
// GLOBAL: FE 0x20743fb8
char g_readWorldAppDir[MAX_PATH];
// GLOBAL: FE 0x207440c0
char g_readWorldPath[MAX_PATH];

// Original: FE.DLL 0x20737450
// FUNCTION: FE 0x20737450
int OpenLibraryWorld(char* path, AFILE** result)
{
    AFILE* file;
    if (ImportTable.api.link->file_path_split(path, g_readWorldDrive, g_readWorldDirectory, g_readWorldName, NULL))
        return -1;
    if (ImportTable.api.link->file_app_dir(g_readWorldAppDir))
        return -1;
    if (ImportTable.api.link->file_path_make(g_readWorldPath, NULL, g_readWorldAppDir, path))
        return -1;
    if (ImportTable.api.link->file_open(&file, g_readWorldPath, TYPE_NONE, OPEN_READ))
        return -1;
    *result = file;
    return 0;
}

// Original: FE.DLL 0x20737500
// FUNCTION: FE 0x20737500
int ReplaceLibraryWorld(char* path, char* temp)
{
    unsigned long attributes;
    int error = ImportTable.api.link->file_attributes_get(&attributes, path, TYPE_NONE);
    if (!error)
        error = ImportTable.api.link->file_attributes_set(1, path, TYPE_NONE);
    if (!error)
        error = ImportTable.api.link->file_delete(path, TYPE_NONE);
    if (!error)
        error = ImportTable.api.link->file_move(path, TYPE_NONE, temp, TYPE_VIS);
    if (!error)
        error = ImportTable.api.link->file_attributes_set(attributes, path, TYPE_NONE);
    if (error)
        error = -1;
    return error;
}

// Original: FE.DLL 0x20737580
// FUNCTION: FE 0x20737580
int LibraryHelp(void)
{
    ImportTable.api.link->application_event(0x1686, 0);
    return 0;
}
