#include "index/facility_index.h"
#include <math.h>

#define PI 3.14159265359

// Decides about a record that meets the criteria.
typedef enum FilterResult { FILTER_SKIP, FILTER_ACCEPT, FILTER_STOP } FilterResult;
typedef int (*FacilityFilter)(const FacilityRecord* record, const FacilityId* id, void* context);

#pragma pack(push, 4)
typedef struct NearestSearch {
    const void* position;
    double distance;
    int found; // +0x0c
    int collect; // +0x10, accept all records up to the distance
} NearestSearch;

typedef struct DistanceSearch {
    const void* position;
    double distance;
} DistanceSearch;
#pragma pack(pop)

typedef struct GroupSearch {
    FacilityReference reference;
    FacilityCriterion group; // +0x18
    int found; // +0x20
    FacilityId id; // +0x24, last group before the reference
} GroupSearch;

static void ReadFacilityRecord(FacilityId* id, FacilityRecord** record);
static FacilityList* SearchFacilities(FacilityCriterion* criteria, unsigned count, FacilityId* scope,
                                      FacilityFilter filter, void* context);
static int SearchFacilityRecord(GUID* file, FacilityRecord* record, int position, FacilityCriterion* criteria,
                                unsigned count, FacilityFilter filter, void* context, FacilityList** list);

// Original: FE.DLL 0x2073d250
// FUNCTION: FE 0x2073d250
static int FilterByName(const FacilityRecord* record, const FacilityId* id, void* context)
{
    char** name = context;
    int result = FILTER_SKIP;

    if (record->type == RECORD_NAME) {
        if (ImportTable.api.link->string_compare_ignore_case(*name, (char*)record + 8) == 0)
            result = FILTER_ACCEPT;
    } else if (record->type == RECORD_AIRPORT) {
        if (ImportTable.api.link->string_compare_ignore_case(*name, (char*)record + 0x38) == 0)
            result = FILTER_ACCEPT;
    }
    return result;
}

// Original: FE.DLL 0x2073d2c0
// FUNCTION: FE 0x2073d2c0
void FindFacilitiesByName(char* name, FacilityId* scope, FacilityResult* result)
{
    FacilityCriterion criteria[2] = { { RECORD_NAME, 0 }, { RECORD_AIRPORT, 0 } };
    char* context = name;

    result->status = FACILITY_FOUND;
    result->unknown04 = 1;
    result->list = SearchFacilities(criteria, 2, scope, FilterByName, &context);
    if (!result->list)
        result->status = FACILITY_NOT_FOUND;
}

// Original: FE.DLL 0x2073d330
// FUNCTION: FE 0x2073d330
static int AcceptFacility(const FacilityRecord* record, const FacilityId* id, void* context)
{
    return FILTER_ACCEPT;
}

// Original: FE.DLL 0x2073d340
// FUNCTION: FE 0x2073d340
void FindFacilities(FacilityId* scope, FacilityCriterion* criteria, unsigned count, FacilityResult* result)
{
    result->status = FACILITY_FOUND;
    result->unknown04 = 1;
    result->list = SearchFacilities(criteria, count, scope, AcceptFacility, NULL);
    if (!result->list)
        result->status = FACILITY_NOT_FOUND;
}

// Original: FE.DLL 0x2073d380
// FUNCTION: FE 0x2073d380
static int FilterByAngles(const FacilityRecord* record, const FacilityId* id, void* context)
{
    const FacilityBounds* bounds = context;
    double latitude, longitude;
    int result = FILTER_SKIP;

    switch (record->type) {
    case RECORD_10001:
    case RECORD_10002:
    case RECORD_10003:
    case RECORD_AIRPORT:
    case RECORD_10005:
    case RECORD_10007:
        ImportTable.utilities.link->angleToDegrees(&latitude, (char*)record + 8);
        ImportTable.utilities.link->angleToDegrees(&longitude, (char*)record + 0x10);
        if (latitude <= bounds->north && latitude >= bounds->south &&
            longitude <= bounds->east && longitude >= bounds->west)
            result = FILTER_ACCEPT;
        break;
    }
    return result;
}

