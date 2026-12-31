#include "module/imports.h"
#include "database/facility_database.h"
#include "dialogs/dialogs.h"
#include "module/record_array.h"

// Builds the database file from the name indexes of all scenery files. The names are first
// collected in a tree in memory. UpdateFacilityDatabase does this only if the scenery
// files differ from those listed in the file.

#define DIALOG_PROGRESS 3
#define IDS_BUILD_PROGRESS 0xf570
#define MINIMUM_PROGRESS_TIME 4000 // milliseconds

#define MAX_NODE_SIZE 0x1000

// The facilities are on level 0 and the regions on level 4.
#define LEVEL_COUNT 5

// Types for the empty names that stand for a missing level.
#define NODE_NO_REGION 0x10000
#define NODE_NO_COUNTRY 0x20000
#define NODE_NO_STATE 0x30000
#define NODE_NO_CITY 0x40000

#define DATABASE_SIZE 0
#define DATABASE_FIRST_NODE 4
#define DATABASE_FILE_COUNT 8

#define ARRAY_GROWTH 32

#define INIT_ARRAY(array, size) \
    ((array).count = 0, (array).capacity = 0, (array).growth = ARRAY_GROWTH, (array).recordSize = (size), \
        (array).iterationDepth = 0, (array).hasPendingRemovals = 0, (array).records = NULL)

// The nodes stay where they were added. offsets lists their positions in nodes.records,
// sorted by name and type.
typedef struct NodeTable {
    RecordArray offsets; // of unsigned
    RecordArray nodes; // +0x1c, of TreeNode or FacilityLeaf
} NodeTable;
typedef char CheckNodeTable[sizeof(NodeTable) == 0x38 ? 1 : -1];

typedef struct TreeNode {
    char* name; // in the name index of the file
    unsigned type; // NodeType
    RecordArray references; // of FacilityId
    int hasChildren; // +0x24
    NodeTable children; // +0x28
} TreeNode;
typedef char CheckTreeNode[sizeof(TreeNode) == 0x60 ? 1 : -1];

// Start of a TreeNode, for the lowest level.
typedef struct FacilityLeaf {
    char* name;
    unsigned type;
    RecordArray references;
} FacilityLeaf;
typedef char CheckFacilityLeaf[sizeof(FacilityLeaf) == 0x24 ? 1 : -1];

typedef struct NameEntry {
    FacilityRecord record; // RECORD_NAME_ENTRY
    unsigned nodeType; // +0x08
    unsigned position; // +0x0c, of the facility in the file
    char name[1]; // +0x10
} NameEntry;

typedef struct NameIndex {
    int unknown00[5];
    unsigned count; // +0x14
    NameEntry entries[1]; // +0x18, of variable size
} NameIndex;

typedef struct BuildProgress {
    int unknown00;
    int (*accept)(void* dialog);
    int unknown08;
    int open; // +0x0c, 0 closes the dialog
    int unknown10;
    int current; // +0x14
    int total;
    int unknown1c;
    int unknown20;
    char* message;
} BuildProgress;
typedef char CheckBuildProgress[sizeof(BuildProgress) == 0x28 ? 1 : -1];

typedef union NodeBuffer {
    FacilityNode node;
    char data[MAX_NODE_SIZE];
} NodeBuffer;

// Position of the last node in the file for each level.
// GLOBAL: FACILITIES 0x20729af0
unsigned g_lastNodes[LEVEL_COUNT] = { 0 };
// GLOBAL: FACILITIES 0x20729b08
NodeTable g_regions = { 0 };
// GLOBAL: FACILITIES 0x20729b40
NodeBuffer g_nodeBuffer = { 0 };
// GLOBAL: FACILITIES 0x2072ab40
GUID* g_currentFile = 0;
// GLOBAL: FACILITIES 0x2072ab44
TreeNode* g_currentRegion = 0;
// GLOBAL: FACILITIES 0x2072ab48
TreeNode* g_currentCountry = 0;
// GLOBAL: FACILITIES 0x2072ab4c
TreeNode* g_currentState = 0;
// GLOBAL: FACILITIES 0x2072ab50
TreeNode* g_currentCity = 0;
// GLOBAL: FACILITIES 0x2072ab54
FacilityLeaf* g_currentFacility = 0;
// GLOBAL: FACILITIES 0x2072ab58
char g_missingName[4] = { 0 };

