#include "library/library.h"
#include "module/imports.h"

int MakeBoosterInfoPath(char* result, char* path);
int RemoveSceneryDirectory(char* result, char* path);
int IsAllFilesName(char* name);
int WriteWorldOffset(AFILE* file, unsigned short member, unsigned short* offset);
int MakeAreaPath(char* result, char* path);
int InsertSceneryDirectory(char* result, char* path);
int ReadWorldString(AFILE* file, char* text);
int HasWorldRecord(AFILE* file);

// Only the size is known.
struct FINDDATA {
    char unknown00[0x110];
};

typedef struct WorldString {
    char text[256];
} WorldString;

// GLOBAL: FE 0x20743300
static RecordTable s_stringRecords = { 0, 0, 32, sizeof(WorldString) };
// GLOBAL: FE 0x20743320
static RecordTable s_areaRecords = { 0, 0, 32, sizeof(LibraryArea) };
// GLOBAL: FE 0x20743340
static RecordTable s_boosterRecords = { 0, 0, 32, sizeof(LibraryBooster) };
// GLOBAL: FE 0x2074335c
RecordTable* g_stringTable = &s_stringRecords;
// GLOBAL: FE 0x20743360
RecordTable* g_areaTable = &s_areaRecords;
// GLOBAL: FE 0x20743364
RecordTable* g_boosterTable = &s_boosterRecords;

// GLOBAL: FE 0x20744f78
static WorldString s_string;
// GLOBAL: FE 0x20745078
static LibraryArea s_area;
// GLOBAL: FE 0x20745288
static WorldFileHeader s_header;
// GLOBAL: FE 0x20745298
static LibraryBooster s_booster;

// GLOBAL: FE 0x207456ac
static unsigned char s_endOfRecords;
// GLOBAL: FE 0x207456b0
static char s_applicationDrive[256]; // "=:"
// GLOBAL: FE 0x207457b0
static char s_applicationDirectory[261]; // "\\=\\"
// GLOBAL: FE 0x207458b8
static char s_boosterInfoName[256];
// GLOBAL: FE 0x207459b8
static char s_sceneryName[261];
// GLOBAL: FE 0x20745ac0
static char s_textureName[261];
// GLOBAL: FE 0x20745bc8
static char s_sceneryExtension[256];
// GLOBAL: FE 0x20745cc8
void* g_worldPrefix;
// GLOBAL: FE 0x20745ccc
unsigned long g_worldPrefixSize;
// GLOBAL: FE 0x20745cd0
void* g_worldSets;
// GLOBAL: FE 0x20745cd4
unsigned long g_worldSetSize;
typedef struct WorldHeaderReserve {
    unsigned long unknown[4];
} WorldHeaderReserve;

// GLOBAL: FE 0x20745cd8
static WorldHeaderReserve s_reserved;
// GLOBAL: FE 0x20745e00
WorldFileHeader g_worldHeader;
// GLOBAL: FE 0x20745e20
char g_worldDescription[256];
// GLOBAL: FE 0x20745f20
char g_worldTitle[256];

// Original: FE.DLL 0x2073a410
// FUNCTION: FE 0x2073a410
int LoadLibraryStrings(void)
{
    ImportTable.api.link->resource_string_get(0x9015, s_applicationDrive, sizeof(s_applicationDrive));
    ImportTable.api.link->resource_string_get(0x9016, s_applicationDirectory, 260);
    ImportTable.api.link->resource_string_get(0x9017, s_boosterInfoName, sizeof(s_boosterInfoName));
    ImportTable.api.link->resource_string_get(0x9003, s_sceneryName, 260);
    ImportTable.api.link->resource_string_get(0x9006, s_textureName, 260);
    ImportTable.api.link->resource_string_get(0x9019, s_sceneryExtension, sizeof(s_sceneryExtension));
    return 0;
}

// Original: FE.DLL 0x2073a4c0
// FUNCTION: FE 0x2073a4c0
int ReadWorldFileHeader(AFILE* file, WorldFileHeader** header)
{
    unsigned long bytes;
    char reserved[16];

    if (ImportTable.api.link->file_read(file, &s_header.fileSize, 2, &bytes))
        return -1;
    if (ImportTable.api.link->file_read(file, &s_header.unknown02, 2, &bytes))
        return -1;
    if (ImportTable.api.link->file_read(file, &s_header.titleOffset, 2, &bytes))
        return -1;
    if (ImportTable.api.link->file_read(file, &s_header.descriptionOffset, 2, &bytes))
        return -1;
    if (ImportTable.api.link->file_read(file, &s_header.worldSetOffset, 2, &bytes))
        return -1;
    if (ImportTable.api.link->file_read(file, &s_header.areaOffset, 2, &bytes))
        return -1;
    if (ImportTable.api.link->file_read(file, &s_header.boosterOffset, 2, &bytes))
        return -1;
    if (ImportTable.api.link->file_read(file, &s_header.unknown0e, 2, &bytes))
        return -1;
    if (ImportTable.api.link->file_read(file, reserved, sizeof(reserved), &bytes))
        return -1;

    *header = &s_header;
    return 0;
}

