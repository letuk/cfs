#include <windows.h>
#include "database/facility_database.h"
#include "database/priority_queue.h"
#include "module/record_array.h"

#define SETTINGS_SECTION "FACILITIES"
#define SETTING_SIZE 100

// Level of a node type in the tree, 0 for regions.
#define LEVEL(type) (((unsigned)(type) - 0x10000) >> 16)
#define NODE(position) ((FacilityNode*)(g_database + (position)))

// Start of the file. The nodes follow level by level.
typedef struct DatabaseHeader {
    unsigned size;
    NodePosition first; // equal to size if there are no nodes
} DatabaseHeader;

// Match in the queue, sorted by name.
struct QueuedMatch : public FacilityMatch {
    int operator>(const QueuedMatch& other) const;
};

// GLOBAL: FACILITIES 0x207284fc
int g_searchMode = 0x1000;

// GLOBAL: FACILITIES 0x2072ab60
void* g_view = 0;
// GLOBAL: FACILITIES 0x2072ab64
DatabaseHeader* g_header = 0;
// GLOBAL: FACILITIES 0x2072ab68
char* g_database = 0;
// GLOBAL: FACILITIES 0x2072ab6c
int g_databaseEmpty = 0;
// GLOBAL: FACILITIES 0x2072ab70
char g_lastRegion[SETTING_SIZE] = "";
// GLOBAL: FACILITIES 0x2072abd8
char g_lastCountry[SETTING_SIZE] = "";
// GLOBAL: FACILITIES 0x2072ac40
char g_lastState[SETTING_SIZE] = "";
// GLOBAL: FACILITIES 0x2072aca8
char g_lastCity[SETTING_SIZE] = "";
// Nothing in the module uses this value.
// GLOBAL: FACILITIES 0x2072ad0c
int g_unusedSetting = 0;
// GLOBAL: FACILITIES 0x2072ad10
int g_allowGrayErrorDialogs = 0; // only read from the configuration
// GLOBAL: FACILITIES 0x2072ad14
PriorityQueue<QueuedMatch>* g_matches = 0;
// GLOBAL: FACILITIES 0x2072ad18
int g_databaseOpen = 0;
// GLOBAL: FACILITIES 0x2072ad1c
HANDLE g_file = 0;
// GLOBAL: FACILITIES 0x2072ad20
HANDLE g_mapping = 0;

int OpenDatabase(void);
int CreateMatchQueue(void);
int DeleteMatchQueue(void);
int QueueMatch(NodePosition node);
int CollectMatches(FacilityMatches* matches, int unique);
NodePosition FindFirstOfLevel(int type);
int IsInScope(FacilityCriteria* path, NodePosition node);
int HasDescendants(FacilityCriteria* path, NodePosition node);
int HasAncestors(FacilityCriteria* path, NodePosition node);
int FindDescendants(FacilityCriteria* path, NodePosition parent, NodePosition node, unsigned index);
int MatchesPrefix(FacilityCriterion* criterion, NodePosition node);
int MatchesCriterion(FacilityCriterion* criterion, NodePosition node);
int CopyNamedCriteria(FacilityCriteria* source, FacilityCriterion* criterion, FacilityCriteria* target);
int IsUnnamed(FacilityCriterion* criterion);
int CopyCriteria(FacilityCriteria* target, FacilityCriteria* source);
int SortCriteria(FacilityCriteria* criteria);
int CompareCriteria(void* first, void* second);
int CollectPath(NodePosition node, FacilityCriteria* path, FacilityMatches* matches);
int FindOnPath(NodePosition node, FacilityCriterion* criterion, FacilityMatch* match);
NodePosition GetFirstSibling(NodePosition node);
int IsSibling(NodePosition first, NodePosition node, NodePosition* next);

