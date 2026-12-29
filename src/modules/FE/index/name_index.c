#include "database/database.h"
#include "library/library.h"
#include <math.h>

// GLOBAL: FE 0x20745cf0
int g_indexedFileCount;

typedef struct FileCursor {
    int area;
    unsigned file;
} FileCursor;

typedef struct RecordHeader {
    int type;
    unsigned size;
} RecordHeader;

typedef struct FacilityGroup {
    RecordHeader header;
    int type;
    int unknown0c;
} FacilityGroup;

typedef struct NameIndex {
    RecordHeader header;
    WORD language;
} NameIndex;

enum { GROUP = 1, NAME_INDEX = 0x30001 };

static SceneryFile* NextIndexedFile(FileCursor* cursor);
static void FindIndexedFile(GUID* id, SceneryFile** file, char* path);
static int FindChildRecord(AFILE* file, int type, RecordHeader* header);

// Original: FE.DLL 0x2073c960
// FUNCTION: FE 0x2073c960
void ReleaseLibrary(void)
{
    ImportTable.api.link->table_deinit(g_areaTable);
    ImportTable.api.link->table_deinit(g_boosterTable);
}

// Original: FE.DLL 0x2073c990
// FUNCTION: FE 0x2073c990
int GetIndexedFiles(GUID** ids, unsigned* count)
{
    SceneryFile* file;
    FileCursor cursor;
    *ids = NULL;
    *count = 0;
    if (!g_indexedFileCount)
        return 1;

    cursor.area = 0;
    cursor.file = -1;
    EnterCriticalSection(&g_databaseLock);
    ImportTable.api.link->memory_alloc(1, g_indexedFileCount * sizeof(GUID), (void**)ids, 0);
    while ((file = NextIndexedFile(&cursor)) != NULL)
        ImportTable.api.link->memory_copy(&(*ids)[(*count)++], &file->id, sizeof(GUID));
    if (!*count)
        ImportTable.api.link->memory_free((void**)ids);
    LeaveCriticalSection(&g_databaseLock);
    return 1;
}

// Original: FE.DLL 0x2073ca60
// FUNCTION: FE 0x2073ca60
int ReadFacilityNameIndex(GUID* id, void** index)
{
    SceneryFile* file;
    char path[MAX_PATH];
    AFILE* stream;
    int type;
    unsigned size, i;
    WORD language;
    NameIndex** entry;
    NameIndex** names;
    int reading = 1;
    RecordTable table;

    *index = NULL;
    table.count = 0;
    table.capacity = 0;
    table.growth = 32;
    table.recordSize = sizeof(NameIndex*);
    table.iterationDepth = 0;
    table.hasPendingRemovals = 0;
    table.records = NULL;
    FindIndexedFile(id, &file, path);
    if (file && file->nameIndex) {
        ImportTable.api.link->file_open_abort(&stream, path, TYPE_BGL, OPEN_READ);
        ImportTable.api.link->file_position_set_abort(stream, file->nameIndex, POSITION_BEGINNING);
        do {
            ImportTable.api.link->file_read_abort(stream, &type, sizeof(type), NULL);
            if (type == NAME_INDEX) {
                ImportTable.api.link->file_read_abort(stream, &size, sizeof(size), NULL);
                entry = ImportTable.api.link->table_create_entry(&table);
                ImportTable.api.link->memory_alloc(1, size + sizeof(RecordHeader), (void**)entry, 0);
                (*entry)->header.type = NAME_INDEX;
                (*entry)->header.size = size;
                ImportTable.api.link->file_read_abort(stream, &(*entry)->language, size, NULL);
            } else {
                reading = 0;
            }
        } while (reading);
        ImportTable.api.link->file_close_abort(stream);

        language = (WORD)ImportTable.global.state->language_locale_id;
        names = table.records;
        for (i = table.count; i > 0;) {
            WORD candidate = names[--i]->language;

            if (PRIMARYLANGID(language) == PRIMARYLANGID(candidate) && SUBLANGID(language) == SUBLANGID(candidate)) {
                *index = names[i];
                ImportTable.api.link->table_delete_entry(&table, &names[i]);
                goto found;
            }
        }
        for (i = table.count; i > 0;) {
            WORD candidate = names[--i]->language;

            if (PRIMARYLANGID(candidate) == PRIMARYLANGID(language)) {
                *index = names[i];
                ImportTable.api.link->table_delete_entry(&table, &names[i]);
                goto found;
            }
        }
        for (i = table.count; i > 0;) {
            WORD candidate = names[--i]->language;

            if (PRIMARYLANGID(candidate) == LANG_ENGLISH && SUBLANGID(candidate) == SUBLANG_ENGLISH_US) {
                *index = names[i];
                ImportTable.api.link->table_delete_entry(&table, &names[i]);
                goto found;
            }
        }
    }
found:
    names = table.records;
    for (i = table.count; i > 0;)
        ImportTable.api.link->memory_free((void**)&names[--i]);
    ImportTable.api.link->table_deinit(&table);
    return 1;
}