// Original: FE.DLL 0x2073a640
// FUNCTION: FE 0x2073a640
int WriteWorldFileHeader(AFILE* file, WorldFileHeader* header)
{
    unsigned long bytes;
    WorldHeaderReserve reserved = s_reserved;

    if (ImportTable.api.link->file_position_set(file, 0, POSITION_BEGINNING))
        return -1;
    if (ImportTable.api.link->file_write(file, &header->fileSize, 2, &bytes))
        return -1;
    if (ImportTable.api.link->file_write(file, &header->unknown02, 2, &bytes))
        return -1;
    if (ImportTable.api.link->file_write(file, &header->titleOffset, 2, &bytes))
        return -1;
    if (ImportTable.api.link->file_write(file, &header->descriptionOffset, 2, &bytes))
        return -1;
    if (ImportTable.api.link->file_write(file, &header->worldSetOffset, 2, &bytes))
        return -1;
    if (ImportTable.api.link->file_write(file, &header->areaOffset, 2, &bytes))
        return -1;
    if (ImportTable.api.link->file_write(file, &header->boosterOffset, 2, &bytes))
        return -1;
    if (ImportTable.api.link->file_write(file, &header->unknown0e, 2, &bytes))
        return -1;
    return ImportTable.api.link->file_write(file, &reserved, sizeof(reserved), &bytes) ? -1 : 0;
}

// Original: FE.DLL 0x2073a7f0
// FUNCTION: FE 0x2073a7f0
int ReadWorldTitle(AFILE* file, const WorldFileHeader* header, char* text)
{
    if (ImportTable.api.link->file_position_set(file, header->titleOffset, POSITION_BEGINNING))
        return -1;
    return ReadWorldString(file, text) ? -1 : 0;
}

// Original: FE.DLL 0x2073a830
// FUNCTION: FE 0x2073a830
int WriteWorldTitle(AFILE* file, char* title)
{
    unsigned long position, bytes;
    unsigned short offset;

    if (ImportTable.api.link->file_position_get(file, &position))
        return -1;
    offset = (unsigned short)position;
    if (WriteWorldOffset(file, offsetof(WorldFileHeader, titleOffset), &offset))
        return -1;
    return ImportTable.api.link->file_write(file, title, ImportTable.api.link->string_length(title) + 1, &bytes) ? -1 : 0;
}

// Original: FE.DLL 0x2073a8b0
// FUNCTION: FE 0x2073a8b0
int ReadWorldDescription(AFILE* file, const WorldFileHeader* header, char* text)
{
    if (ImportTable.api.link->file_position_set(file, header->descriptionOffset, POSITION_BEGINNING))
        return -1;
    return ReadWorldString(file, text) ? -1 : 0;
}

// The description always takes 256 bytes, so an editor can replace it in place.
// Original: FE.DLL 0x2073a8f0
// FUNCTION: FE 0x2073a8f0
int WriteWorldDescription(AFILE* file, char* description)
{
    void* buffer;
    unsigned long position, bytes;
    unsigned short offset;

    if (ImportTable.api.link->memory_alloc(5, 256, &buffer, 1))
        return -1;
    ImportTable.api.link->string_copy(buffer, description);
    if (ImportTable.api.link->file_position_get(file, &position))
        return -1;
    offset = (unsigned short)position;
    if (WriteWorldOffset(file, offsetof(WorldFileHeader, descriptionOffset), &offset))
        return -1;
    if (ImportTable.api.link->file_write(file, buffer, 256, &bytes))
        return -1;
    return ImportTable.api.link->memory_free(&buffer) ? -1 : 0;
}

int ReadStringRecord(AFILE* file, const WorldFileHeader* header, WorldString** record);

// Original: FE.DLL 0x2073a9c0
// FUNCTION: FE 0x2073a9c0
int ReadStringRecords(AFILE* file, const WorldFileHeader* header)
{
    WorldString* record = NULL;

    ImportTable.api.link->table_delete_all(&s_stringRecords);
    if (ImportTable.api.link->file_position_set(file, 0, POSITION_BEGINNING))
        return -1;

    do {
        WorldString* entry;
        if (ReadStringRecord(file, &s_header, &record))
            return -1;
        if (!record)
            break;
        entry = ImportTable.api.link->table_create_entry(g_stringTable);
        ImportTable.api.link->memory_copy(entry, record, sizeof(*record));
    } while (record);
    return 0;
}

