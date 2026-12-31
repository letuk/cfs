#ifndef FACILITIES_AIRPORT_DIALOG_H
#define FACILITIES_AIRPORT_DIALOG_H

#include "dialogs/dialogs.h"

typedef enum SearchMode {
    SEARCH_BY_NAME = 0x1000,
    SEARCH_BY_ID = 0x1001,
    SEARCH_BY_AREA = 0x1002
} SearchMode;

// The scope controls reserve index zero for an unrestricted search.
// The airport, ID, runway and area lists use zero-based indices.
typedef struct MatchList {
    unsigned count;
    FacilityMatch* items;
    int selected;
} MatchList;

typedef struct SceneryArea {
    char* name;
    unsigned area;
    unsigned file;
    int position;
} SceneryArea;

typedef struct AreaAirport {
    char* name;
    long latitude;
    unsigned long longitude;
    unsigned long altitude;
    unsigned short heading;
    unsigned short unknown12;
    unsigned short unknown14;
    unsigned short unknown16;
    unsigned short unknown18;
    unsigned short unknown1a;
} AreaAirport;

typedef struct AirportItem {
    char* name;
    int type;
    union {
        NodePosition node;
        AreaAirport* airport;
    };
} AirportItem;

typedef struct AirportList {
    unsigned count;
    AirportItem* items;
    int selected;
} AirportList;

typedef struct AreaItem {
    char* name;
    int type;
    SceneryArea* area;
} AreaItem;

typedef struct AreaList {
    unsigned count;
    AreaItem* items;
    int selected;
} AreaList;

typedef struct RunwayStart {
    FacilityRecord header;
    LATLONALT position;
    unsigned long heading;
    int kind;
    int side;
    unsigned long number;
} RunwayStart;

typedef struct RunwayItem {
    char* name;
    int type;
    LATLONALTPBH* position;
} RunwayItem;

typedef struct RunwayList {
    unsigned count;
    RunwayItem* items;
    int selected;
} RunwayList;

typedef struct AirportDialog {
    int result;
    int (*check)(void*);
    int (*accept)(struct AirportDialog*);
    int (*updateAreas)(struct AirportDialog*);
    int (*selectMode)(struct AirportDialog*);
    int (*showDirectory)(void*);
    int (*selectRegion)(struct AirportDialog*);
    int (*searchById)(struct AirportDialog*);
    int (*searchAirport)(struct AirportDialog*);
    int (*selectAirport)(struct AirportDialog*);
    int (*help)(void);
    int mode;
    int units;
    int unknown34;
    char* airport;
    int airportSize;
    int unknown40[2];
    MatchList regions;
    MatchList countries;
    MatchList states;
    MatchList cities;
    AirportList airports;
    int unknown84;
    char* id;
    int idSize;
    int unknown90[2];
    MatchList ids;
    RunwayList runways;
    AreaList areas;
    int unknownbc;
    int areaSearch;
    LATLONALTPBH* position;
} AirportDialog;

typedef char CheckAirportDialog[sizeof(AirportDialog) == 0xc8 &&
    offsetof(AirportDialog, airports) == 0x78 && offsetof(AirportDialog, id) == 0x88 &&
    offsetof(AirportDialog, areas) == 0xb0 && offsetof(AirportDialog, areaSearch) == 0xc0 ? 1 : -1];

int InitAirportDialog(void);
int AcceptAirport(AirportDialog* dialog);
int ShowDirectoryFromAirport(void* dialog);
int SelectSearchMode(AirportDialog* dialog);
int SelectRegion(AirportDialog* dialog);
int SearchById(AirportDialog* dialog);
int SearchAirport(AirportDialog* dialog);
int SelectAirport(AirportDialog* dialog);
int FreeAirportMatches(AirportList* list, int areaSearch);
int ClearMatches(MatchList* list);
int FreeMatches(MatchList* list);
int FindMatches(MatchList* list, FacilityCriteria* path, FacilityCriterion* criterion, int unique);
int FillScopeLists(AirportDialog* dialog);
int FindScope(MatchList* list, FacilityCriteria* path, FacilityCriterion* criterion, char** name);
int ClearAirportDialog(AirportDialog* dialog);
int FreeRecordList(AreaList* list);
int FreeRunwayList(RunwayList* list);
int StoreScopes(AirportDialog* dialog);
int StoreScope(MatchList* list, char* name);
int FindAirportOfId(AirportDialog* dialog);
int GetSelectedPosition(AirportDialog* dialog, LATLONALTPBH* position);
int FillRunwayList(AirportDialog* dialog);
int FillSceneryAreas(AirportDialog* dialog);
int ReadSceneryArea(SceneryArea* area, void* record);
int FillAreaAirports(AirportDialog* dialog);
int ReadAreaAirport(AreaAirport* airport, void* record);
int ConvertAreaPosition(AreaAirport* airport, LATLONALTPBH* position);
int UpdateSceneryAreas(AirportDialog* dialog);
int StoreSelection(NodePosition node);
void PlaceTowerAtRunway(LATLONALTPBH* position);
void SplitLongitude(double* value, ANGL48* longitude);
int ReadTowerPosition(AirportDialog* dialog);
int ShowAirportHelp(void);

#endif