// Finds the nodes that match the criterion and lie below or above the named nodes of
// the path. The name of the criterion only has to match the start of a name.
// Original: FACILITIES.DLL 0x20725470
// FUNCTION: FACILITIES 0x20725470
int FindFacilities(FacilityCriteria* path, FacilityCriterion* criterion, FacilityMatches* matches, int unique)
{
    FacilityCriteria scope = { 0, 0 };
    NodePosition node;

    matches->count = 0;
    matches->items = 0;
    if (OpenDatabase())
        goto failed;
    if (g_databaseEmpty)
        goto failed;
    if (CreateMatchQueue())
        return -1;
    node = FindFirstOfLevel(criterion->type);
    if (CopyCriteria(&scope, path))
        goto failed;
    if (SortCriteria(&scope))
        goto failed;
    if (CopyNamedCriteria(path, criterion, &scope))
        goto failed;
    for (; node; node = NODE(node)->next) {
        if (IsInScope(&scope, node) && MatchesPrefix(criterion, node)) {
            if (QueueMatch(node))
                goto failed;
        }
    }
    if (CollectMatches(matches, unique))
        goto failed;
    if (DeleteMatchQueue())
        goto failed;
    if (ImportTable.api.link->memory_free((void**)&scope.items))
        goto failed;
    return 0;

    // Retail jumps here from all checks and from inside the loop. The result is 0 if the
    // database can be closed.
failed:
    return CloseDatabase() ? -1 : 0;
}

// Original: FACILITIES.DLL 0x20725590
// FUNCTION: FACILITIES 0x20725590
int ReadFacilityNode(NodePosition node, FacilityNode** data, unsigned* size)
{
    unsigned nodeSize = NODE(node)->size + offsetof(FacilityNode, flags);

    *data = 0;
    *size = 0;
    if (node) {
        if (ImportTable.api.link->memory_alloc(1, nodeSize, (void**)data, 0))
            return -1;
        if (ImportTable.api.link->memory_copy(*data, NODE(node), nodeSize))
            return -1;
        *size = nodeSize;
    }
    return 0;
}

// Finds the node and those above it that match the criteria of the path.
// Original: FACILITIES.DLL 0x20725610
// FUNCTION: FACILITIES 0x20725610
int GetFacilityPath(NodePosition node, FacilityCriteria* path, FacilityMatches* matches)
{
    FacilityCriteria sorted = { 0, 0 };
    NodePosition first;

    matches->count = 0;
    matches->items = 0;
    if (CopyCriteria(&sorted, path))
        return -1;
    if (SortCriteria(&sorted))
        return -1;
    // Retail uses the unsorted criteria here.
    first = GetFirstSibling(node);
    if (CollectPath(first, path, matches))
        return -1;
    return ImportTable.api.link->memory_free((void**)&sorted.items) ? -1 : 0;
}

// Original: FACILITIES.DLL 0x207256a0
// FUNCTION: FACILITIES 0x207256a0
int InitDatabase(void)
{
    return LoadSettings() ? -1 : 0;
}

// Original: FACILITIES.DLL 0x207256b0
// FUNCTION: FACILITIES 0x207256b0
int ShutDownDatabase(void)
{
    if (CloseDatabase())
        return -1;
    return SaveSettings() ? -1 : 0;
}

// Original: FACILITIES.DLL 0x207256d0
// FUNCTION: FACILITIES 0x207256d0
int OpenDatabase(void)
{
    char path[MAX_PATH + 1];
    char name[MAX_PATH];
    char folder[MAX_PATH + 1];

    if (!g_databaseOpen) {
        ImportTable.api.link->resource_string_get(IDS_DATABASE_FILE, name, 256);
        if (ImportTable.api.link->file_app_dir(folder))
            return -1;
        if (ImportTable.api.link->file_path_make(path, 0, folder, name))
            return -1;
        g_file = CreateFile(path, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL | FILE_FLAG_RANDOM_ACCESS, NULL);
        if (g_file == INVALID_HANDLE_VALUE)
            return -1;
        g_mapping = CreateFileMapping(g_file, NULL, PAGE_READWRITE, 0, 0, NULL);
        if (g_mapping == NULL) {
            CloseHandle(g_file);
            return -1;
        }
        g_database = (char*)MapViewOfFile(g_mapping, FILE_MAP_READ, 0, 0, 0);
        // Retail goes on without a view and reads from address 0.
        if (g_database == NULL) {
            CloseHandle(g_mapping);
            CloseHandle(g_file);
        }
        g_databaseOpen = 1;
        g_header = (DatabaseHeader*)g_database;
        g_view = g_database;
    }
    g_databaseEmpty = g_header->size == g_header->first;
    return 0;
}