// Original: FE.DLL 0x2073aa70
// FUNCTION: FE 0x2073aa70
int ReadStringRecord(AFILE* file, const WorldFileHeader* header, WorldString** record)
{
    unsigned long position, bytes;
    unsigned char marker;

    if (ImportTable.api.link->file_position_get(file, &position))
        return -1;
    if (position < header->unknown0e) {
        if (ImportTable.api.link->file_position_set(file, header->unknown0e, POSITION_BEGINNING))
            return -1;
    }
    if (!HasWorldRecord(file)) {
        *record = NULL;
        return 0;
    }

    if (ImportTable.api.link->file_read(file, &marker, 1, &bytes))
        return -1;
    if (ReadWorldString(file, s_string.text))
        return -1;

    *record = &s_string;
    return 0;
}

int WriteStringRecord(AFILE* file, WorldString* record);

// Original: FE.DLL 0x2073ab40
// FUNCTION: FE 0x2073ab40
int WriteStringRecords(AFILE* file, RecordTable* table)
{
    unsigned count = table->count;
    WorldString* record = table->records;
    unsigned i = 0;
    unsigned long position, bytes;
    unsigned short offset;

    if (ImportTable.api.link->file_position_get(file, &position))
        return -1;
    offset = (unsigned short)position;
    if (WriteWorldOffset(file, offsetof(WorldFileHeader, unknown0e), &offset))
        return -1;
    for (; i < count; ++i, ++record) {
        if (WriteStringRecord(file, record))
            return -1;
    }
    return ImportTable.api.link->file_write(file, &s_endOfRecords, 1, &bytes);
}

// Original: FE.DLL 0x2073abe0
// FUNCTION: FE 0x2073abe0
int WriteStringRecord(AFILE* file, WorldString* record)
{
    unsigned char marker = 1;
    unsigned long bytes;

    if (ImportTable.api.link->file_write(file, &marker, 1, &bytes))
        return -1;
    return ImportTable.api.link->file_write(file, record->text, ImportTable.api.link->string_length(record->text) + 1, &bytes) ? -1 : 0;
}

int ReadAreaRecord(AFILE* file, const WorldFileHeader* header, LibraryArea** record);

// Original: FE.DLL 0x2073ac50
// FUNCTION: FE 0x2073ac50
int ReadAreaRecords(AFILE* file, const WorldFileHeader* header)
{
    LibraryArea* record = NULL;

    ImportTable.api.link->table_delete_all(&s_areaRecords);
    if (ImportTable.api.link->file_position_set(file, 0, POSITION_BEGINNING))
        return -1;

    do {
        LibraryArea* entry;
        if (ReadAreaRecord(file, &s_header, &record))
            return -1;
        if (!record)
            break;
        entry = ImportTable.api.link->table_create_entry(g_areaTable);
        ImportTable.api.link->memory_copy(entry, record, sizeof(*record));
    } while (record);
    return 0;
}

// Original: FE.DLL 0x2073ad00
// FUNCTION: FE 0x2073ad00
int ReadAreaRecord(AFILE* file, const WorldFileHeader* header, LibraryArea** record)
{
    unsigned long bytes, position;
    unsigned char marker;

    if (ImportTable.api.link->file_position_get(file, &position))
        return -1;
    if (position < header->areaOffset) {
        if (ImportTable.api.link->file_position_set(file, header->areaOffset, POSITION_BEGINNING))
            return -1;
    }
    if (!HasWorldRecord(file)) {
        *record = NULL;
        return 0;
    }

    if (ImportTable.api.link->file_read(file, &marker, 1, &bytes))
        return -1;
    if (ImportTable.api.link->file_read(file, &s_area.type, 1, &bytes))
        return -1;
    if (ImportTable.api.link->file_read(file, &s_area.flags, 1, &bytes))
        return -1;
    if (ReadWorldString(file, s_area.path))
        return -1;
    if (InsertSceneryDirectory(s_area.path, s_area.path))
        return -1;
    if (ReadWorldString(file, s_area.title))
        return -1;

    *record = &s_area;
    return 0;
}

int WriteAreaRecord(AFILE* file, LibraryArea* record);

// Original: FE.DLL 0x2073ae50
// FUNCTION: FE 0x2073ae50
int WriteAreaRecords(AFILE* file, RecordTable* table)
{
    unsigned count = table->count;
    LibraryArea* record = table->records;
    unsigned i = 0;
    unsigned long position, bytes;
    unsigned short offset;

    if (ImportTable.api.link->file_position_get(file, &position))
        return -1;
    offset = (unsigned short)position;
    if (WriteWorldOffset(file, offsetof(WorldFileHeader, areaOffset), &offset))
        return -1;
    for (; i < count; ++i, ++record) {
        if (WriteAreaRecord(file, record))
            return -1;
    }
    return ImportTable.api.link->file_write(file, &s_endOfRecords, 1, &bytes);
}

