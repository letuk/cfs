#include "library.h"
#include "module/imports.h"

extern RecordTable g_searchDrives; // 0x20744518

// Original: FE.DLL 0x20738380
// FUNCTION: FE 0x20738380
int BuildSearchDriveList(void)
{
    char root[] = "A:\\";
    UINT64 available;
    int i;

    ImportTable.api.link->table_delete_all(&g_searchDrives);
    for (i = 0; i < 26; ++i) {
        if (!ImportTable.api.link->file_disk_space_free(root, &available)) {
            char* drive = ImportTable.api.link->table_create_entry(&g_searchDrives);
            ImportTable.api.link->string_copy(drive, root);
        }
        ++root[0];
    }
    return 0;
}

struct FoundFile {
    char path[260];
    unsigned unknown104;
};

typedef struct SearchDialog {
    int result;
    int (*actions[6])(void*);
    int (*help)(void);
    char* world;
    DialogEdit path;
    DialogEdit title;
    DialogValue type;
    DialogValue active;
    DialogValue required;
    int layerError;
    unsigned layer;
    int driveCount;
    int selected;
    char (*drives)[4];
    int addFile;
    int addDirectory;
    int nextFile;
    int nextDirectory;
} SearchDialog;

// GLOBAL: FE 0x20744300
static char g_nextDirectory[261];
// GLOBAL: FE 0x20744408
static char g_currentDirectory[261];
// GLOBAL: FE 0x20744748
static char g_fullPath[261];
// GLOBAL: FE 0x20743098
static char g_searchPattern[] = "*";
// GLOBAL: FE 0x2074309c
static char g_extension[] = ".BGL";

static int DisplaySearchResult(SearchDialog* dialog);
static int CheckNextResult(SearchDialog* dialog);
static int ShortenSearchPath(SearchDialog* dialog);

// Original: FE.DLL 0x20738400
// FUNCTION: FE 0x20738400
int AddSearchResult(void* data)
{
    SearchDialog* dialog = data;
    char saved[261];

    g_duplicateArea = 0;
    if (!dialog->layer || dialog->layer > g_searchAreaCount)
        return -1;
    if (IsDuplicateAreaPath(g_fullPath, g_searchAreaCount, g_searchAreaRows, g_searchAreaCount + 1)) {
        g_duplicateArea = 1;
        return 0;
    }
    ImportTable.api.link->string_copy(saved, dialog->path.text);
    ImportTable.api.link->string_copy(dialog->path.text, g_fullPath);
    if (InsertAreaRow(&dialog->path, dialog->layer, &g_searchAreaRows, &g_searchAreaCount)) {
        ImportTable.api.link->string_copy(dialog->path.text, saved);
        return -1;
    }
    ImportTable.api.link->string_copy(dialog->path.text, saved);
    dialog->addFile = 0;
    dialog->addDirectory = 0;
    return 0;
}

// Original: FE.DLL 0x20738500
// FUNCTION: FE 0x20738500
int AddSearchDirectory(void* data)
{
    SearchDialog* dialog = data;
    char pattern[] = "*.BGL";
    char drive[8], saved[261], directory[260];

    g_duplicateArea = 0;
    if (ImportTable.api.link->file_path_split(g_fullPath, drive, directory, NULL, NULL))
        return -1;
    if (ImportTable.api.link->file_path_make(g_fullPath, drive, directory, pattern))
        return -1;
    if (IsDuplicateAreaPath(g_fullPath, g_searchAreaCount, g_searchAreaRows, g_searchAreaCount + 1)) {
        g_duplicateArea = 1;
        return 0;
    }
    ImportTable.api.link->string_copy(saved, dialog->path.text);
    ImportTable.api.link->string_copy(dialog->path.text, g_fullPath);
    if (AddSearchResult(dialog)) {
        ImportTable.api.link->string_copy(dialog->path.text, saved);
        return -1;
    }
    ImportTable.api.link->string_copy(dialog->path.text, saved);
    dialog->addFile = 0;
    dialog->addDirectory = 0;
    return 0;
}

// Original: FE.DLL 0x20738640
// FUNCTION: FE 0x20738640
int SearchDrive(void* data)
{
    SearchDialog* dialog = data;
    ProgressMessage* progress;
    char text[128];
    int length;

    if (dialog->selected >= dialog->driveCount)
        return -1;
    if (g_searchFiles && ImportTable.api.link->memory_free((void**)&g_searchFiles))
        return -1;
    if (ImportTable.utilities.link->message(6, 1, (char*)0xf444, (char*)0xf445, NULL, NULL, NULL, NULL) & 2) {
        ImportTable.api.link->resource_string_get(0xf446, text, sizeof(text));
        length = ImportTable.api.link->string_length(text);
        text[length] = dialog->drives[dialog->selected][0];
        text[length + 1] = '.';
        text[length + 2] = 0;
        ImportTable.utilities.link->showProgress(&progress, (char*)1, text, (char*)0xf447, NULL, NULL, NULL, NULL);
        ImportTable.utilities.link->findFiles(&g_searchFiles, &g_searchFileCount, dialog->drives[dialog->selected],
                        g_searchPattern, 1);
        g_searchIndex = 0;
        ImportTable.utilities.link->closeProgress(&progress);
        dialog->addFile = 1;
        dialog->addDirectory = 1;
        dialog->nextFile = 1;
        dialog->nextDirectory = 1;
        while (g_searchIndex < g_searchFileCount && !IsSceneryDirectory(g_searchFiles[g_searchIndex].path))
            ++g_searchIndex;
        if (DisplaySearchResult(dialog))
            return -1;
    }
    return 0;
}