// Original: FACILITIES.DLL 0x20725830
// FUNCTION: FACILITIES 0x20725830
int CloseDatabase(void)
{
    if (g_databaseOpen) {
        if (!UnmapViewOfFile(g_database))
            return -1;
        if (!CloseHandle(g_mapping))
            return -1;
        if (!CloseHandle(g_file))
            return -1;
        g_databaseOpen = 0;
    }
    return 0;
}

// Original: FACILITIES.DLL 0x20725890
// FUNCTION: FACILITIES 0x20725890
int CreateMatchQueue(void)
{
    g_matches = new PriorityQueue<QueuedMatch>(512, 128);
    g_matches->ReleaseItems();
    return 0;
}

// Original: FACILITIES.DLL 0x20725930
// FUNCTION: FACILITIES 0x20725930
int DeleteMatchQueue(void)
{
    delete g_matches;
    return 0;
}

// Original: FACILITIES.DLL 0x207259b0
// FUNCTION: FACILITIES 0x207259b0
int QueueMatch(NodePosition node)
{
    QueuedMatch* match;

    if (ImportTable.api.link->memory_alloc(1, sizeof(FacilityMatch), (void**)&match, 0))
        return -1;
    if (ImportTable.api.link->memory_alloc(1, ImportTable.api.link->string_length(NODE(node)->name) + 1, (void**)&match->name, 0))
        return -1;
    ImportTable.api.link->string_copy(match->name, NODE(node)->name);
    match->node = node;
    match->type = NODE(node)->type;
    g_matches->Insert(match);
    return 0;
}

// Moves the sorted matches from the queue to an array.
// Original: FACILITIES.DLL 0x20725af0
// FUNCTION: FACILITIES 0x20725af0
int CollectMatches(FacilityMatches* matches, int unique)
{
    unsigned count = 0;
    QueuedMatch* match;

    matches->count = 0;
    if (g_matches->Count() == 0) {
        matches->items = 0;
        matches->count = count;
        return 0;
    }
    if (ImportTable.api.link->memory_alloc(1, g_matches->Count() * sizeof(FacilityMatch), (void**)&matches->items, 0))
        return -1;
    match = g_matches->RemoveFirst();
    while (match) {
        if (ImportTable.api.link->memory_copy(&matches->items[count], match, sizeof(FacilityMatch)))
            return -1;
        if (ImportTable.api.link->memory_free((void**)&match))
            return -1;
        match = g_matches->RemoveFirst();
        ++count;
        if (unique) {
            while (match && ImportTable.api.link->string_compare_ignore_case(match->name, matches->items[count - 1].name) == 0) {
                if (ImportTable.api.link->memory_free((void**)&match->name))
                    return -1;
                if (ImportTable.api.link->memory_free((void**)&match))
                    return -1;
                match = g_matches->RemoveFirst();
            }
        }
    }
    matches->count = count;
    return 0;
}

// Original: FACILITIES.DLL 0x20725e20
// FUNCTION: FACILITIES 0x20725e20
inline int QueuedMatch::operator>(const QueuedMatch& other) const
{
    if (ImportTable.api.link->string_compare_ignore_case(name, other.name) > 0)
        return 1;
    return 0;
}

// Original: FACILITIES.DLL 0x20725e50
// FUNCTION: FACILITIES 0x20725e50
NodePosition FindFirstOfLevel(int type)
{
    NodePosition node = g_header->first;

    while (node && LEVEL(NODE(node)->type) < LEVEL(type))
        node = NODE(node)->child;
    return node;
}

// Original: FACILITIES.DLL 0x20725ea0
// FUNCTION: FACILITIES 0x20725ea0
int IsInScope(FacilityCriteria* path, NodePosition node)
{
    if (path && path->count)
        return HasDescendants(path, node) & HasAncestors(path, node);
    return 1;
}

