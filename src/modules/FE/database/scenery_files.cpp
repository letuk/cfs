#include "module/assembler.h"
#include "database/database.h"

#pragma pack(push, 1)
// Head of a scenery file (*.BGL). SceneryFile keeps parts of it.
struct SceneryHeader {
    unsigned short worldSet;
    unsigned char sections[0x74]; // +0x02, bounds and section offsets
    unsigned long indexMark; // +0x76
    unsigned char unknown7a[6];
    unsigned char index[0x28]; // +0x80, id and facility name index
};
#pragma pack(pop)
typedef char CheckSceneryHeader[offsetof(SceneryHeader, index) == 0x80 && sizeof(SceneryHeader) == 0xa8 ? 1 : -1];

enum {
    FILES_ADDED = 5,
    EXCLUSIONS_ADDED = 16,
    INDEX_MARK = 0x87654321,
    // World sets that are only loaded while g_loadAllWorldSets is set.
    FIRST_OPTIONAL_WORLD_SET = 1000,
    LAST_OPTIONAL_WORLD_SET = 1999,
    EXCLUSION_AREA = 3,
    EXCLUSION_OBJECT = 4
};

// Size of the exclusion list in bytes.
// GLOBAL: FE 0x20740a21
int g_exclusionsSize;

// Reconstruction helper for the common end of the two functions below.
static bool SelectFile(SceneryArea* area)
{
    g_currentArea = area;
    g_currentFile = &area->files[g_fileIndex];
    g_currentAreaPath = area->path;
    return true;
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x20733412
// FUNCTION: FE 0x20733412
bool NextSceneryFile()
{
    if (g_areaIndex >= g_areaCount)
        return false;

    SceneryArea* area = &g_areas[g_areaIndex];
    ++g_fileIndex;
    while (g_fileIndex >= area->fileCount) {
        if (++g_areaIndex == g_areaCount)
            return false;
        g_fileIndex = 0;
        ++area;
    }
    return SelectFile(area);
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x2073346a
// FUNCTION: FE 0x2073346a
bool SelectSceneryFile()
{
    if (g_areaIndex >= g_areaCount)
        return false;

    SceneryArea* area = &g_areas[g_areaIndex];
    if (g_fileIndex >= area->fileCount)
        return false;
    return SelectFile(area);
}

// Reconstruction helper.
static void ReadHeaderBytes(void* data, unsigned size)
{
    ImportTable.api.link->file_read_abort(g_databaseFile, data, size, &g_bytesRead);
}

// Reconstruction helper. Reads the exclusion section of g_databaseFile: optionally
// an area where this file replaces earlier ones, then single objects.
static void ReadExclusions(SceneryFile* file)
{
    unsigned char* record = &g_record.type;

    ImportTable.api.link->file_position_set_abort(g_databaseFile, file->exclusionSection, POSITION_BEGINNING);
    ReadHeaderBytes(record, 1);
    if (*record == EXCLUSION_AREA) {
        const unsigned size = sizeof(file->exclusionFlags) + sizeof(file->exclusionBounds);
        ReadHeaderBytes(record, size);
        for (int i = size - 1; i >= 0; --i)
            ((unsigned char*)&file->exclusionFlags)[i] = record[i];
        ReadHeaderBytes(record, 1);
    }

    while (*record == EXCLUSION_OBJECT) {
        ReadHeaderBytes(record, sizeof(ObjectExclusion) - 1);
        // Retail bug: this tests the sign of the pointer instead of zero. The list is
        // therefore created by the reallocation below.
        if ((int)g_exclusions < 0) {
            ImportTable.api.link->memory_alloc(1, EXCLUSIONS_ADDED * sizeof(ObjectExclusion), (void**)&g_exclusions, 0);
            g_exclusionCount = 0;
            g_exclusionsSize = EXCLUSIONS_ADDED * sizeof(ObjectExclusion);
        }
        int offset = (unsigned short)(g_exclusionCount * sizeof(ObjectExclusion));
        if (offset >= g_exclusionsSize) {
            int size = g_exclusionsSize + EXCLUSIONS_ADDED * sizeof(ObjectExclusion);
            ImportTable.api.link->memory_realloc(1, size, (void**)&g_exclusions);
            g_exclusionsSize = size;
        }

        // Retail bug: the start of the list is not added to the offset, so that a file
        // with such a record causes an access violation. The copy is also one byte
        // longer than the record.
        ObjectExclusion* exclusion = (ObjectExclusion*)offset;
        exclusion->type = EXCLUSION_OBJECT;
        for (int i = sizeof(ObjectExclusion) - 1; i >= 0; --i)
            (&exclusion->type)[i + 1] = record[i];
        ++g_exclusionCount;
        ReadHeaderBytes(record, 1);
    }
}

// Reconstruction helper. Appends the opened file to an area if its world set is
// active.
static bool AppendSceneryFile(SceneryArea* area, char* name)
{
    FS6API* api = ImportTable.api.link;
    const SceneryHeader& header = (const SceneryHeader&)g_record;
    const unsigned added = FILES_ADDED * sizeof(SceneryFile);

    for (const unsigned short* worldSet = ImportTable.global.state->world_set_id; *worldSet != header.worldSet; ++worldSet) {
        if (*worldSet == 0)
            return false;
    }
    if (header.worldSet == 0)
        return false;
    if (!g_loadAllWorldSets && header.worldSet >= FIRST_OPTIONAL_WORLD_SET &&
        header.worldSet <= LAST_OPTIONAL_WORLD_SET)
        return false;

    if (!area->files) {
        api->memory_alloc(1, added, (void**)&area->files, 1);
        area->filesSize = added;
    }
    const unsigned offset = area->fileCount * sizeof(SceneryFile);
    if (offset >= area->filesSize) {
        area->filesSize += added;
        api->memory_realloc(1, area->filesSize, (void**)&area->files);
        api->memory_set((char*)area->files + area->filesSize - added, 0, added);
    }

    SceneryFile* file = &area->files[area->fileCount++];
    api->string_copy(file->name, name);
    api->memory_copy(&file->bounds, (void*)header.sections, sizeof(header.sections));
    if (header.indexMark == INDEX_MARK) {
        api->memory_copy(&file->id, (void*)header.index, sizeof(header.index));
        ++g_indexedFileCount;
    }
    file->exclusionFlags = 0;
    if (file->exclusionSection)
        ReadExclusions(file);
    return true;
}

// Reads the head of a scenery file and adds it to an area. The result is 0 if the
// area is unknown or inactive or if the file belongs to another world set.
// Retail is hand-written assembly.
// Original: FE.DLL 0x207334b8
// FUNCTION: FE 0x207334b8
int AddSceneryFile(unsigned area, char* name)
{
    FS6API* api = ImportTable.api.link;
    int result = 0;

    EnterCriticalSection(&g_databaseLock);
    AFILE* previousFile = g_databaseFile;
    if (area < g_areaCount && g_areas[area].path) {
        api->file_path_make(g_path, 0, g_areas[area].path, g_sceneryDirectory);
        api->file_path_make(g_path, 0, g_path, name);
        api->file_open_abort(&g_databaseFile, g_path, TYPE_BGL, OPEN_READ);
        ReadHeaderBytes(&g_record, sizeof(SceneryHeader));
        if (AppendSceneryFile(&g_areas[area], name))
            result = 1;
        api->file_close_abort(g_databaseFile);
        g_databaseFile = 0;
    }
    g_databaseFile = previousFile;
    LeaveCriticalSection(&g_databaseLock);
    return result;
}

// Removes a file from an area. A scan that is reading the file continues with the
// next one.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20733a96
// FUNCTION: FE 0x20733a96
void RemoveSceneryFile(unsigned area, char* name)
{
    FS6API* api = ImportTable.api.link;

    EnterCriticalSection(&g_databaseLock);
    SceneryArea* entry = &g_areas[area];
    const unsigned count = entry->fileCount;
    SceneryFile* file = entry->files;
    for (unsigned i = 0; i != count; ++i, ++file) {
        if (api->string_compare(file->name, name) != 0)
            continue;

        if (area == g_scanArea) {
            if (i < g_scanFile) {
                --g_scanFile;
            } else if (i == g_scanFile) {
                g_scanFileValid = 0;
                g_scanInterrupted = 1;
            }
        }
        const unsigned following = count - i - 1;
        if (following)
            api->memory_copy(file, file + 1, following * sizeof(SceneryFile));
        api->memory_set(file + following, 0, sizeof(SceneryFile));
        --entry->fileCount;
        break;
    }
    LeaveCriticalSection(&g_databaseLock);
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x20733bf5
// FUNCTION: FE 0x20733bf5
int FindAreaByPath(char* path)
{
    const SceneryArea* area = g_areas;

    for (unsigned i = 0; i != g_areaCount; ++i, ++area) {
        if (area->path && ImportTable.api.link->string_compare_ignore_case(area->path, path) == 0)
            return i;
    }
    return -1;
}
