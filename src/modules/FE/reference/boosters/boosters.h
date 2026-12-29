#ifndef FE_BOOSTERS_H
#define FE_BOOSTERS_H

#include "database/database.h"

// Performance booster: scenery of a CD-ROM whose files BOOSTER.DLL copies to a
// cache on the hard disk while the aircraft is in the bounds of the scenery.
// BOOSTER.DLL uses the same structure.
#pragma pack(push, 1)
typedef struct BoosterEntry {
    BOUNDBOX bounds; // From BSTINFO in the cache directory
    unsigned short started; // +0x10
    char cachePath[260]; // +0x12, also the path of the scenery area
    char sourcePath[260]; // +0x116
    unsigned char flushPolicy; // +0x21a
    unsigned char active; // +0x21b
    unsigned short cacheSize; // +0x21c, kilobytes
    unsigned char disabled; // +0x21e, for the rest of the session
    unsigned char failed; // +0x21f, set by BOOSTER.DLL
} BoosterEntry;
#pragma pack(pop)
typedef char CheckBoosterEntry[offsetof(BoosterEntry, sourcePath) == 0x116 &&
    offsetof(BoosterEntry, cacheSize) == 0x21c && sizeof(BoosterEntry) == 0x220 ? 1 : -1];

#endif