// Checks the criteria for the levels above the node.
// Original: FACILITIES.DLL 0x20725ee0
// FUNCTION: FACILITIES 0x20725ee0
int HasAncestors(FacilityCriteria* path, NodePosition node)
{
    unsigned index;
    unsigned remaining;
    unsigned level = LEVEL(NODE(node)->type);

    for (index = 0; index < path->count; ++index) {
        if (LEVEL(path->items[index].type) >= level)
            break;
    }
    if (index == 0) {
        if (LEVEL(path->items[0].type) > level)
            return 1;
        if (LEVEL(path->items[0].type) == level)
            return MatchesCriterion(&path->items[0], node);
    }
    remaining = index;
    --index;
    do {
        level = LEVEL(path->items[index].type);
        while (LEVEL(NODE(node)->type) > level)
            node = NODE(node)->parent;
        if (!MatchesCriterion(&path->items[index], node))
            return 0;
        --index;
    } while (--remaining);
    return 1;
}

// Checks the criteria for the level of the node and those below.
// Original: FACILITIES.DLL 0x20725fd0
// FUNCTION: FACILITIES 0x20725fd0
int HasDescendants(FacilityCriteria* path, NodePosition node)
{
    unsigned index;
    unsigned level = LEVEL(NODE(node)->type);

    for (index = 0; index < path->count; ++index) {
        if (LEVEL(path->items[index].type) >= level)
            break;
    }
    if (index != path->count) {
        if (LEVEL(path->items[index].type) == level) {
            if (!FindDescendants(path, 0, node, index))
                return 0;
        } else {
            if (!FindDescendants(path, node, NODE(node)->child, index))
                return 0;
        }
    }
    return 1;
}

// Searches the node and its siblings.
// Original: FACILITIES.DLL 0x20726060
// FUNCTION: FACILITIES 0x20726060
int FindDescendants(FacilityCriteria* path, NodePosition parent, NodePosition node, unsigned index)
{
    if (node) {
        unsigned level = LEVEL(path->items[index].type);
        do {
            if (LEVEL(NODE(node)->type) == level) {
                if (MatchesCriterion(&path->items[index], node)) {
                    if (index == path->count - 1)
                        return 1;
                    if (FindDescendants(path, node, NODE(node)->child, index + 1))
                        return 1;
                }
            } else {
                if (FindDescendants(path, node, NODE(node)->child, index))
                    return 1;
            }
            node = NODE(node)->next;
        } while (node && NODE(node)->parent && NODE(node)->parent == parent);
    }
    return 0;
}

// Original: FACILITIES.DLL 0x20726120
// FUNCTION: FACILITIES 0x20726120
int MatchesPrefix(FacilityCriterion* criterion, NodePosition node)
{
    unsigned length;

    if (LEVEL(criterion->type) != LEVEL(NODE(node)->type))
        return 0;
    if ((criterion->type & 0xffff) && criterion->type != NODE(node)->type)
        return 0;
    if (!criterion->name)
        return 1;
    length = ImportTable.api.link->string_length(criterion->name);
    if (length == 0)
        return 1;
    if (ImportTable.api.link->string_length(NODE(node)->name) < length)
        return 0;
    return ImportTable.api.link->memory_compare(NODE(node)->name, criterion->name,
        ImportTable.api.link->string_length(criterion->name)) == 0;
}

// Original: FACILITIES.DLL 0x207261f0
// FUNCTION: FACILITIES 0x207261f0
int MatchesCriterion(FacilityCriterion* criterion, NodePosition node)
{
    if (LEVEL(criterion->type) != LEVEL(NODE(node)->type))
        return 0;
    if ((criterion->type & 0xffff) && criterion->type != NODE(node)->type)
        return 0;
    if (criterion->name && ImportTable.api.link->string_length(criterion->name)) {
        if (ImportTable.api.link->string_compare_ignore_case(NODE(node)->name, criterion->name))
            return 0;
    }
    return 1;
}

// Original: FACILITIES.DLL 0x20726280
// FUNCTION: FACILITIES 0x20726280
int LoadSettings(void)
{
    ImportTable.api.link->configuration_string_get(SETTINGS_SECTION, "REGION", g_lastRegion, sizeof(g_lastRegion));
    ImportTable.api.link->configuration_string_get(SETTINGS_SECTION, "COUNTRY", g_lastCountry, sizeof(g_lastCountry));
    ImportTable.api.link->configuration_string_get(SETTINGS_SECTION, "STATE", g_lastState, sizeof(g_lastState));
    ImportTable.api.link->configuration_string_get(SETTINGS_SECTION, "CITY", g_lastCity, sizeof(g_lastCity));
    ImportTable.api.link->configuration_int_get(SETTINGS_SECTION, "GTL_BUTTON", (unsigned long*)&g_searchMode);
    ImportTable.api.link->configuration_int_get(SETTINGS_SECTION, "ALLOW_GRAY_ERROR_DIALOGS", (unsigned long*)&g_allowGrayErrorDialogs);
    return 0;
}