// The bounds are four 48-bit angles in the order of FacilityBounds.
// Original: FE.DLL 0x2073d420
// FUNCTION: FE 0x2073d420
void FindFacilitiesInBounds(const ANGL48* bounds, FacilityId* scope, FacilityCriterion* criteria, unsigned count,
                            FacilityResult* result)
{
    FacilityBounds limits;

    result->status = FACILITY_FOUND;
    result->unknown04 = 1;
    ImportTable.utilities.link->angleToDegrees(&limits.north, &bounds[0]);
    ImportTable.utilities.link->angleToDegrees(&limits.west, &bounds[1]);
    ImportTable.utilities.link->angleToDegrees(&limits.south, &bounds[2]);
    ImportTable.utilities.link->angleToDegrees(&limits.east, &bounds[3]);
    result->list = SearchFacilities(criteria, count, scope, FilterByAngles, &limits);
    if (!result->list)
        result->status = FACILITY_NOT_FOUND;
}

// Finds the smallest distance first and accepts all records at that distance then.
// Original: FE.DLL 0x2073d4c0
// FUNCTION: FE 0x2073d4c0
static int FilterNearest(const FacilityRecord* record, const FacilityId* id, void* context)
{
    NearestSearch* search = context;
    double distance;
    int result = FILTER_SKIP;

    switch (record->type) {
    case RECORD_10001:
    case RECORD_10002:
    case RECORD_10003:
    case RECORD_AIRPORT:
    case RECORD_10005:
    case RECORD_10007:
        ImportTable.utilities.link->unknowne8(search->position, (char*)record + 8, NULL, &distance);
        if (search->collect && distance <= search->distance) {
            result = FILTER_ACCEPT;
        } else if (!search->found) {
            search->distance = distance;
            search->found = 1;
        } else if (distance < search->distance) {
            search->distance = distance;
        }
        break;
    }
    return result;
}

// Original: FE.DLL 0x2073d570
// FUNCTION: FE 0x2073d570
void FindNearestFacilities(const void* position, FacilityId* scope, FacilityCriterion* criteria, unsigned count,
                           FacilityResult* result)
{
    NearestSearch search = { position, 0.0, 0, 0 };
    FacilityList* list;

    result->status = FACILITY_FOUND;
    result->unknown04 = 1;
    list = SearchFacilities(criteria, count, scope, FilterNearest, &search);
    ImportTable.api.link->memory_free((void**)&list);
    search.collect = 1;
    result->list = SearchFacilities(criteria, count, scope, FilterNearest, &search);
    if (!result->list)
        result->status = FACILITY_NOT_FOUND;
}

// Original: FE.DLL 0x2073d610
// FUNCTION: FE 0x2073d610
static int FilterByPosition(const FacilityRecord* record, const FacilityId* id, void* context)
{
    const FacilityBounds* bounds = context;
    double latitude, longitude;
    int result = FILTER_SKIP;

    switch (record->type) {
    case RECORD_10001:
    case RECORD_10002:
    case RECORD_10003:
    case RECORD_AIRPORT:
    case RECORD_10005:
    case RECORD_10007:
        ImportTable.utilities.link->unknowndc((char*)record + 8, &latitude, &longitude);
        if (latitude <= bounds->north && latitude >= bounds->south &&
            longitude <= bounds->east && longitude >= bounds->west)
            result = FILTER_ACCEPT;
        break;
    }
    return result;
}

// Finds the facilities in a rectangle around a position. The distance is in nautical
// miles. Retail multiplies the width by the cosine of the latitude, so the rectangle
// gets narrower instead of wider towards the poles.
// Original: FE.DLL 0x2073d6a0
// FUNCTION: FE 0x2073d6a0
void FindFacilitiesNear(const void* position, double distance, FacilityId* scope, FacilityCriterion* criteria,
                       unsigned count, FacilityResult* result)
{
    FacilityBounds bounds;
    double height, width, scale;

    result->status = FACILITY_FOUND;
    result->unknown04 = 1;
    ImportTable.utilities.link->unknowndc(position, &bounds.north, &bounds.west);
    scale = cos(bounds.north);
    height = distance * (PI / 180.0 / 60.0);
    width = height * scale;
    bounds.south = bounds.north;
    bounds.east = bounds.west;
    bounds.north += height;
    bounds.west -= width;
    bounds.south -= height;
    bounds.east += width;
    result->list = SearchFacilities(criteria, count, scope, FilterByPosition, &bounds);
    if (!result->list)
        result->status = FACILITY_NOT_FOUND;
}

// Original: FE.DLL 0x2073d770
// FUNCTION: FE 0x2073d770
static int FilterByDistance(const FacilityRecord* record, const FacilityId* id, void* context)
{
    const DistanceSearch* search = context;
    double distance;
    int result = FILTER_SKIP;

    switch (record->type) {
    case RECORD_10001:
    case RECORD_10002:
    case RECORD_10003:
    case RECORD_AIRPORT:
    case RECORD_10005:
    case RECORD_10007:
        ImportTable.utilities.link->unknowne8(search->position, (char*)record + 8, NULL, &distance);
        if (distance < search->distance)
            result = FILTER_ACCEPT;
        break;
    }
    return result;
}