int ReadDatabaseFiles(GUID** files, unsigned* count);
int FilesDiffer(GUID* files, unsigned count, GUID* otherFiles, unsigned otherCount);
int BuildDatabase(void);
int ResetTree(void);
int FreeTree(void);
int FreeNodeTable(NodeTable* table, int level);
void ResetCurrentRegion(void);
void ResetCurrentCountry(void);
void ResetCurrentState(void);
void ResetCurrentCity(void);
void ResetCurrentFacility(void);
int AddNames(NameIndex* index);
int AddRegion(char* name, unsigned type, unsigned position);
TreeNode* AddNode(NodeTable* table, unsigned size, char* name, unsigned type, GUID* file, unsigned position);
int AddCountry(char* name, unsigned type, unsigned position);
int AddState(char* name, unsigned type, unsigned position);
int AddCity(char* name, unsigned type, unsigned position);
int AddFacility(NameEntry* entry);
int WriteDatabase(GUID* files, unsigned count);
int WriteValue(AFILE* file, unsigned position, unsigned value);
int ReplaceDatabase(char* name, char* temporaryName);
int WriteNodeTable(AFILE* file, unsigned parent, NodeTable* table, int level);
int WriteNode(AFILE* file, NodeBuffer* buffer, unsigned size, int level, TreeNode* node);
int HasReference(RecordArray* references, GUID* file, unsigned position);
int SetFlagsInFile(AFILE* file, unsigned position, unsigned flags);
int WriteAirportId(AFILE* file, TreeNode* airport, unsigned parent, int level);
int CompareFileIds(void* first, void* second);
int WriteFileIds(AFILE* file, GUID* files, unsigned count);
int SortFileIds(GUID* files, unsigned count);
int RemoveDuplicateFileIds(GUID* files, unsigned* count);

// Retail does not free the lists after an error.
// Original: FACILITIES.DLL 0x20723bb0
// FUNCTION: FACILITIES 0x20723bb0
int UpdateFacilityDatabase(void)
{
    GUID* databaseFiles;
    unsigned databaseCount;
    GUID* files;
    unsigned count;

    if (CloseDatabase())
        return -1;
    if (ReadDatabaseFiles(&databaseFiles, &databaseCount))
        return -1;
    if (!ImportTable.scenery.link->getIndexedFiles(&files, &count))
        return -1;
    if (SortFileIds(files, count))
        return -1;
    if (RemoveDuplicateFileIds(files, &count))
        return -1;
    if (FilesDiffer(databaseFiles, databaseCount, files, count)) {
        if (BuildDatabase())
            return -1;
    }
    if (ImportTable.api.link->memory_free((void**)&databaseFiles))
        return -1;
    return ImportTable.api.link->memory_free((void**)&files) ? -1 : 0;
}

// Reads the scenery files that the database was built from. There are none if the
// database does not exist.
// Original: FACILITIES.DLL 0x20723ca0
// FUNCTION: FACILITIES 0x20723ca0
int ReadDatabaseFiles(GUID** files, unsigned* count)
{
    char name[MAX_PATH];
    AFILE* file;
    unsigned long read;
    unsigned size;

    *files = NULL;
    *count = 0;
    ImportTable.api.link->resource_string_get(IDS_DATABASE_FILE, name, MAX_PATH);
    if (ImportTable.api.link->file_exist(name, TYPE_NONE))
        return 0;
    if (ImportTable.api.link->file_open(&file, name, TYPE_NONE, OPEN_READ))
        return -1;
    if (ImportTable.api.link->file_position_set(file, DATABASE_FILE_COUNT, POSITION_BEGINNING))
        return -1;
    if (ImportTable.api.link->file_read(file, count, sizeof(*count), &read))
        return -1;
    if (read != sizeof(*count))
        return -1;
    size = *count * sizeof(GUID);
    if (ImportTable.api.link->memory_alloc(1, size, (void**)files, 0))
        return -1;
    if (ImportTable.api.link->file_read(file, *files, size, &read))
        return -1;
    if (ImportTable.api.link->file_close(file))
        return -1;
    return read != size ? -1 : 0;
}