// Original: FE.DLL 0x207387e0
// FUNCTION: FE 0x207387e0
int NextSearchFile(void* data)
{
    SearchDialog* dialog = data;

    if (g_searchIndex < g_searchFileCount) {
        do {
            ++g_searchIndex;
        } while (g_searchIndex < g_searchFileCount && !IsSceneryDirectory(g_searchFiles[g_searchIndex].path));
    }
    dialog->title.text[0] = 0;
    if (DisplaySearchResult(dialog))
        return -1;
    dialog->addFile = 1;
    dialog->addDirectory = 1;
    return 0;
}

// Original: FE.DLL 0x20738850
// FUNCTION: FE 0x20738850
int NextSearchDirectory(void* data)
{
    SearchDialog* dialog = data;
    unsigned index = g_searchIndex;

    if (index >= g_searchFileCount - 1) {
        g_searchIndex = g_searchFileCount;
        return DisplaySearchResult(dialog);
    }
    dialog->title.text[0] = 0;
    if (ImportTable.api.link->file_path_split(g_searchFiles[g_searchIndex].path, NULL, g_currentDirectory, NULL, NULL))
        return -1;
    // Retail splits the next entry before testing the end of the list.
    do {
        ++index;
        if (ImportTable.api.link->file_path_split(g_searchFiles[index].path, NULL, g_nextDirectory, NULL, NULL))
            return -1;
    } while (index < g_searchFileCount && (!IsSceneryDirectory(g_searchFiles[index].path) ||
             !ImportTable.api.link->string_compare_ignore_case(g_currentDirectory, g_nextDirectory)));
    g_searchIndex = index;
    if (DisplaySearchResult(dialog))
        return -1;
    dialog->addFile = 1;
    dialog->addDirectory = 1;
    return 0;
}

// Original: FE.DLL 0x20738980
// FUNCTION: FE 0x20738980
static int DisplaySearchResult(SearchDialog* dialog)
{
    if (g_searchIndex < g_searchFileCount) {
        ImportTable.api.link->string_copy(dialog->path.text, g_searchFiles[g_searchIndex].path);
        ImportTable.api.link->string_concatenate(dialog->path.text, g_extension);
        dialog->nextFile = 1;
        dialog->nextDirectory = 1;
        if (CheckNextResult(dialog))
            return -1;
    } else {
        dialog->path.text[0] = 0;
        g_searchIndex = 0;
        g_searchFileCount = 0;
        dialog->addFile = 0;
        dialog->addDirectory = 0;
        dialog->nextFile = 0;
        dialog->nextDirectory = 0;
        if (g_searchFiles && ImportTable.api.link->memory_free((void**)&g_searchFiles))
            return -1;
    }
    return ShortenSearchPath(dialog) ? -1 : 0;
}

// Original: FE.DLL 0x20738a50
// FUNCTION: FE 0x20738a50
static int CheckNextResult(SearchDialog* dialog)
{
    unsigned index = g_searchIndex;
    char current[260], next[260];

    if (index == g_searchFileCount - 1) {
        dialog->nextFile = 0;
        dialog->nextDirectory = 0;
    }
    do {
        ++index;
    } while (index < g_searchFileCount && !IsSceneryDirectory(g_searchFiles[index].path));
    if (index == g_searchFileCount) {
        dialog->nextFile = 0;
        dialog->nextDirectory = 0;
        return 0;
    }
    if (ImportTable.api.link->file_path_split(g_searchFiles[g_searchIndex].path, NULL, current, NULL, NULL))
        return -1;
    if (ImportTable.api.link->file_path_split(g_searchFiles[index].path, NULL, next, NULL, NULL))
        return -1;
    if (ImportTable.api.link->string_compare_ignore_case(current, next))
        dialog->nextFile = 0;
    return 0;
}

// Original: FE.DLL 0x20738b80
// FUNCTION: FE 0x20738b80
static int ShortenSearchPath(SearchDialog* dialog)
{
    ImportTable.api.link->string_copy(g_fullPath, dialog->path.text);
    ImportTable.api.link->string_shrink(dialog->path.text, dialog->path.text, 65);
    return 0;
}

// Original: FE.DLL 0x20738bc0
// FUNCTION: FE 0x20738bc0
int AreaSearchHelp(void)
{
    ImportTable.api.link->application_event(0x168a, 0);
    return 0;
}