// Original: FE.DLL 0x2073d7d0
// FUNCTION: FE 0x2073d7d0
void FindFacilitiesWithin(const void* position, double distance, FacilityId* scope, FacilityCriterion* criteria,
                         unsigned count, FacilityResult* result)
{
    DistanceSearch search;

    result->status = FACILITY_FOUND;
    result->unknown04 = 1;
    search.position = position;
    search.distance = distance;
    result->list = SearchFacilities(criteria, count, scope, FilterByDistance, &search);
    if (!result->list)
        result->status = FACILITY_NOT_FOUND;
}

// Remembers the last group of the wanted type until the reference is reached.
// Original: FE.DLL 0x2073d830
// FUNCTION: FE 0x2073d830
static int FilterGroupOfRecord(const FacilityRecord* record, const FacilityId* id, void* context)
{
    GroupSearch* search = context;
    int result = FILTER_SKIP;

    if (record->type == search->reference.type &&
        ImportTable.api.link->memory_compare((void*)id, &search->reference.id, sizeof(FacilityId)) == 0) {
        search->found = 1;
        result = FILTER_STOP;
    } else if (record->type == search->group.type && search->group.type == RECORD_GROUP &&
               ((const FacilityGroupRecord*)record)->type == search->group.value) {
        search->id = *id;
    }
    return result;
}

// Finds the group a record belongs to. The list has one entry with an empty record.
// Original: FE.DLL 0x2073d8a0
// FUNCTION: FE 0x2073d8a0
void FindGroupOfFacility(FacilityReference* reference, FacilityCriterion* group, FacilityResult* result)
{
    FacilityCriterion criteria[2] = { { group->type, 0 }, { reference->type, 0 } };
    GroupSearch search;
    FacilityId scope;

    search.reference = *reference;
    search.group.type = group->type;
    search.group.value = group->value;
    search.found = 0;
    scope.file = reference->id.file;
    scope.position = 0;
    result->status = FACILITY_FOUND;
    result->unknown04 = 1;
    result->list = SearchFacilities(criteria, 2, &scope, FilterGroupOfRecord, &search);
    ImportTable.api.link->memory_free((void**)&result->list);
    if (search.found) {
        ImportTable.api.link->memory_alloc(1, sizeof(FacilityList), (void**)&result->list, 1);
        result->list->size = sizeof(FacilityEntry);
        result->list->count = 1;
        result->list->entries[0].id = search.id;
        result->list->entries[0].record.type = group->type;
    }
}

// Reads the record another record points to. Retail allocates the list but never
// fills it.
// Original: FE.DLL 0x2073d990
// FUNCTION: FE 0x2073d990
void ReadLinkedFacility(FacilityEntry* entry, FacilityResult* result)
{
    FacilityId id;
    FacilityRecord* record;

    id.file = entry->id.file;
    id.position = *(int*)(entry + 1);
    ReadFacilityRecord(&id, &record);
    if (record) {
        ImportTable.api.link->memory_alloc(1, record->size + sizeof(FacilityList),
                                           (void**)&result->list, 0);
        ImportTable.api.link->memory_free((void**)&record);
        result->status = FACILITY_FOUND;
        result->unknown04 = 1;
    } else {
        result->status = FACILITY_NOT_FOUND;
    }
}

// Retail allocates the size of the data but copies the header as well.
// Original: FE.DLL 0x2073da30
// FUNCTION: FE 0x2073da30
static void ReadFacilityRecord(FacilityId* id, FacilityRecord** record)
{
    char* data = NULL;
    unsigned long size = 0;

    *record = NULL;
    if (MapIndexedFile(&id->file, (void**)&data, &size) == 1) {
        FacilityRecord* source = (FacilityRecord*)(data + id->position);

        if (ImportTable.api.link->memory_alloc(1, source->size, (void**)record, 0) == 0)
            ImportTable.api.link->memory_copy(*record, source, source->size + sizeof(FacilityRecord));
        UnmapIndexedFile((void**)&data);
    }
}

