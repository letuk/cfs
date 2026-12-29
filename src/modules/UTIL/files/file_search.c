#include <stddef.h>
#include "module/functions.h"
#include "../../COMBATFS/files/file_search.h"
#include "../../COMBATFS/memory/record_array.h"

// GLOBAL: UTIL 0x20aa8168
static char g_directoryPattern[] = "*";

// GLOBAL: UTIL 0x20aa8170
static RecordArray g_files = { 0, 0, 32, sizeof(FoundFile), 0, 0, NULL };

// GLOBAL: UTIL 0x20aa818c
static char g_allFiles[] = "*";

// GLOBAL: UTIL 0x20aa8190
static RecordArray g_flights = { 0, 0, 32, sizeof(FoundFlight), 0, 0, NULL };

static void SearchDirectory(const char* directory, const char* pattern, FILETYPE type);
static int CompareTitles(void* first, void* second);
static int ComparePaths(void* first, void* second);

// Original: UTIL.DLL 0x20aa2120
// FUNCTION: UTIL 0x20aa2120
int FindFiles(FoundFile** files, unsigned* count, const char* directory, const char* pattern, FILETYPE type)
{
    // Transfer the allocation to the caller before resetting the table.
    SearchDirectory(directory, pattern, type);
    *files = g_files.records;
    *count = g_files.count;
    g_files.count = 0;
    g_files.capacity = 0;
    g_files.growth = 32;
    g_files.recordSize = sizeof(FoundFile);
    g_files.iterationDepth = 0;
    g_files.hasPendingRemovals = 0;
    g_files.records = NULL;
    return 0;
}

// Original: UTIL.DLL 0x20aa2180
// FUNCTION: UTIL 0x20aa2180
static void SearchDirectory(const char* directory, const char* pattern, FILETYPE type)
{
    void* search;
    char* subdirectory;
    FINDDATA data;

    // Retail assumes the allocation succeeds and includes any directory hits here.
    ImportTable.api.link->memory_alloc(1, MAX_PATH + 1, (void**)&subdirectory, 1);
    if (ImportTable.api.link->file_find_open(&search, (char*)directory, (char*)pattern, type) != -1) {
        while (!ImportTable.api.link->file_find_next(search, &data)) {
            FoundFile* file = ImportTable.api.link->table_create_entry(&g_files);
            ImportTable.api.link->file_path_make(file->path, NULL, (char*)directory, data.filename);
            file->size = data.filesize;
        }
        ImportTable.api.link->file_find_close(&search);
    }
    // Reopen with a wildcard to find subdirectories independently of the filter.
    if (ImportTable.api.link->file_find_open(&search, (char*)directory, g_allFiles, TYPE_ALL) != -1) {
        while (!ImportTable.api.link->file_find_next(search, &data)) {
            if (data.filetype == TYPE_DIRECTORY && data.filename[0] != '.') {
                ImportTable.api.link->file_path_make(subdirectory, NULL, (char*)directory, data.filename);
                SearchDirectory(subdirectory, pattern, type);
            }
        }
        ImportTable.api.link->file_find_close(&search);
    }
    ImportTable.api.link->memory_free((void**)&subdirectory);
}

// Original: UTIL.DLL 0x20aa2310
// FUNCTION: UTIL 0x20aa2310
int DirectoryExists(const char* path)
{
    char drive[257] = "";
    char directory[MAX_PATH + 1] = "";
    char name[257] = "";
    char parent[MAX_PATH + 1] = "";
    FINDDATA data;
    void* search;
    int found = 0;

    if (ImportTable.api.link->file_path_split((char*)path, drive, directory, name, NULL))
        return 0;
    if (ImportTable.api.link->file_path_make(parent, drive, directory, NULL))
        return 0;
    if (ImportTable.api.link->file_find_open(&search, parent, g_directoryPattern, TYPE_NONE) != -1) {
        while (!ImportTable.api.link->file_find_next(search, &data)) {
            if (data.filetype == TYPE_DIRECTORY && data.filename[0] != '.' &&
                !ImportTable.api.link->string_compare_ignore_case(data.filename, name))
                found = 1;
        }
        ImportTable.api.link->file_find_close(&search);
    }
    return found;
}

