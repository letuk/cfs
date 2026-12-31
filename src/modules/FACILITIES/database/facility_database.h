#ifndef FACILITIES_FACILITY_DATABASE_H
#define FACILITIES_FACILITY_DATABASE_H

#include "module/imports.h"

#ifdef __cplusplus
extern "C" {
#endif

#define IDS_DATABASE_FILE 0x9101 // name of the database file

// The database is a file that names all facilities of the scenery files. Its nodes form
// a tree: region, country, state, city and the facilities of a city. The module maps the
// file into memory. Names and types are reconstructions.
typedef enum NodeType { // the high word is the level in the tree
    NODE_REGION = 0x10001,
    NODE_COUNTRY = 0x20001,
    NODE_STATE = 0x30001,
    NODE_CITY = 0x40001,
    NODE_AIRPORT = 0x50001,
    NODE_AIRPORT_ID = 0x50002, // the search for airports by ID uses it
    NODE_VOR = 0x50003,
    NODE_NDB = 0x50004
} NodeType;

typedef enum NodeFlags {
    NODE_HIDDEN = 1, // GetFacilityPath ignores the node
    NODE_HAS_SIBLING = 2 // next is a node with the same parent
} NodeFlags;

// Position of a node in the file, 0 for none.
typedef unsigned NodePosition;

typedef struct FacilityNode {
    NodePosition parent;
    NodePosition next; // +0x04, on the same level
    NodePosition child; // +0x08
    int type; // +0x0c, NodeType
    int size; // +0x10, of the data behind this member
    int flags; // +0x14, NodeFlags
    int nameSize; // +0x18, with the terminator
    int referenceCount; // +0x1c
    char name[1]; // +0x20, followed by the references as FacilityId
} FacilityNode;

typedef struct FacilityCriterion {
    int type; // NodeType. A low word of 0 accepts all types of the level
    char* name; // NULL or empty for any
} FacilityCriterion;

typedef struct FacilityCriteria {
    unsigned count;
    FacilityCriterion* items;
} FacilityCriteria;

// The caller frees the names and the array.
typedef struct FacilityMatch {
    char* name;
    int type;
    NodePosition node;
} FacilityMatch;

typedef struct FacilityMatches {
    unsigned count;
    FacilityMatch* items;
} FacilityMatches;

// These return 0 or -1 for an error. unique leaves out matches with the same name.
int FindFacilities(FacilityCriteria* path, FacilityCriterion* criterion, FacilityMatches* matches, int unique); // 0x20725470, Linkage +0x18
int ReadFacilityNode(NodePosition node, FacilityNode** data, unsigned* size); // 0x20725590, Linkage +0x20, the caller frees data
int GetFacilityPath(NodePosition node, FacilityCriteria* path, FacilityMatches* matches); // 0x20725610, Linkage +0x1c
int InitDatabase(void); // 0x207256a0
int ShutDownDatabase(void); // 0x207256b0
int CloseDatabase(void); // 0x20725830
int LoadSettings(void); // 0x20726280
int SaveSettings(void); // 0x20726330
// Checks whether a station lies behind the end of a runway.
int IsStationAhead(const SIF48* latitude, const ANGL48* longitude, unsigned heading, const SIF48* stationLatitude, const ANGL48* stationLongitude); // 0x20726810

int UpdateFacilityDatabase(void); // 0x20723bb0, Linkage +0x2c

// Settings in the section FACILITIES. The names are the last selection.
extern int g_searchMode; // 0x207284fc, SearchMode of the airport dialog
extern char g_lastRegion[]; // 0x2072ab70
extern char g_lastCountry[]; // 0x2072abd8
extern char g_lastState[]; // 0x2072ac40
extern char g_lastCity[]; // 0x2072aca8

#ifdef __cplusplus
}
#endif

#endif