// Original: FE.DLL 0x2073aef0
// FUNCTION: FE 0x2073aef0
int WriteAreaRecord(AFILE* file, LibraryArea* record)
{
    unsigned char marker = 1;
    unsigned long bytes;

    if (ImportTable.api.link->file_write(file, &marker, 1, &bytes))
        return -1;
    if (ImportTable.api.link->file_write(file, &record->type, 1, &bytes))
        return -1;
    if (ImportTable.api.link->file_write(file, &record->flags, 1, &bytes))
        return -1;
    if (RemoveSceneryDirectory(record->path, record->path))
        return -1;
    if (ImportTable.api.link->file_write(file, record->path, ImportTable.api.link->string_length(record->path) + 1, &bytes))
        return -1;
    return ImportTable.api.link->file_write(file, record->title, ImportTable.api.link->string_length(record->title) + 1, &bytes) ? -1 : 0;
}

int ReadBoosterRecord(AFILE* file, const WorldFileHeader* header, LibraryBooster** record);

// Original: FE.DLL 0x2073aff0
// FUNCTION: FE 0x2073aff0
int ReadBoosterRecords(AFILE* file, const WorldFileHeader* header)
{
    LibraryBooster* record = NULL;

    ImportTable.api.link->table_delete_all(&s_boosterRecords);
    if (ImportTable.api.link->file_position_set(file, 0, POSITION_BEGINNING))
        return -1;

    do {
        LibraryBooster* entry;
        if (ReadBoosterRecord(file, &s_header, &record))
            return -1;
        if (!record)
            break;
        entry = ImportTable.api.link->table_create_entry(g_boosterTable);
        ImportTable.api.link->memory_copy(entry, record, sizeof(*record));
    } while (record);
    return 0;
}

// Original: FE.DLL 0x2073b0a0
// FUNCTION: FE 0x2073b0a0
int ReadBoosterRecord(AFILE* file, const WorldFileHeader* header, LibraryBooster** record)
{
    unsigned long bytes, position;
    unsigned char marker;

    if (ImportTable.api.link->file_position_get(file, &position))
        return -1;
    if (position < header->boosterOffset) {
        if (ImportTable.api.link->file_position_set(file, header->boosterOffset, POSITION_BEGINNING))
            return -1;
    }
    if (!HasWorldRecord(file)) {
        *record = NULL;
        return 0;
    }

    if (ImportTable.api.link->file_read(file, &marker, 1, &bytes))
        return -1;
    if (ImportTable.api.link->file_read(file, &s_booster.unknown200, 1, &bytes))
        return -1;
    if (ImportTable.api.link->file_read(file, &s_booster.cacheSize, 2, &bytes))
        return -1;
    if (ImportTable.api.link->file_read(file, &s_booster.flushPolicy, 1, &bytes))
        return -1;
    if (ImportTable.api.link->file_read(file, &s_booster.active, 1, &bytes))
        return -1;
    if (ReadWorldString(file, s_booster.sourcePath))
        return -1;
    if (ReadWorldString(file, s_booster.cachePath))
        return -1;

    if (ReadBoosterInformation(s_booster.cachePath, s_booster.title, s_booster.description,
                               &s_booster.recommendedSize)) {
        ImportTable.api.link->string_copy(s_booster.title, s_booster.sourcePath);
        ImportTable.api.link->resource_string_get(0xf448, s_booster.description, sizeof(s_booster.description));
        s_booster.recommendedSize = 1000;
    }

    *record = &s_booster;
    return 0;
}

int WriteBoosterRecord(AFILE* file, LibraryBooster* record);

// Original: FE.DLL 0x2073b270
// FUNCTION: FE 0x2073b270
int WriteBoosterRecords(AFILE* file, RecordTable* table)
{
    unsigned count = table->count;
    LibraryBooster* record = table->records;
    unsigned i = 0;
    unsigned long position, bytes;
    unsigned short offset;

    if (ImportTable.api.link->file_position_get(file, &position))
        return -1;
    offset = (unsigned short)position;
    if (WriteWorldOffset(file, offsetof(WorldFileHeader, boosterOffset), &offset))
        return -1;
    for (; i < count; ++i, ++record) {
        if (WriteBoosterRecord(file, record))
            return -1;
    }
    return ImportTable.api.link->file_write(file, &s_endOfRecords, 1, &bytes);
}