// Original: UTIL.DLL 0x20aa24a0
// FUNCTION: UTIL 0x20aa24a0
int FindFlights(unsigned folderId, unsigned secondFolderId, FILETYPE type, unsigned* count, FoundFlight** flights,
    int (*readTitle)(char* path, char* title), int (*readDescription)(char* path, char* description),
    int (*readDetails)(char* path, char* details), int order)
{
    int total;
    char folder[256];
    // Retail provides 256 bytes even though FLIGHT reads up to MAX_PATH bytes.
    char title[256];
    void* search;
    FINDDATA data;

    *flights = NULL;
    *count = 0;
    // The first folder requires every supplied reader to succeed.
    if (folderId) {
        ImportTable.api.link->resource_string_get(folderId, folder, sizeof(folder));
        if (!ImportTable.api.link->file_find_open(&search, folder, NULL, type)) {
            while (!ImportTable.api.link->file_find_next(search, &data)) {
                FoundFlight* flight = ImportTable.api.link->table_create_entry(&g_flights);
                flight->editable = 0;
                ImportTable.api.link->file_path_make(flight->path, NULL, folder, data.filename);
                title[0] = '\0';
                if (readTitle && !readTitle(flight->path, title)) {
                    ImportTable.api.link->table_delete_entry(&g_flights, flight);
                } else {
                    ImportTable.api.link->string_copy(flight->title, LongerText(data.filename, title));
                    if (readDescription && !readDescription(flight->path, flight->description))
                        ImportTable.api.link->table_delete_entry(&g_flights, flight);
                    else if (readDetails && !readDetails(flight->path, flight->details))
                        ImportTable.api.link->table_delete_entry(&g_flights, flight);
                }
            }
            ImportTable.api.link->file_find_close(&search);
        }
    }
    // The second folder checks the title text and ignores reader return codes.
    if (secondFolderId) {
        ImportTable.api.link->resource_string_get(secondFolderId, folder, sizeof(folder));
        if (!ImportTable.api.link->file_find_open(&search, folder, NULL, type)) {
            while (!ImportTable.api.link->file_find_next(search, &data)) {
                FoundFlight* flight = ImportTable.api.link->table_create_entry(&g_flights);
                flight->editable = data.file_writable;
                ImportTable.api.link->file_path_make(flight->path, NULL, folder, data.filename);
                title[0] = '\0';
                if (readTitle) {
                    readTitle(flight->path, title);
                    if (!title[0]) {
                        ImportTable.api.link->table_delete_entry(&g_flights, flight);
                        continue;
                    }
                }
                ImportTable.api.link->string_copy(flight->title, LongerText(data.filename, title));
                if (readDescription)
                    readDescription(flight->path, flight->description);
                if (readDetails)
                    readDetails(flight->path, flight->details);
            }
            ImportTable.api.link->file_find_close(&search);
        }
    }
    total = g_flights.count;
    if (!total)
        return 0;
    *count = total;
    *flights = g_flights.records;
    g_flights.count = 0;
    g_flights.capacity = 0;
    g_flights.growth = 32;
    g_flights.recordSize = sizeof(FoundFlight);
    g_flights.iterationDepth = 0;
    g_flights.hasPendingRemovals = 0;
    g_flights.records = NULL;
    switch (order) {
    case 0:
        break;
    case 1:
        ImportTable.api.link->memory_sort(*flights, *count, sizeof(FoundFlight), CompareTitles);
        break;
    case 2:
        ImportTable.api.link->memory_sort(*flights, *count, sizeof(FoundFlight), ComparePaths);
        break;
    }
    return 1;
}

// Original: UTIL.DLL 0x20aa2840
// FUNCTION: UTIL 0x20aa2840
char* LongerText(char* first, char* second)
{
if(ImportTable.api.link->string_length(first)>ImportTable.api.link->string_length(second))return first;return second;
}

// Original: UTIL.DLL 0x20aa2880
// FUNCTION: UTIL 0x20aa2880
static int CompareTitles(void* first, void* second)
{
    return ImportTable.api.link->string_compare_ignore_case(((FoundFlight*)first)->title, ((FoundFlight*)second)->title);
}

// Original: UTIL.DLL 0x20aa28a0
// FUNCTION: UTIL 0x20aa28a0
static int ComparePaths(void* first, void* second)
{
    return ImportTable.api.link->string_compare_ignore_case(((FoundFlight*)first)->path, ((FoundFlight*)second)->path);
}