// The database also has to be built if its file does not exist.
// Original: FACILITIES.DLL 0x20723e20
// FUNCTION: FACILITIES 0x20723e20
int FilesDiffer(GUID* files, unsigned count, GUID* otherFiles, unsigned otherCount)
{
    char* name;
    unsigned i;

    ImportTable.api.link->resource_string_get_alloc(IDS_DATABASE_FILE, &name);
    if (ImportTable.api.link->file_exist(name, TYPE_NONE)) {
        ImportTable.api.link->memory_free((void**)&name);
        return 1;
    }
    ImportTable.api.link->memory_free((void**)&name);
    if (count != otherCount)
        return 1;
    if (count) {
        for (i = 0; i < otherCount; ++i) {
            if (CompareFileIds(&files[i], &otherFiles[i]))
                return 1;
        }
    }
    return 0;
}

// Shows the progress for at least four seconds. The name indexes stay in memory until the
// file is written because the tree refers to their names.
// Original: FACILITIES.DLL 0x20723ef0
// FUNCTION: FACILITIES 0x20723ef0
int BuildDatabase(void)
{
    int result = 0;
    BuildProgress progress = { 0, AcceptFacilityDirectory, 2, 1, 1, 0, 1, 0, 100, NULL };
    char message[1000];
    RecordArray indexes;
    GUID* files;
    unsigned count;
    unsigned remaining;
    NameIndex* index;
    void** records;
    unsigned long start;

    ImportTable.api.link->resource_string_get(IDS_BUILD_PROGRESS, message, sizeof(message) - 1);
    progress.message = message;
    ImportTable.api.link->dialog_show_modeless(DIALOG_PROGRESS, &progress);
    start = ImportTable.api.link->application_time_get();
    INIT_ARRAY(indexes, sizeof(NameIndex*));
    if (ResetTree())
        goto failed;
    if (!ImportTable.scenery.link->getIndexedFiles(&files, &count))
        return -1;
    if (SortFileIds(files, count))
        return -1;
    if (RemoveDuplicateFileIds(files, &count))
        return -1;

    remaining = count;
    progress.total = count;
    while (remaining > 0) {
        --remaining;
        g_currentFile = &files[remaining];
        if (!ImportTable.scenery.link->readFacilityNameIndex(g_currentFile, (void**)&index))
            goto failed;
        if (AddNames(index))
            goto failed;
        records = (void**)ImportTable.api.link->table_create_entry(&indexes);
        *records = index;
        progress.current = count - remaining;
        ImportTable.api.link->dialog_update_modeless();
    }
    if (WriteDatabase(files, count))
        goto failed;
    if (ImportTable.api.link->memory_free((void**)&files))
        goto failed;

    remaining = indexes.count;
    records = (void**)indexes.records;
    while (remaining > 0) {
        --remaining;
        if (ImportTable.api.link->memory_free(&records[remaining]))
            return -1;
    }
    if (records) {
        if (ImportTable.api.link->memory_free((void**)&records))
            return -1;
    }
    if (FreeTree())
        goto failed;
    goto finished;

    // Retail jumps here from the loops and the checks above, and past it on success.
failed:
    result = -1;
finished:
    while (start + MINIMUM_PROGRESS_TIME > ImportTable.api.link->application_time_get())
        Sleep(0);
    progress.open = 0;
    ImportTable.api.link->dialog_update_modeless();
    return result;
}

// Original: FACILITIES.DLL 0x20724170
// FUNCTION: FACILITIES 0x20724170
int ResetTree(void)
{
    if (FreeTree())
        return -1;
    INIT_ARRAY(g_regions.nodes, sizeof(TreeNode));
    INIT_ARRAY(g_regions.offsets, sizeof(unsigned));
    ResetCurrentRegion();
    return 0;
}