// Original: FE.DLL 0x2073b310
// FUNCTION: FE 0x2073b310
int WriteBoosterRecord(AFILE* file, LibraryBooster* record)
{
    unsigned char marker = 1;
    unsigned long bytes;

    if (ImportTable.api.link->file_write(file, &marker, 1, &bytes))
        return -1;
    if (ImportTable.api.link->file_write(file, &record->unknown200, 1, &bytes))
        return -1;
    if (ImportTable.api.link->file_write(file, &record->cacheSize, 2, &bytes))
        return -1;
    if (ImportTable.api.link->file_write(file, &record->flushPolicy, 1, &bytes))
        return -1;
    if (ImportTable.api.link->file_write(file, &record->active, 1, &bytes))
        return -1;
    if (ImportTable.api.link->file_write(file, record->sourcePath, ImportTable.api.link->string_length(record->sourcePath) + 1, &bytes))
        return -1;
    return ImportTable.api.link->file_write(file, record->cachePath, ImportTable.api.link->string_length(record->cachePath) + 1, &bytes) ? -1 : 0;
}

// Preserve the bytes between the reserved header space and the title.
// Original: FE.DLL 0x2073b460
// FUNCTION: FE 0x2073b460
int ReadWorldPrefix(AFILE* file, const WorldFileHeader* header)
{
    unsigned long position, bytes;

    if (g_worldPrefix) {
        g_worldPrefixSize = 0;
        if (ImportTable.api.link->memory_free(&g_worldPrefix))
            return -1;
    }
    if (ImportTable.api.link->file_position_get(file, &position))
        return -1;
    g_worldPrefixSize = g_worldHeader.titleOffset - position;
    if (ImportTable.api.link->memory_alloc(5, g_worldPrefixSize, &g_worldPrefix, 1))
        return -1;
    return ImportTable.api.link->file_read(file, g_worldPrefix, g_worldPrefixSize, &bytes) ? -1 : 0;
}

// Original: FE.DLL 0x2073b520
// FUNCTION: FE 0x2073b520
int WriteWorldPrefix(AFILE* file)
{
    unsigned long bytes;

    return ImportTable.api.link->file_write(file, g_worldPrefix, g_worldPrefixSize, &bytes) ? -1 : 0;
}

// Original: FE.DLL 0x2073b550
// FUNCTION: FE 0x2073b550
int ReadWorldSets(AFILE* file, const WorldFileHeader* header)
{
    unsigned count = 0;
    unsigned short set;
    unsigned long bytes;

    if (g_worldSets) {
        g_worldSetSize = 0;
        if (ImportTable.api.link->memory_free(&g_worldSets))
            return -1;
    }
    if (ImportTable.api.link->file_position_set(file, g_worldHeader.worldSetOffset, POSITION_BEGINNING))
        return -1;
    do {
        if (ImportTable.api.link->file_read(file, &set, sizeof(set), &bytes))
            return -1;
        ++count;
    } while (set);

    if (ImportTable.api.link->memory_alloc(5, count * sizeof(set), &g_worldSets, 1))
        return -1;
    g_worldSetSize = count * sizeof(set);
    if (ImportTable.api.link->file_position_set(file, g_worldHeader.worldSetOffset, POSITION_BEGINNING))
        return -1;
    return ImportTable.api.link->file_read(file, g_worldSets, g_worldSetSize, &bytes) ? -1 : 0;
}

// Original: FE.DLL 0x2073b690
// FUNCTION: FE 0x2073b690
int WriteWorldSets(AFILE* file)
{
    unsigned long position, bytes;
    unsigned short offset;

    if (ImportTable.api.link->file_position_get(file, &position))
        return -1;
    offset = (unsigned short)position;
    if (ImportTable.api.link->file_write(file, g_worldSets, g_worldSetSize, &bytes))
        return -1;
    return WriteWorldOffset(file, offsetof(WorldFileHeader, worldSetOffset), &offset) ? -1 : 0;
}

// Original: FE.DLL 0x2073b710
// FUNCTION: FE 0x2073b710
int ReadWorldFile(AFILE* file)
{
    WorldFileHeader* header = NULL;

    if (ReadWorldFileHeader(file, &header))
        return -1;
    if (!header)
        return -1;
    if (ImportTable.api.link->memory_copy(&g_worldHeader, &s_header, sizeof(g_worldHeader)))
        return -1;
    if (ReadWorldPrefix(file, &g_worldHeader))
        return -1;
    if (ReadWorldTitle(file, &g_worldHeader, g_worldTitle))
        return -1;
    if (ReadWorldDescription(file, &g_worldHeader, g_worldDescription))
        return -1;
    if (ReadWorldSets(file, &g_worldHeader))
        return -1;
    if (ReadStringRecords(file, &g_worldHeader))
        return -1;
    if (ReadAreaRecords(file, &g_worldHeader))
        return -1;
    return ReadBoosterRecords(file, &g_worldHeader);
}