// Original: FE.DLL 0x2073dac0
// FUNCTION: FE 0x2073dac0
static FacilityList* SearchFacilities(FacilityCriterion* criteria, unsigned count, FacilityId* scope,
                                      FacilityFilter filter, void* context)
{
    FacilityList* list;
    int result = FILTER_ACCEPT;
    unsigned fileCount;

    ImportTable.api.link->memory_alloc(1, sizeof(FacilityList), (void**)&list, 1);
    list->size = 0;
    list->count = 0;
    if (scope) {
        char* data = NULL;
        unsigned long size = 0;

        if (MapIndexedFile(&scope->file, (void**)&data, &size) == 1) {
            if (scope->position == 0) {
                int position = ((BglHeader*)data)->facilityIndex;
                FacilityRecord* record = (FacilityRecord*)(data + position);

                while (record->type && result != FILTER_STOP) {
                    result = SearchFacilityRecord(&scope->file, record, position, criteria, count, filter, context, &list);
                    position += record->size + sizeof(FacilityRecord);
                    record = (FacilityRecord*)((char*)record + record->size + sizeof(FacilityRecord));
                }
            } else {
                int position = scope->position;
                FacilityRecord* record = (FacilityRecord*)(data + position);

                SearchFacilityRecord(&scope->file, record, position, criteria, count, filter, context, &list);
            }
            UnmapIndexedFile((void**)&data);
        }
    } else {
        GUID* files;
        unsigned i;

        if (!GetIndexedFiles(&files, &fileCount))
            return NULL;
        for (i = 0; i < fileCount; ++i) {
            char* data = NULL;
            unsigned long size = 0;

            if (MapIndexedFile(&files[i], (void**)&data, &size) == 1) {
                int position = ((BglHeader*)data)->facilityIndex;
                FacilityRecord* record = (FacilityRecord*)(data + position);

                while (record->type && result != FILTER_STOP) {
                    result = SearchFacilityRecord(&files[i], record, position, criteria, count, filter, context, &list);
                    position += record->size + sizeof(FacilityRecord);
                    record = (FacilityRecord*)((char*)record + record->size + sizeof(FacilityRecord));
                }
                UnmapIndexedFile((void**)&data);
            }
        }
        ImportTable.api.link->memory_free((void**)&files);
    }
    return list;
}

// Adds a record and its children to the list if they meet one of the criteria.
// Original: FE.DLL 0x2073dcb0
// FUNCTION: FE 0x2073dcb0
static int SearchFacilityRecord(GUID* file, FacilityRecord* record, int position, FacilityCriterion* criteria,
                                unsigned count, FacilityFilter filter, void* context, FacilityList** list)
{
    int result = FILTER_ACCEPT;
    unsigned i;

    for (i = 0; i < count && result != FILTER_STOP; ++i) {
        FacilityId id;
        int value;

        if (record->type != criteria[i].type)
            continue;
        value = criteria[i].value;
        if (value) {
            switch (record->type) {
            case RECORD_GROUP:
                if (((int*)record)[2] != value)
                    continue;
                break;
            case RECORD_AIRPORT:
                if (((int*)record)[10] != value)
                    continue;
                break;
            case RECORD_10007:
                if (((int*)record)[10] != value)
                    continue;
                break;
            case RECORD_10005:
                if (((int*)record)[9] != value)
                    continue;
                break;
            case RECORD_20001:
                if (((int*)record)[3] != value)
                    continue;
                break;
            }
        }
        id.file = *file;
        id.position = position;
        result = filter(record, &id, context);
        if (result == FILTER_ACCEPT) {
            FacilityId* entry;

            ImportTable.api.link->memory_realloc(1, (*list)->size + record->size + sizeof(FacilityList),
                                                 (void**)list);
            entry = (FacilityId*)((char*)(*list)->entries + (*list)->size);
            entry->file = *file;
            entry->position = position;
            ++entry;
            ImportTable.api.link->memory_copy(entry, record, record->size + sizeof(FacilityRecord));
            (*list)->size += record->size + sizeof(FacilityEntry);
            ++(*list)->count;
        }
    }

    if (record->type == RECORD_GROUP && result != FILTER_STOP) {
        int childPosition = position + sizeof(FacilityGroupRecord);

        record = (FacilityRecord*)((char*)record + sizeof(FacilityGroupRecord));
        while (record->type && result != FILTER_STOP) {
            result = SearchFacilityRecord(file, record, childPosition, criteria, count, filter, context, list);
            record = (FacilityRecord*)((char*)record + record->size + sizeof(FacilityRecord));
            // Retail adds the size of the next record here instead of the last one, so the
            // positions of all children but the first are wrong.
            childPosition += record->size + sizeof(FacilityRecord);
        }
    }
    return result;
}