// Original: FACILITIES.DLL 0x20726330
// FUNCTION: FACILITIES 0x20726330
int SaveSettings(void)
{
    ImportTable.api.link->configuration_string_set(SETTINGS_SECTION, "REGION", g_lastRegion);
    ImportTable.api.link->configuration_string_set(SETTINGS_SECTION, "COUNTRY", g_lastCountry);
    ImportTable.api.link->configuration_string_set(SETTINGS_SECTION, "STATE", g_lastState);
    ImportTable.api.link->configuration_string_set(SETTINGS_SECTION, "CITY", g_lastCity);
    ImportTable.api.link->configuration_int_set(SETTINGS_SECTION, "GTL_BUTTON", g_searchMode);
    return 0;
}

// Replaces the target by the criteria that have a name. The criterion is not used.
// Original: FACILITIES.DLL 0x207263c0
// FUNCTION: FACILITIES 0x207263c0
int CopyNamedCriteria(FacilityCriteria* source, FacilityCriterion* criterion, FacilityCriteria* target)
{
    RecordArray named = { 0, 0, 32, sizeof(FacilityCriterion), 0, 0, 0 };
    unsigned i = 0;

    target->count = 0;
    if (source) {
        while (TRUE) {
            if (i >= source->count)
                break;
            if (!IsUnnamed(&source->items[i])) {
                void* entry = ImportTable.api.link->table_create_entry(&named);
                if (!entry)
                    return -1;
                if (ImportTable.api.link->memory_copy(entry, &source->items[i], sizeof(FacilityCriterion)))
                    return -1;
            }
            ++i;
        }
    }
    if (target->items)
        ImportTable.api.link->memory_free((void**)&target->items);
    target->items = (FacilityCriterion*)named.records;
    target->count = named.count;
    return 0;
}

// Original: FACILITIES.DLL 0x20726490
// FUNCTION: FACILITIES 0x20726490
int IsUnnamed(FacilityCriterion* criterion)
{
    if (!criterion->name)
        return 1;
    return ImportTable.api.link->string_length(criterion->name) == 0;
}

// Original: FACILITIES.DLL 0x207264c0
// FUNCTION: FACILITIES 0x207264c0
int CopyCriteria(FacilityCriteria* target, FacilityCriteria* source)
{
    if (target && source) {
        target->count = source->count;
        if (ImportTable.api.link->memory_alloc(1, source->count * sizeof(FacilityCriterion), (void**)&target->items, 0))
            return -1;
        if (ImportTable.api.link->memory_copy(target->items, source->items, source->count * sizeof(FacilityCriterion)))
            return -1;
    }
    return 0;
}

// Original: FACILITIES.DLL 0x20726530
// FUNCTION: FACILITIES 0x20726530
int SortCriteria(FacilityCriteria* criteria)
{
    ImportTable.api.link->memory_sort(criteria->items, criteria->count, sizeof(FacilityCriterion), CompareCriteria);
    return 0;
}

// Original: FACILITIES.DLL 0x20726560
// FUNCTION: FACILITIES 0x20726560
int CompareCriteria(void* first, void* second)
{
    unsigned a = ((FacilityCriterion*)first)->type;
    unsigned b = ((FacilityCriterion*)second)->type;

    if (a > b)
        return 1;
    return a == b ? 0 : -1;
}

// Original: FACILITIES.DLL 0x20726590
// FUNCTION: FACILITIES 0x20726590
int CollectPath(NodePosition node, FacilityCriteria* path, FacilityMatches* matches)
{
    unsigned count = 0;
    RecordArray table = { 0, 0, 32, sizeof(FacilityMatch), 0, 0, 0 };
    unsigned i;
    FacilityMatch match;

    matches->count = 0;
    for (i = 0; i < path->count; ++i) {
        if (FindOnPath(node, &path->items[i], &match))
            return -1;
        if (match.name) {
            void* entry = ImportTable.api.link->table_create_entry(&table);
            if (!entry)
                return -1;
            if (ImportTable.api.link->memory_copy(entry, &match, sizeof(FacilityMatch)))
                return -1;
            ++count;
        }
    }
    matches->count = count;
    matches->items = (FacilityMatch*)table.records;
    return 0;
}