// Original: FE.DLL 0x2073b810
// FUNCTION: FE 0x2073b810
int WriteWorldFile(AFILE* file)
{
    unsigned long position;

    if (!g_worldSets || !g_worldPrefix)
        return -1;
    if (WriteWorldFileHeader(file, &g_worldHeader))
        return -1;
    if (WriteWorldPrefix(file))
        return -1;
    if (WriteWorldTitle(file, g_worldTitle))
        return -1;
    if (WriteWorldDescription(file, g_worldDescription))
        return -1;
    if (WriteWorldSets(file))
        return -1;
    if (WriteStringRecords(file, g_stringTable))
        return -1;
    if (WriteAreaRecords(file, g_areaTable))
        return -1;
    if (WriteBoosterRecords(file, g_boosterTable))
        return -1;
    if (ImportTable.api.link->file_position_get(file, &position))
        return -1;
    if (WriteWorldOffset(file, offsetof(WorldFileHeader, fileSize), (unsigned short*)&position))
        return -1;
    return ImportTable.api.link->file_size_set(file, position) ? -1 : 0;
}

// Original: FE.DLL 0x2073b900
// FUNCTION: FE 0x2073b900
int HasWorldRecord(AFILE* file)
{
    unsigned long position, bytes;
    unsigned char marker;

    if (ImportTable.api.link->file_position_get(file, &position))
        return 0;
    if (ImportTable.api.link->file_read(file, &marker, 1, &bytes))
        return 0;
    if (bytes != 1)
        return 0;
    if (ImportTable.api.link->file_position_set(file, position, POSITION_BEGINNING))
        return 0;
    return marker == 1;
}

// Original: FE.DLL 0x2073b990
// FUNCTION: FE 0x2073b990
int ReadWorldString(AFILE* file, char* text)
{
    char ch = -1;
    unsigned i = 0;
    unsigned long bytes;

    while (ch) {
        if (ImportTable.api.link->file_read(file, &ch, 1, &bytes)) {
            text[i] = 0;
            return -1;
        }
        text[i++] = ch;
    }
    return 0;
}

// Enters an offset in the header and returns to the current position.
// Original: FE.DLL 0x2073b9f0
// FUNCTION: FE 0x2073b9f0
int WriteWorldOffset(AFILE* file, unsigned short member, unsigned short* offset)
{
    unsigned long position, bytes;

    if (ImportTable.api.link->file_position_get(file, &position))
        return -1;
    if (ImportTable.api.link->file_position_set(file, member, POSITION_BEGINNING))
        return -1;
    if (ImportTable.api.link->file_write(file, offset, sizeof(*offset), &bytes))
        return -1;
    if (bytes != sizeof(*offset))
        return -1;
    return ImportTable.api.link->file_position_set(file, position, POSITION_BEGINNING);
}

// Retail only closes the handle after all reads succeed.
// Original: FE.DLL 0x2073ba90
// FUNCTION: FE 0x2073ba90
int ReadBoosterInformation(char* cachePath, char* title, char* description, unsigned short* recommendedSize)
{
    AFILE* file;
    unsigned short offset;
    unsigned long bytes;
    char path[260];

    if (MakeBoosterInfoPath(path, cachePath))
        return -1;
    if (ImportTable.api.link->file_open(&file, path, TYPE_NONE, OPEN_READ))
        return -1;

    if (ImportTable.api.link->file_position_set(file, 0x10, POSITION_BEGINNING))
        return -1;
    if (ImportTable.api.link->file_read(file, &offset, sizeof(offset), &bytes))
        return -1;
    if (ImportTable.api.link->file_position_set(file, offset, POSITION_BEGINNING))
        return -1;
    if (ReadWorldString(file, title))
        return -1;

    if (ImportTable.api.link->file_position_set(file, 0x12, POSITION_BEGINNING))
        return -1;
    if (ImportTable.api.link->file_read(file, &offset, sizeof(offset), &bytes))
        return -1;
    if (ImportTable.api.link->file_position_set(file, offset, POSITION_BEGINNING))
        return -1;
    if (ReadWorldString(file, description))
        return -1;

    if (ImportTable.api.link->file_position_set(file, 0x16, POSITION_BEGINNING))
        return -1;
    if (ImportTable.api.link->file_read(file, recommendedSize, sizeof(*recommendedSize), &bytes))
        return -1;
    return ImportTable.api.link->file_close(file) ? -1 : 0;
}

