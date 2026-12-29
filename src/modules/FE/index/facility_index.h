#ifndef FE_FACILITY_INDEX_H
#define FE_FACILITY_INDEX_H

#include "database/database.h"

#ifdef __cplusplus
extern "C" {
#endif

// Facility index of a BGL file, at SceneryFile::nameIndex: names in several languages
// (RECORD_NAMES) followed by a tree of records. Only groups have children. Names are
// reconstructions, the types without a name differ in their data.
typedef enum FacilityRecordType {
    RECORD_END = 0,
    RECORD_GROUP = 1,
    RECORD_10001 = 0x10001, // 0x10001 to 0x10005 and 0x10007 start with their position
    RECORD_10002 = 0x10002,
    RECORD_10003 = 0x10003,
    RECORD_AIRPORT = 0x10004,
    RECORD_10005 = 0x10005,
    RECORD_NAME = 0x10006,
    RECORD_10007 = 0x10007,
    RECORD_20001 = 0x20001,
    RECORD_NAMES = 0x30001
} FacilityRecordType;

typedef struct FacilityRecord {
    int type; // FacilityRecordType
    int size; // of the data behind this header
} FacilityRecord;

typedef struct FacilityGroupRecord {
    FacilityRecord header;
    int type; // +0x08
    int unknown0c;
} FacilityGroupRecord;

// Identifies a record: the id of the scenery file and the file position. Position 0
// stands for the whole index of the file.
typedef struct FacilityId {
    GUID file;
    int position; // +0x10
} FacilityId;

typedef struct FacilityReference {
    FacilityId id;
    int type; // +0x14
} FacilityReference;

// Condition for a search. Value 0 accepts all records of the type.
typedef struct FacilityCriterion {
    int type;
    int value; // group or facility type, depending on the record type
} FacilityCriterion;

// Allocated list of records. The data of a record follows its entry directly.
typedef struct FacilityEntry {
    FacilityId id;
    FacilityRecord record; // +0x14
} FacilityEntry;

typedef struct FacilityList {
    int size; // of the entries with their data
    int count;
    FacilityEntry entries[1];
} FacilityList;
typedef char CheckFacilityList[sizeof(FacilityEntry) == 0x1c && sizeof(FacilityList) == 0x24 ? 1 : -1];

typedef enum FacilityStatus { FACILITY_FOUND = 2, FACILITY_NOT_FOUND = 3 } FacilityStatus;

typedef struct FacilityResult {
    int status; // FacilityStatus
    int unknown04; // always 1
    FacilityList* list; // +0x08, freed by the caller
} FacilityResult;

// Rectangle in the angle unit of UTIL.DLL +0xb8.
typedef struct FacilityBounds {
    double north;
    double west;
    double south;
    double east;
} FacilityBounds;

// Start of a BGL file as far as the index needs it.
typedef struct BglHeader {
    char unknown00[0xa4];
    int facilityIndex; // +0xa4
} BglHeader;

int GetIndexedFiles(GUID** ids, unsigned* count); // 0x2073c990, allocated list
int MapIndexedFile(GUID* id, void** data, unsigned long* size); // 0x2073d1a0
int UnmapIndexedFile(void** data); // 0x2073d220

#ifdef __cplusplus
}
#endif

#endif