// Finds the node above the given one, or beside it, that matches the criterion.
// Original: FACILITIES.DLL 0x20726660
// FUNCTION: FACILITIES 0x20726660
int FindOnPath(NodePosition node, FacilityCriterion* criterion, FacilityMatch* match)
{
    match->name = 0;
    match->type = 0;
    match->node = 0;
    if (LEVEL(criterion->type) > LEVEL(NODE(node)->type))
        return 0;
    while (node && LEVEL(NODE(node)->type) > LEVEL(criterion->type))
        node = NODE(node)->parent;
    while (node) {
        FacilityNode* data = NODE(node);
        // A later match replaces the previous one, whose name is lost.
        if (!(data->flags & NODE_HIDDEN) && MatchesCriterion(criterion, node)) {
            if (ImportTable.api.link->memory_alloc(1, ImportTable.api.link->string_length(data->name) + 1, (void**)&match->name, 0))
                return -1;
            ImportTable.api.link->string_copy(match->name, data->name);
            match->type = data->type;
            match->node = node;
        }
        if (!(data->flags & NODE_HAS_SIBLING))
            break;
        node = data->next;
    }
    return 0;
}

// Returns the start of the group of siblings that contains the node.
// Original: FACILITIES.DLL 0x20726760
// FUNCTION: FACILITIES 0x20726760
NodePosition GetFirstSibling(NodePosition node)
{
    NodePosition first;
    NodePosition next;

    if (LEVEL(NODE(node)->type) == 0)
        return g_header->first;
    for (first = NODE(NODE(node)->parent)->child; first < node; first = next) {
        if (IsSibling(first, node, &next))
            return first;
    }
    return first;
}

// Original: FACILITIES.DLL 0x207267c0
// FUNCTION: FACILITIES 0x207267c0
int IsSibling(NodePosition first, NodePosition node, NodePosition* next)
{
    for (;;) {
        if (first == node) {
            *next = first;
            return 1;
        }
        if (!(NODE(first)->flags & NODE_HAS_SIBLING))
            break;
        first = NODE(first)->next;
    }
    *next = NODE(first)->next;
    return 0;
}

// Original: FACILITIES.DLL 0x20726810
// FUNCTION: FACILITIES 0x20726810
int IsStationAhead(const SIF48* latitude, const ANGL48* longitude, unsigned heading, const SIF48* stationLatitude, const ANGL48* stationLongitude)
{
    unsigned short angle;
    short sine, cosine;
    SIF48 meters, stationMeters;
    double x, y;
    double north, stationNorth, east, stationEast;

    angle = (0x40000000 - heading) >> 16;
    ImportTable.utility.link->sinCos(angle, &sine, &cosine);
    ImportTable.utility.link->longitudeToMeters(longitude, latitude, &meters);
    ImportTable.utility.link->longitudeToMeters(stationLongitude, stationLatitude, &stationMeters);
    y = sine;
    x = cosine;
    ImportTable.utility.link->latitudeToDouble(&north, latitude);
    ImportTable.utility.link->latitudeToDouble(&stationNorth, stationLatitude);
    if ((unsigned)stationLongitude->hi > 0x4000000 && (unsigned)stationLongitude->hi < 0xc0000000) {
        // Retail converts the distances from the meridian as if they were angles.
        ImportTable.utility.link->longitudeToDouble(&east, (ANGL48*)&meters);
        ImportTable.utility.link->longitudeToDouble(&stationEast, (ANGL48*)&stationMeters);
    } else {
        ImportTable.utility.link->latitudeToDouble(&east, &meters);
        ImportTable.utility.link->latitudeToDouble(&stationEast, &stationMeters);
    }
    if ((stationNorth - north) * y + (stationEast - east) * x > 0.0)
        return 0;
    return 1;
}

// Original: FACILITIES.DLL 0x20726960
// TEMPLATE: FACILITIES 0x20726960
// PriorityQueue<QueuedMatch>::SiftDown