// Original: FACILITIES.DLL 0x207241e0
// FUNCTION: FACILITIES 0x207241e0
int FreeTree(void)
{
    if (FreeNodeTable(&g_regions, LEVEL_COUNT - 1))
        return -1;
    ResetCurrentRegion();
    return 0;
}

// Original: FACILITIES.DLL 0x20724200
// FUNCTION: FACILITIES 0x20724200
int FreeNodeTable(NodeTable* table, int level)
{
    unsigned i = table->nodes.count;
    char* nodes = (char*)table->nodes.records;
    unsigned* offsets = (unsigned*)table->offsets.records;
    TreeNode* node;
    void* references;

    while (i > 0) {
        --i;
        node = (TreeNode*)(nodes + offsets[i]);
        if (level != 0) {
            if (FreeNodeTable(&node->children, level - 1))
                return -1;
        }
        references = node->references.records;
        INIT_ARRAY(node->references, sizeof(FacilityId));
        if (ImportTable.api.link->memory_free(&references))
            return -1;
    }
    INIT_ARRAY(table->offsets, sizeof(unsigned));
    if (level == 0)
        INIT_ARRAY(table->nodes, sizeof(FacilityLeaf));
    else
        INIT_ARRAY(table->nodes, sizeof(TreeNode));
    if (ImportTable.api.link->memory_free((void**)&nodes))
        return -1;
    return ImportTable.api.link->memory_free((void**)&offsets) ? -1 : 0;
}

// A new name on a level ends the current names of the levels below.
// Original: FACILITIES.DLL 0x20724310
// FUNCTION: FACILITIES 0x20724310
void ResetCurrentRegion(void)
{
    g_currentRegion = NULL;
    ResetCurrentCountry();
}

// Original: FACILITIES.DLL 0x20724320
// FUNCTION: FACILITIES 0x20724320
void ResetCurrentCountry(void)
{
    g_currentCountry = NULL;
    ResetCurrentState();
}

// Original: FACILITIES.DLL 0x20724330
// FUNCTION: FACILITIES 0x20724330
void ResetCurrentState(void)
{
    g_currentState = NULL;
    ResetCurrentCity();
}

// Original: FACILITIES.DLL 0x20724340
// FUNCTION: FACILITIES 0x20724340
void ResetCurrentCity(void)
{
    g_currentCity = NULL;
    ResetCurrentFacility();
}

// Original: FACILITIES.DLL 0x20724350
// FUNCTION: FACILITIES 0x20724350
void ResetCurrentFacility(void)
{
    g_currentFacility = NULL;
}

// Original: FACILITIES.DLL 0x20724360
// FUNCTION: FACILITIES 0x20724360
int AddNames(NameIndex* index)
{
    unsigned count = index->count;
    NameEntry* entry = index->entries;

    for (; count > 0; --count) {
        if (entry->record.type != RECORD_NAME_ENTRY)
            return 0;
        switch (entry->nodeType) {
        case NODE_REGION:
            if (AddRegion(entry->name, NODE_REGION, entry->position))
                return -1;
            break;
        case NODE_COUNTRY:
            if (AddCountry(entry->name, NODE_COUNTRY, entry->position))
                return -1;
            break;
        case NODE_STATE:
            if (AddState(entry->name, NODE_STATE, entry->position))
                return -1;
            break;
        case NODE_CITY:
            if (AddCity(entry->name, NODE_CITY, entry->position))
                return -1;
            break;
        case NODE_AIRPORT:
        case NODE_VOR:
        case NODE_NDB:
            AddFacility(entry); // retail ignores errors here
            break;
        }
        entry = (NameEntry*)((char*)(&entry->record + 1) + entry->record.size);
    }
    return 0;
}

// Retail empties the regions again if no region is current.
// Original: FACILITIES.DLL 0x20724450
// FUNCTION: FACILITIES 0x20724450
int AddRegion(char* name, unsigned type, unsigned position)
{
    if (!g_currentRegion) {
        INIT_ARRAY(g_regions.nodes, sizeof(TreeNode));
        INIT_ARRAY(g_regions.offsets, sizeof(unsigned));
    }
    g_currentRegion = AddNode(&g_regions, sizeof(TreeNode), name, type, g_currentFile, position);
    ResetCurrentCountry();
    return 0;
}

