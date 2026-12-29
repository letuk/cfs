#include "database/database.h"

enum { RECORD_END = 0, RECORD_REDIRECT = 20 };

// Retail is hand-written assembly.
// Original: FE.DLL 0x207321f5
// FUNCTION: FE 0x207321f5
unsigned char ReadSceneryRecord(int* position, int size)
{
    FS6API* api = ImportTable.api.link;

    for (;;) {
        api->file_position_set_abort(g_databaseFile, *position, POSITION_BEGINNING);
        api->file_read_abort(g_databaseFile, &g_record, size, &g_bytesRead);
        if (g_record.type != RECORD_REDIRECT)
            return g_record.type;
        *position = g_record.redirect + g_sectionOffset;
        api->file_position_set_abort(g_databaseFile, *position, POSITION_BEGINNING);
    }
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x207322b4
// FUNCTION: FE 0x207322b4
unsigned char ReadLatitudeBand()
{
    return ReadSceneryRecord(&g_bandPosition, 9);
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x207322c3
// FUNCTION: FE 0x207322c3
unsigned char ReadScanLatitudeBand()
{
    return ReadSceneryRecord(&g_scanBandPosition, 9);
}

#pragma pack(push, 1)
struct ObjectRecord {
    unsigned char type;
    MapPoint position;
    unsigned char distance; // +0x09
    union { // +0x0a
        unsigned char size8; // types 4, 7 and 10
        unsigned short size16; // types 5, 8 and 11
        unsigned long size32; // types 6, 9, 12 and 14
        struct {
            unsigned char farDistance;
            unsigned short size; // +0x0b, type 13
        } ranged;
    };
};
#pragma pack(pop)

// Types 7 to 9 and 10 to 12 have the layouts of 4 to 6. The size comes in EAX.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20732ddd
// FUNCTION: FE 0x20732ddd
int GetObjectSize(int* header)
{
    const ObjectRecord& object = (const ObjectRecord&)g_record;
    signed char type = object.type;

    if (type == 13) {
        *header = offsetof(ObjectRecord, ranged) + 3;
        return object.ranged.size;
    }
    if (type == 14) {
        type = 6;
    } else {
        if (type >= 10)
            type -= 6;
        if (type >= 7)
            type -= 3;
    }

    if (type > 5) {
        *header = offsetof(ObjectRecord, size32) + sizeof(object.size32);
        return object.size32;
    }
    if (type == 5) {
        *header = offsetof(ObjectRecord, size16) + sizeof(object.size16);
        return object.size16;
    }
    *header = offsetof(ObjectRecord, size8) + sizeof(object.size8);
    return object.size8;
}