// Original: FE.DLL 0x2073cd20
// FUNCTION: FE 0x2073cd20
int ReadFacilityRecords(GUID* id, unsigned offset, int type, void** records, unsigned* size)
{
    SceneryFile* file;
    char path[MAX_PATH];
    AFILE* stream;
    FacilityGroup group;
    RecordHeader record;
    unsigned used = 0;
    int success = 0;

    *records = NULL;
    *size = 0;
    FindIndexedFile(id, &file, path);
    if (!file)
        return 0;
    ImportTable.api.link->file_open_abort(&stream, path, TYPE_BGL, OPEN_READ);
    ImportTable.api.link->file_position_set_abort(stream, offset, POSITION_BEGINNING);
    ImportTable.api.link->file_read_abort(stream, &group, sizeof(group), NULL);
    if (group.header.type == GROUP) {
        success = 1;
        ImportTable.api.link->memory_alloc(1, 0, records, 0);
        while (FindChildRecord(stream, type, &record)) {
            unsigned next = record.size + used + sizeof(record);
            int* data;

            ImportTable.api.link->memory_realloc(1, next, records);
            data = (int*)((char*)*records + used);
            *data++ = type;
            *data++ = record.size;
            used = next;
            ImportTable.api.link->file_read_abort(stream, data, record.size, NULL);
        }
        if (!used) {
            ImportTable.api.link->memory_free(records);
            success = 1;
        }
    }
    ImportTable.api.link->file_close_abort(stream);
    *size = used;
    return success;
}

// Original: FE.DLL 0x2073ce90
// FUNCTION: FE 0x2073ce90
int ReadFacilityGroup(GUID* id, unsigned offset, int type, void** records, unsigned* size)
{
    SceneryFile* file;
    char path[MAX_PATH];
    AFILE* stream;
    FacilityGroup group;
    unsigned bytes;
    *records = NULL;
    *size = 0;
    bytes = 0;
    FindIndexedFile(id, &file, path);
    if (file) {
        ImportTable.api.link->file_open_abort(&stream, path, TYPE_BGL, OPEN_READ);
        ImportTable.api.link->file_position_set_abort(stream, offset, POSITION_BEGINNING);
        ImportTable.api.link->file_read_abort(stream, &group, sizeof(group), NULL);
        if (group.header.type == GROUP && (type == -1 || group.type == type)) {
            FacilityGroup* dest;
            bytes = group.header.size + sizeof(group);
            ImportTable.api.link->memory_alloc(1, bytes, records, 0);
            dest = *records;
            ImportTable.api.link->memory_copy(dest, &group, sizeof(group));
            ImportTable.api.link->file_read_abort(stream, dest + 1, group.header.size, NULL);
        }
        ImportTable.api.link->file_close_abort(stream);
        *size = bytes;
    }
    return 0; // Retail reports the byte count but always returns zero.
}

// Original: FE.DLL 0x2073cfb0
// FUNCTION: FE 0x2073cfb0
static SceneryFile* NextIndexedFile(FileCursor* cursor)
{
    SceneryFile* result;
    EnterCriticalSection(&g_databaseLock);
    result = NULL;
    while (cursor->area < (int)g_areaCount) {
        if (++cursor->file >= g_areas[cursor->area].fileCount) {
            cursor->file = -1;
            ++cursor->area;
        } else {
            SceneryFile* file = &g_areas[cursor->area].files[cursor->file];
            if (file->nameIndex) {
                result = file;
                break;
            }
        }
    }
    LeaveCriticalSection(&g_databaseLock);
    return result;
}

// Original: FE.DLL 0x2073d050
// FUNCTION: FE 0x2073d050
static void FindIndexedFile(GUID* id, SceneryFile** file, char* path)
{
    FileCursor cursor;
    SceneryFile* current;
    *file = NULL;
    cursor.area = 0;
    cursor.file = -1;
    EnterCriticalSection(&g_databaseLock);
    while ((current = NextIndexedFile(&cursor)) != NULL) {
        if (!ImportTable.api.link->memory_compare(&current->id, id, sizeof(GUID))) {
            *file = current;
            if (path) {
                ImportTable.api.link->file_path_make(path, NULL, g_areas[cursor.area].path, g_sceneryDirectory);
                ImportTable.api.link->file_path_make(path, NULL, path, current->name);
            }
            break;
        }
    }
    LeaveCriticalSection(&g_databaseLock);
}

// Original: FE.DLL 0x2073d130
// FUNCTION: FE 0x2073d130
static int FindChildRecord(AFILE* file, int type, RecordHeader* header)
{
    for (;;) {
        ImportTable.api.link->file_read_abort(file, header, sizeof(*header), NULL);
        if (header->type == type)
            return 1;
        if (!header->type)
            return 0;
        ImportTable.api.link->file_position_set_abort(file, header->size, POSITION_CURRENT);
    }
}

// Original: FE.DLL 0x2073d1a0
// FUNCTION: FE 0x2073d1a0
int MapIndexedFile(GUID* id, void** data, unsigned long* size)
{
    SceneryFile* file;
    char path[MAX_PATH];
    int success;
    *data = NULL;
    *size = 0;
    success = 0;
    FindIndexedFile(id, &file, path);
    if (!file)
        return 0;
    if (!ImportTable.api.link->file_memory_map(path, TYPE_BGL, OPEN_READ, data, size))
        success = 1;
    return success;
}

// Original: FE.DLL 0x2073d220
// FUNCTION: FE 0x2073d220
int UnmapIndexedFile(void** data)
{
    int success = 0;
    if (!ImportTable.api.link->file_memory_unmap(data))
        success = 1;
    return success;
}