// Replaces the placeholders "=:" and "\\=\\" by the drive and directory of the simulator.
// Original: FE.DLL 0x2073bca0
// FUNCTION: FE 0x2073bca0
int MakeAreaPath(char* result, char* path)
{
    char name[256];
    char directory[260];
    char drive[256];
    char applicationName[256];
    char applicationDirectory[260];
    char applicationDrive[256];
    char applicationPath[260];
    char* resultDrive = applicationDrive;
    char* resultDirectory = applicationDirectory;

    if (ImportTable.api.link->file_app_dir(applicationPath))
        return -1;
    if (ImportTable.api.link->file_path_split(applicationPath, applicationDrive, applicationDirectory, applicationName, NULL))
        return -1;
    if (ImportTable.api.link->file_path_split(path, drive, directory, name, NULL))
        return -1;
    if (ImportTable.api.link->string_compare_ignore_case(drive, s_applicationDrive))
        resultDrive = drive;
    if (ImportTable.api.link->memory_compare(directory, s_applicationDirectory, ImportTable.api.link->string_length(s_applicationDirectory))) {
        resultDirectory = directory;
    } else {
        if (ImportTable.api.link->file_path_make(applicationDirectory, NULL, applicationDirectory,
                directory + ImportTable.api.link->string_length(s_applicationDirectory)))
            return -1;
    }
    return ImportTable.api.link->file_path_make(result, resultDrive, resultDirectory, name) ? -1 : 0;
}

// Original: FE.DLL 0x2073be20
// FUNCTION: FE 0x2073be20
int MakeBoosterInfoPath(char* result, char* path)
{
    char name[257];
    char drive[257];
    char directory[261];

    if (ImportTable.api.link->file_path_split(path, drive, directory, name, NULL))
        return -1;
    if (ImportTable.api.link->file_path_make(directory, NULL, directory, name))
        return -1;
    return ImportTable.api.link->file_path_make(result, drive, directory, s_boosterInfoName) ? -1 : 0;
}

// Original: FE.DLL 0x2073bed0
// FUNCTION: FE 0x2073bed0
int FreeWorldFileData(void)
{
    if (g_worldSets && ImportTable.api.link->memory_free(&g_worldSets))
        return -1;
    if (g_worldPrefix)
        ImportTable.api.link->memory_free(&g_worldPrefix);
    return -1;
}

// Shifts the records in between by one place.
// Original: FE.DLL 0x2073bf10
// FUNCTION: FE 0x2073bf10
int MoveLibraryRecord(unsigned from, unsigned to, void* records, unsigned size)
{
    for (; from < to; ++from)
        ImportTable.api.link->memory_swap((char*)records + from * size, (char*)records + (from + 1) * size, size);
    for (; from > to; --from)
        ImportTable.api.link->memory_swap((char*)records + from * size, (char*)records + (from - 1) * size, size);
    return 0;
}

// Compares with all rows except the row skip. Retail compares nothing if skip is
// zero and never leaves out the first row.
// Original: FE.DLL 0x2073bf90
// FUNCTION: FE 0x2073bf90
int IsDuplicateAreaPath(char* path, unsigned count, AreaRow* rows, unsigned skip)
{
    // STRING: FE 0x20745cec
    char fullPath[261] = "";
    char otherPath[261] = "";
    char drive[257] = "";
    char directory[261] = "";
    char name[257] = "";
    char otherDrive[257] = "";
    char otherDirectory[261] = "";
    char otherName[257] = "";
    unsigned i = 0;

    if (MakeAreaPath(fullPath, path))
        return 1;
    ImportTable.api.link->file_path_split(fullPath, drive, directory, name, NULL);
    if (skip) {
        while (i < count) {
            MakeAreaPath(otherPath, rows[i].path.text);
            ImportTable.api.link->file_path_split(otherPath, otherDrive, otherDirectory, otherName, NULL);
            if (!ImportTable.api.link->string_compare_ignore_case(drive, otherDrive) &&
                !ImportTable.api.link->string_compare_ignore_case(directory, otherDirectory)) {
                if (name[0] == '*' || otherName[0] == '*' ||
                    !ImportTable.api.link->string_compare_ignore_case(name, otherName))
                    return 1;
            }
            ++i;
            if (i == skip)
                ++i;
        }
    }
    return 0;
}

// A path with "*" exists if the directory is a booster or holds a BGL file.
// Original: FE.DLL 0x2073c1c0
// FUNCTION: FE 0x2073c1c0
int AreaPathExists(char* path)
{
    char fullPath[261] = "";
    char drive[257] = "";
    char directory[261] = "";
    char name[257] = "";
    char areaPath[261] = "";
    char areaDrive[257] = "";
    char areaDirectory[261] = "";
    char parentPath[261] = "";
    void* search = NULL;
    FINDDATA found;

    if (MakeAreaPath(fullPath, path))
        return 0;
    ImportTable.api.link->file_path_split(fullPath, drive, directory, name, NULL);
    if (!IsAllFilesName(name))
        return ImportTable.api.link->file_exist(fullPath, TYPE_BGL) == 0;

    ImportTable.api.link->file_path_make(areaPath, drive, directory, NULL);
    if (ImportTable.api.link->file_path_split(areaPath, areaDrive, areaDirectory, NULL, NULL))
        return 0;
    if (ImportTable.api.link->file_path_make(parentPath, areaDrive, areaDirectory, NULL))
        return 0;
    if (!BoosterInformationExists(parentPath)) {
        ImportTable.api.link->file_path_make(areaPath, drive, directory, NULL);
        if (ImportTable.api.link->file_find_open(&search, areaPath, NULL, TYPE_BGL))
            return 0;
        if (ImportTable.api.link->file_find_next(search, &found)) {
            ImportTable.api.link->file_find_close(&search);
            return 0;
        }
        ImportTable.api.link->file_find_close(&search);
    }
    return 1;
}