// Finds the node with the name and the type or adds it, and adds the reference to it.
// Original: FACILITIES.DLL 0x207244f0
// FUNCTION: FACILITIES 0x207244f0
TreeNode* AddNode(NodeTable* table, unsigned size, char* name, unsigned type, GUID* file, unsigned position)
{
    unsigned* offsets = (unsigned*)table->offsets.records;
    int low = 0;
    char* nodes = (char*)table->nodes.records;
    int high = table->nodes.count - 1;
    unsigned middle;
    int order;
    unsigned i;
    TreeNode* node;
    FacilityId* reference;

    while (low <= high) {
        middle = (unsigned)(low + high) / 2;
        node = (TreeNode*)(nodes + offsets[middle]);
        order = ImportTable.api.link->string_compare(name, node->name);
        if (order == 0 && type != node->type)
            order = type < node->type ? -1 : 1;
        if (order == 0) {
            if (!HasReference(&node->references, file, position)) {
                reference = (FacilityId*)ImportTable.api.link->table_create_entry(&node->references);
                reference->file = *file;
                reference->position = position;
            }
            return node;
        }
        if (order < 0)
            high = middle - 1;
        else
            low = middle + 1;
    }

    node = (TreeNode*)ImportTable.api.link->table_create_entry(&table->nodes);
    node->name = name;
    node->type = type;
    INIT_ARRAY(node->references, sizeof(FacilityId));
    reference = (FacilityId*)ImportTable.api.link->table_create_entry(&node->references);
    reference->file = *file;
    reference->position = position;
    ImportTable.api.link->table_create_entry(&table->offsets);
    offsets = (unsigned*)table->offsets.records;
    for (i = table->offsets.count - 1; i > (unsigned)low; --i)
        offsets[i] = offsets[i - 1];
    offsets[low] = (table->nodes.count - 1) * size;
    return node;
}

// Original: FACILITIES.DLL 0x20724670
// FUNCTION: FACILITIES 0x20724670
int AddCountry(char* name, unsigned type, unsigned position)
{
    if (!g_currentRegion) {
        if (AddRegion(g_missingName, NODE_NO_REGION, 0))
            return -1;
    }
    if (!g_currentCountry && !g_currentRegion->hasChildren) {
        INIT_ARRAY(g_currentRegion->children.nodes, sizeof(TreeNode));
        INIT_ARRAY(g_currentRegion->children.offsets, sizeof(unsigned));
        g_currentRegion->hasChildren = 1;
    }
    g_currentCountry = AddNode(&g_currentRegion->children, sizeof(TreeNode), name, type, g_currentFile, position);
    ResetCurrentState();
    return 0;
}

// Original: FACILITIES.DLL 0x20724780
// FUNCTION: FACILITIES 0x20724780
int AddState(char* name, unsigned type, unsigned position)
{
    if (!g_currentCountry) {
        if (AddCountry(g_missingName, NODE_NO_COUNTRY, 0))
            return -1;
    }
    if (!g_currentState && !g_currentCountry->hasChildren) {
        INIT_ARRAY(g_currentCountry->children.nodes, sizeof(TreeNode));
        INIT_ARRAY(g_currentCountry->children.offsets, sizeof(unsigned));
        g_currentCountry->hasChildren = 1;
    }
    g_currentState = AddNode(&g_currentCountry->children, sizeof(TreeNode), name, type, g_currentFile, position);
    ResetCurrentCity();
    return 0;
}

// Original: FACILITIES.DLL 0x20724890
// FUNCTION: FACILITIES 0x20724890
int AddCity(char* name, unsigned type, unsigned position)
{
    if (!g_currentState) {
        if (AddState(g_missingName, NODE_NO_STATE, 0))
            return -1;
    }
    if (!g_currentCity && !g_currentState->hasChildren) {
        INIT_ARRAY(g_currentState->children.nodes, sizeof(TreeNode));
        INIT_ARRAY(g_currentState->children.offsets, sizeof(unsigned));
        g_currentState->hasChildren = 1;
    }
    g_currentCity = AddNode(&g_currentState->children, sizeof(TreeNode), name, type, g_currentFile, position);
    ResetCurrentFacility();
    return 0;
}

