#include "module/assembler.h"
#include "database/database.h"

#pragma pack(push, 1)
// Entry of the library section, sorted by id. An offset of 0 ends the list.
struct LibraryEntry {
    int offset; // in the section
    GUID id;
};

struct LibraryObjectHeader {
    GUID id;
    unsigned char unknown10;
    int dataOffset; // +0x11, from the start of the header
    unsigned dataSize; // +0x15
    char name[64]; // +0x19, up to dataOffset
};
#pragma pack(pop)
typedef char CheckLibraryObjectHeader[sizeof(LibraryEntry) == 0x14 &&
    offsetof(LibraryObjectHeader, name) == 0x19 && sizeof(LibraryObjectHeader) == 0x59 ? 1 : -1];

// Reconstruction helper. Retail subtracts the ids as 128-bit numbers but tests only
// the upper 32 bits of the difference. An entry with the same last four bytes and a
// larger rest is taken for the object as well.
static bool MatchesLibraryId(const GUID* entry, const GUID* id)
{
    const unsigned long* a = (const unsigned long*)entry;
    const unsigned long* b = (const unsigned long*)id;
    const unsigned __int64 low = *(const unsigned __int64*)a;
    const unsigned __int64 otherLow = *(const unsigned __int64*)b;
    const bool borrow = a[2] < b[2] || (a[2] == b[2] && low < otherLow);

    return a[3] - b[3] == (unsigned long)borrow;
}

// Reconstruction helper. The files keep the first eight bytes of their first and
// last id.
static bool FileHasLibraryId(const SceneryFile* file, const GUID* id)
{
    const unsigned __int64 value = *(const unsigned __int64*)id;

    return (__int64)(value - file->firstLibraryId) >= 0 && (__int64)(file->lastLibraryId - value) >= 0;
}

// Reads the data of a library object. If the buffer is too small the result is -1 and
// size receives the needed capacity. In mode 1 of GLOBAL::fe_mode the file stays open
// then, and a second call with next set reads the object without a new search.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20735982
// FUNCTION: FE 0x20735982
int ReadLibraryObject(const GUID* id, void* buffer, unsigned short next, unsigned capacity, unsigned long* size)
{
    FS6API* api = ImportTable.api.link;
    int result = 0;

    EnterCriticalSection(&g_databaseLock);
    if (!next)
        BeginSearch();
    for (;;) {
        if (!g_searchState) {
            if (!NextSceneryFile())
                break;
            if (!FileHasLibraryId(g_currentFile, id))
                continue;
            g_sectionOffset = g_recordPosition = g_currentFile->librarySection;
            OpenSceneryFile();
            g_searchState = 2;
        } else if ((unsigned char)g_searchState == 2) {
            const LibraryEntry& entry = (const LibraryEntry&)g_record;

            api->file_position_set_abort(g_databaseFile, g_recordPosition, POSITION_BEGINNING);
            api->file_read_abort(g_databaseFile, &g_record, sizeof(entry), &g_bytesRead);
            g_recordPosition += sizeof(entry);
            if (!entry.offset) {
                CloseDatabaseFile();
                g_searchState = 0;
            } else if (MatchesLibraryId(&entry.id, id)) {
                g_recordPosition = g_sectionOffset + entry.offset;
                g_searchState = 3;
            }
        } else if ((unsigned char)g_searchState == 3) {
            const LibraryObjectHeader& header = (const LibraryObjectHeader&)g_record;

            api->file_position_set_abort(g_databaseFile, g_recordPosition, POSITION_BEGINNING);
            api->file_read_abort(g_databaseFile, &g_record, offsetof(LibraryObjectHeader, name), &g_bytesRead);
            if (header.dataSize > capacity) {
                if (size)
                    *size = header.dataSize;
                if (!(ImportTable.global.state->fe_mode & 1))
                    CloseDatabaseFile();
                result = -1;
                break;
            }
            // Only the lower 16 bits of the size count.
            const unsigned short length = (unsigned short)header.dataSize;
            g_recordPosition += header.dataOffset;
            api->file_position_set_abort(g_databaseFile, g_recordPosition, POSITION_BEGINNING);
            api->file_read_abort(g_databaseFile, buffer, length, &g_bytesRead);
            CloseDatabaseFile();
            *size = g_bytesRead;
            result = 1;
            break;
        } else {
            break;
        }
    }
    LeaveCriticalSection(&g_databaseLock);
    return result;
}

// Reads the header of the next library object of all scenery files.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20735c56
// FUNCTION: FE 0x20735c56
int NextLibraryObject(void* header, int first)
{
    FS6API* api = ImportTable.api.link;
    LibraryObjectHeader* object = (LibraryObjectHeader*)header;
    int found = 0;

    EnterCriticalSection(&g_databaseLock);
    if (first) {
        BeginSearch();
        g_searchState = 0;
    }
    while (first || g_searchState == 2) {
        if (g_searchState != 2) {
            if (!NextSceneryFile())
                break;
            if (!g_currentFile->librarySection)
                continue;
            g_sectionOffset = g_recordPosition = g_currentFile->librarySection;
            OpenSceneryFile();
            g_searchState = 2;
        }

        const LibraryEntry& entry = (const LibraryEntry&)g_record;
        api->file_position_set_abort(g_databaseFile, g_recordPosition, POSITION_BEGINNING);
        api->file_read_abort(g_databaseFile, &g_record, sizeof(entry), &g_bytesRead);
        g_recordPosition += sizeof(entry);
        if (entry.offset) {
            api->file_position_set_abort(g_databaseFile, entry.offset + g_sectionOffset, POSITION_BEGINNING);
            api->file_read_abort(g_databaseFile, object, sizeof(*object), 0);
            // Ends the name.
            ((char*)object)[object->dataOffset] = 0;
            found = 1;
            break;
        }
        CloseDatabaseFile();
        g_searchState = 0;
        first = 1;
    }
    LeaveCriticalSection(&g_databaseLock);
    return found;
}