// Original: FE.DLL 0x2073c450
// FUNCTION: FE 0x2073c450
int IsAllFilesName(char* name)
{
    if (*name != '*')
        return 0;
    return ImportTable.api.link->string_length(name) <= 1;
}

// Original: FE.DLL 0x2073c480
// FUNCTION: FE 0x2073c480
int BoosterInformationExists(char* path)
{
    char infoPath[261];

    MakeBoosterInfoPath(infoPath, path);
    return ImportTable.api.link->file_exist(infoPath, TYPE_NONE) == 0;
}

// Original: FE.DLL 0x2073c4c0
// FUNCTION: FE 0x2073c4c0
int SceneryDirectoryExists(char* path)
{
    char directory[261];

    ImportTable.api.link->file_path_make(directory, NULL, path, s_sceneryName);
    return ImportTable.utilities.link->directoryExists(directory);
}

// Original: FE.DLL 0x2073c500
// FUNCTION: FE 0x2073c500
int TextureDirectoryExists(char* path)
{
    char directory[261];

    ImportTable.api.link->file_path_make(directory, NULL, path, s_textureName);
    return ImportTable.utilities.link->directoryExists(directory);
}

// Area path without its SCENERY directory to file path.
// Original: FE.DLL 0x2073c540
// FUNCTION: FE 0x2073c540
int InsertSceneryDirectory(char* result, char* path)
{
    char drive[257] = "";
    char directory[261] = "";
    char name[257] = "";

    if (ImportTable.api.link->file_path_split(path, drive, directory, name, NULL))
        return -1;
    if (ImportTable.api.link->file_path_make(directory, NULL, directory, s_sceneryName))
        return -1;
    if (ImportTable.api.link->file_path_make(result, drive, directory, name))
        return -1;
    ImportTable.api.link->string_concatenate(result, s_sceneryExtension);
    return 0;
}

// Original: FE.DLL 0x2073c650
// FUNCTION: FE 0x2073c650
int RemoveSceneryDirectory(char* result, char* path)
{
    char drive[257] = "";
    char directory[261] = "";
    char name[257] = "";
    char parent[261] = "";
    unsigned length = ImportTable.api.link->string_length("\\");

    if (ImportTable.api.link->file_path_split(path, drive, directory, name, NULL))
        return -1;
    if (!ImportTable.api.link->string_compare_ignore_case(ImportTable.api.link->string_length(directory) + directory - length, "\\"))
        (directory - length)[ImportTable.api.link->string_length(directory)] = '\0';
    if (ImportTable.api.link->file_path_split(directory, NULL, parent, NULL, NULL))
        return -1;
    if (ImportTable.api.link->file_path_make(result, drive, parent, name))
        return -1;
    ImportTable.api.link->string_concatenate(result, s_sceneryExtension);
    return 0;
}

// Original: FE.DLL 0x2073c7d0
// FUNCTION: FE 0x2073c7d0
int IsSceneryDirectory(char* path)
{
    char directory[261] = "";
    char name[257] = "";
    unsigned length = ImportTable.api.link->string_length("\\");

    if (ImportTable.api.link->file_path_split(path, NULL, directory, NULL, NULL))
        return 0;
    if (!ImportTable.api.link->string_compare_ignore_case(ImportTable.api.link->string_length(directory) + directory - length, "\\"))
        (directory - length)[ImportTable.api.link->string_length(directory)] = '\0';
    if (ImportTable.api.link->file_path_split(directory, NULL, NULL, name, NULL))
        return 0;
    return ImportTable.api.link->string_compare_ignore_case(name, s_sceneryName) == 0;
}

// Original: FE.DLL 0x2073c8f0
// FUNCTION: FE 0x2073c8f0
int IsBglPath(char* path)
{
    FILETYPE type = TYPE_NONE;

    if (ImportTable.api.link->file_path_split(path, NULL, NULL, NULL, &type))
        return 0;
    return type == TYPE_BGL;
}

// Original: FE.DLL 0x2073c930
// FUNCTION: FE 0x2073c930
int IsLibraryDriveValid(const char* path)
{
    if (path[1] == ':' && path[2] != '\\')
        return 0;
    return 1;
}

// Original: FE.DLL 0x2073c950
// FUNCTION: FE 0x2073c950
void InitializeLibrary(void)
{
}