// Original: FACILITIES.DLL 0x207249a0
// FUNCTION: FACILITIES 0x207249a0
int AddFacility(NameEntry* entry)
{
    if (!g_currentCity) {
        if (AddCity(g_missingName, NODE_NO_CITY, 0))
            return -1;
    }
    if (!g_currentFacility && !g_currentCity->hasChildren) {
        INIT_ARRAY(g_currentCity->children.nodes, sizeof(FacilityLeaf));
        INIT_ARRAY(g_currentCity->children.offsets, sizeof(unsigned));
        g_currentCity->hasChildren = 1;
    }
    g_currentFacility = (FacilityLeaf*)AddNode(&g_currentCity->children, sizeof(FacilityLeaf), entry->name,
        entry->nodeType, g_currentFile, entry->position);
    return 0;
}

// Writes a temporary file and replaces the database with it.
// Original: FACILITIES.DLL 0x20724ab0
// FUNCTION: FACILITIES 0x20724ab0
int WriteDatabase(GUID* files, unsigned count)
{
    char name[MAX_PATH + 1];
    char temporaryName[MAX_PATH + 1];
    unsigned header[3]; // written without a value and filled later
    unsigned long written;
    unsigned long position;
    AFILE* file;

    if (ImportTable.api.link->memory_set(g_lastNodes, 0, sizeof(g_lastNodes)))
        return -1;
    ImportTable.api.link->resource_string_get(IDS_DATABASE_FILE, name, MAX_PATH);
    if (ImportTable.api.link->file_name_temp(temporaryName, NULL))
        return -1;
    if (ImportTable.api.link->file_create(&file, temporaryName, TYPE_NONE))
        return -1;
    if (ImportTable.api.link->file_write(file, header, sizeof(header), &written))
        return -1;
    if (written != sizeof(header))
        return -1;
    if (WriteFileIds(file, files, count))
        return -1;
    if (ImportTable.api.link->file_size_get(file, &position))
        return -1;
    if (WriteValue(file, DATABASE_FIRST_NODE, position))
        return -1;
    if (WriteNodeTable(file, 0, &g_regions, LEVEL_COUNT - 1))
        return -1;
    if (ImportTable.api.link->file_size_get(file, &position))
        return -1;
    if (WriteValue(file, DATABASE_SIZE, position))
        return -1;
    if (ImportTable.api.link->file_close(file))
        return -1;
    return ReplaceDatabase(name, temporaryName) ? -1 : 0;
}

// Overwrites a value and returns to the current position.
// Original: FACILITIES.DLL 0x20724ca0
// FUNCTION: FACILITIES 0x20724ca0
int WriteValue(AFILE* file, unsigned position, unsigned value)
{
    unsigned long current;
    unsigned long written;

    if (ImportTable.api.link->file_position_get(file, &current))
        return -1;
    if (ImportTable.api.link->file_position_set(file, position, POSITION_BEGINNING))
        return -1;
    if (ImportTable.api.link->file_write(file, &value, sizeof(value), &written))
        return -1;
    if (written != sizeof(value))
        return -1;
    return ImportTable.api.link->file_position_set(file, current, POSITION_BEGINNING);
}

// Original: FACILITIES.DLL 0x20724d30
// FUNCTION: FACILITIES 0x20724d30
int ReplaceDatabase(char* name, char* temporaryName)
{
    unsigned long attributes;

    if (ImportTable.api.link->file_exist(name, TYPE_NONE) == 0) {
        if (ImportTable.api.link->file_attributes_get(&attributes, name, TYPE_NONE))
            return -1;
        if (ImportTable.api.link->file_attributes_set(FileAttributeNormal, name, TYPE_NONE))
            return -1;
        if (ImportTable.api.link->file_delete(name, TYPE_NONE))
            return -1;
    } else {
        attributes = FileAttributeNormal;
    }
    if (ImportTable.api.link->file_move(name, TYPE_NONE, temporaryName, TYPE_NONE))
        return -1;
    return ImportTable.api.link->file_attributes_set(attributes, name, TYPE_NONE) ? -1 : 0;
}

// Writes the nodes of a table in the order of their names, each followed by its children.
// Original: FACILITIES.DLL 0x20724de0
// FUNCTION: FACILITIES 0x20724de0
int WriteNodeTable(AFILE* file, unsigned parent, NodeTable* table, int level)
{
    unsigned count = table->nodes.count;
    unsigned* offsets = (unsigned*)table->offsets.records;
    char* nodes = (char*)table->nodes.records;
    TreeNode* node;
    void* references;
    unsigned referenceCount;
    unsigned size;
    unsigned i;

    for (i = 0; count > 0; ++i) {
        --count;
        node = (TreeNode*)(nodes + offsets[i]);
        g_nodeBuffer.node.parent = parent;
        g_nodeBuffer.node.next = 0;
        g_nodeBuffer.node.child = 0;
        g_nodeBuffer.node.type = node->type;
        g_nodeBuffer.node.size = 0;
        g_nodeBuffer.node.flags = 0;
        g_nodeBuffer.node.nameSize = ImportTable.api.link->string_length(node->name) + 1;
        referenceCount = node->references.count;
        references = node->references.records;
        g_nodeBuffer.node.referenceCount = referenceCount;
        ImportTable.api.link->string_copy(g_nodeBuffer.node.name, node->name);
        size = referenceCount * sizeof(FacilityId);
        if (ImportTable.api.link->memory_copy(g_nodeBuffer.node.name + g_nodeBuffer.node.nameSize, references, size))
            return -1;
        g_nodeBuffer.node.size = size + g_nodeBuffer.node.nameSize + offsetof(FacilityNode, name) - offsetof(FacilityNode, flags);
        if (WriteNode(file, &g_nodeBuffer, size + g_nodeBuffer.node.nameSize + offsetof(FacilityNode, name), level, node))
            return -1;
        if (node->type == NODE_AIRPORT) {
            if (SetFlagsInFile(file, g_lastNodes[level] + offsetof(FacilityNode, flags), NODE_HAS_SIBLING))
                return -1;
            if (WriteAirportId(file, node, parent, level))
                return -1;
        }
    }
    return 0;
}

// Appends a node and its children and links it to the previous node of the level.
// Original: FACILITIES.DLL 0x20724f50
// FUNCTION: FACILITIES 0x20724f50
int WriteNode(AFILE* file, NodeBuffer* buffer, unsigned size, int level, TreeNode* node)
{
    unsigned long position;
    unsigned long written;

    if (ImportTable.api.link->file_position_get(file, &position))
        return -1;
    if (g_lastNodes[level]) {
        if (WriteValue(file, g_lastNodes[level] + offsetof(FacilityNode, next), position))
            return -1;
    }
    g_lastNodes[level] = position;
    if (ImportTable.api.link->file_write(file, buffer, size, &written))
        return -1;
    if (written != size)
        return -1;
    if (level && node && node->children.nodes.count) {
        if (ImportTable.api.link->file_position_get(file, &position))
            return -1;
    } else {
        position = 0;
    }
    if (WriteValue(file, g_lastNodes[level] + offsetof(FacilityNode, child), position))
        return -1;
    if (position) {
        if (WriteNodeTable(file, g_lastNodes[level], &node->children, level - 1))
            return -1;
    }
    return 0;
}

// Original: FACILITIES.DLL 0x20725080
// FUNCTION: FACILITIES 0x20725080
int HasReference(RecordArray* references, GUID* file, unsigned position)
{
    FacilityId* records = (FacilityId*)references->records;
    unsigned i = references->count;

    while (i > 0) {
        --i;
        if (position == records[i].position && ImportTable.api.link->memory_compare(file, &records[i].file, sizeof(GUID)) == 0)
            return 1;
    }
    return 0;
}

// Original: FACILITIES.DLL 0x207250e0
// FUNCTION: FACILITIES 0x207250e0
int SetFlagsInFile(AFILE* file, unsigned position, unsigned flags)
{
    unsigned long current;
    unsigned long written;
    unsigned long read;
    unsigned value;

    if (ImportTable.api.link->file_position_get(file, &current))
        return -1;
    if (ImportTable.api.link->file_position_set(file, position, POSITION_BEGINNING))
        return -1;
    if (ImportTable.api.link->file_read(file, &value, sizeof(value), &read))
        return -1;
    if (read != sizeof(value))
        return -1;
    value |= flags;
    if (ImportTable.api.link->file_position_set(file, position, POSITION_BEGINNING))
        return -1;
    if (ImportTable.api.link->file_write(file, &value, sizeof(value), &written))
        return -1;
    if (written != sizeof(value))
        return -1;
    return ImportTable.api.link->file_position_set(file, current, POSITION_BEGINNING) ? -1 : 0;
}

// Writes a second node for an airport with its ID as the name.
// Original: FACILITIES.DLL 0x207251f0
// FUNCTION: FACILITIES 0x207251f0
int WriteAirportId(AFILE* file, TreeNode* airport, unsigned parent, int level)
{
    NodeBuffer buffer;
    FacilityId* references = (FacilityId*)airport->references.records;
    FacilityRecord* record;
    unsigned recordSize;
    unsigned size;

    if (!ImportTable.scenery.link->readFacilityRecords(references, references->position, RECORD_NAME, (void**)&record, &recordSize))
        return -1;
    buffer.node.parent = parent;
    buffer.node.next = 0;
    buffer.node.child = 0;
    buffer.node.type = NODE_AIRPORT_ID;
    buffer.node.flags = 0;
    if (record)
        ImportTable.api.link->string_copy(buffer.node.name, (char*)(record + 1));
    else
        ImportTable.api.link->string_copy(buffer.node.name, "");
    buffer.node.nameSize = ImportTable.api.link->string_length(buffer.node.name) + 1;
    buffer.node.referenceCount = airport->references.count;
    size = airport->references.count * sizeof(FacilityId);
    if (ImportTable.api.link->memory_copy(buffer.node.name + buffer.node.nameSize, references, size))
        return -1;
    buffer.node.size = size + buffer.node.nameSize + offsetof(FacilityNode, name) - offsetof(FacilityNode, flags);
    if (WriteNode(file, &buffer, size + buffer.node.nameSize + offsetof(FacilityNode, name), level, NULL))
        return -1;
    return ImportTable.api.link->memory_free((void**)&record) ? -1 : 0;
}

// Original: FACILITIES.DLL 0x20725340
// FUNCTION: FACILITIES 0x20725340
int CompareFileIds(void* first, void* second)
{
    return ImportTable.api.link->memory_compare(first, second, sizeof(GUID));
}

// Original: FACILITIES.DLL 0x20725360
// FUNCTION: FACILITIES 0x20725360
int WriteFileIds(AFILE* file, GUID* files, unsigned count)
{
    unsigned size = count * sizeof(GUID);
    unsigned long written;

    if (WriteValue(file, DATABASE_FILE_COUNT, count))
        return -1;
    if (ImportTable.api.link->file_write(file, files, size, &written))
        return -1;
    return written != size ? -1 : 0;
}

// Original: FACILITIES.DLL 0x207253c0
// FUNCTION: FACILITIES 0x207253c0
int SortFileIds(GUID* files, unsigned count)
{
    ImportTable.api.link->memory_sort(files, count, sizeof(GUID), CompareFileIds);
    return 0;
}

// Retail removes only one of several copies in a row.
// Original: FACILITIES.DLL 0x207253f0
// FUNCTION: FACILITIES 0x207253f0
int RemoveDuplicateFileIds(GUID* files, unsigned* count)
{
    unsigned i;

    if (*count > 1) {
        for (i = 0; i < *count - 1; ++i) {
            if (CompareFileIds(&files[i], &files[i + 1]) == 0) {
                --*count;
                if (ImportTable.api.link->memory_copy(&files[i + 1], &files[i + 2], (*count - i - 1) * sizeof(GUID)))
                    return -1;
            }
        }
    }
    return 0;
}

// Stack probe of the compiler for buffers of a page or more, linked from MSVCRT.LIB.
// LIBRARY: FACILITIES 0x207269f0
// __chkstk
