#include "dialogs/airport_dialog.h"
#include "module/record_array.h"

#define FIELD_WORD 1
#define FIELD_DWORD 2
#define FIELD_STRING 0
#define TARGET_WORD 2
#define TARGET_DWORD 4
#define TARGET_STRING 7
#define FORMAT_RUNWAY_NUMBER 0x1001b
#define RUNWAY_START 1
#define RUNWAY_LEFT 1
#define RUNWAY_RIGHT 2
#define RUNWAY_CENTER 3
#define AIRPORT_HELP_EVENT 0x1692

// The dialog lists share the layout of FacilityMatches followed by the selection.
extern char g_region[], g_country[], g_state[], g_city[];
extern char g_id[], g_airport[], g_areaName[], g_airportName[];
extern unsigned g_areaNumber, g_fileNumber;
extern int g_areaPosition;
extern AreaAirport g_areaAirport;

// GLOBAL: FACILITIES 0x207282d8
int g_firstSearch = 1;

// GLOBAL: FACILITIES 0x207282e0
FacilityCriterion g_scopes[] = {
    { NODE_REGION, g_region },
    { NODE_COUNTRY, g_country },
    { NODE_STATE, g_state },
    { NODE_CITY, g_city }
};

// GLOBAL: FACILITIES 0x20728300
FacilityCriteria g_scopePath = { 4, g_scopes };

// GLOBAL: FACILITIES 0x20728308
FieldTransfer g_areaFields[] = {
    { 1, FIELD_DWORD, TARGET_DWORD, &g_areaNumber },
    { 1, FIELD_DWORD, TARGET_DWORD, &g_fileNumber },
    { 1, FIELD_DWORD, TARGET_DWORD, &g_areaPosition },
    { 1, FIELD_STRING, TARGET_STRING, g_areaName }
};

// GLOBAL: FACILITIES 0x20728348
FieldTransfer g_airportFields[] = {
    { 1, FIELD_DWORD, TARGET_DWORD, &g_areaAirport.latitude },
    { 1, FIELD_DWORD, TARGET_DWORD, &g_areaAirport.longitude },
    { 1, FIELD_DWORD, TARGET_DWORD, &g_areaAirport.altitude },
    { 1, FIELD_WORD, TARGET_WORD, &g_areaAirport.heading },
    { 1, FIELD_WORD, TARGET_WORD, &g_areaAirport.unknown12 },
    { 1, FIELD_WORD, TARGET_WORD, &g_areaAirport.unknown14 },
    { 1, FIELD_WORD, TARGET_WORD, &g_areaAirport.unknown16 },
    { 1, FIELD_WORD, TARGET_WORD, &g_areaAirport.unknown18 },
    { 1, FIELD_WORD, TARGET_WORD, &g_areaAirport.unknown1a },
    { 1, FIELD_STRING, TARGET_STRING, g_airportName }
};

// GLOBAL: FACILITIES 0x207283e8
double g_fullTurn = 281474976710656.0; // 2^48

// GLOBAL: FACILITIES 0x207283f0
AirportDialog g_airportDialog = {
    0, AcceptFacilityDirectory, AcceptAirport, UpdateSceneryAreas, SelectSearchMode,
    ShowDirectoryFromAirport, SelectRegion, SearchById, SearchAirport, SelectAirport,
    ShowAirportHelp, SEARCH_BY_NAME, 0, 0, g_airport, 1000, { 0, 0 },
    { 0 }, { 0 }, { 0 }, { 0 }, { 0 }, 0, g_id, 1000, { 0, 0 },
    { 0 }, { 0 }, { 0 }, 0, 0
};

// GLOBAL: FACILITIES 0x207284b8
FacilityCriterion g_selectionTypes[] = {
    { NODE_REGION, 0 }, { NODE_COUNTRY, 0 }, { NODE_STATE, 0 },
    { NODE_CITY, 0 }, { NODE_AIRPORT, 0 }, { NODE_AIRPORT_ID, 0 }
};

// GLOBAL: FACILITIES 0x207284e8
FacilityCriteria g_selectionPath = { 6, g_selectionTypes };

// GLOBAL: FACILITIES 0x207284f0
char g_left[] = "L";
// GLOBAL: FACILITIES 0x207284f4
char g_right[] = "R";
// GLOBAL: FACILITIES 0x207284f8
char g_center[] = "C";

// GLOBAL: FACILITIES 0x207286e8
AirportSelection* g_selection = 0;
// GLOBAL: FACILITIES 0x207286f0
char g_areaName[264] = { 0 };
// GLOBAL: FACILITIES 0x207287f8
FacilityMatches g_selectedPath = { 0 };
// Nothing in the module uses the variables with the name unused.
// GLOBAL: FACILITIES 0x20728800
char g_unusedPathData[40] = { 0 };
// GLOBAL: FACILITIES 0x20728828
AreaAirport g_areaAirport = { 0 };
// GLOBAL: FACILITIES 0x20728844
unsigned g_unusedArea = 0;
// GLOBAL: FACILITIES 0x20728848
unsigned g_unusedFile = 0;
// GLOBAL: FACILITIES 0x2072884c
unsigned g_areaNumber = 0;
// GLOBAL: FACILITIES 0x20728850
unsigned g_fileNumber = 0;
// GLOBAL: FACILITIES 0x20728854
int g_areaPosition = 0;
// GLOBAL: FACILITIES 0x20728858
char g_airportName[304] = { 0 };
// GLOBAL: FACILITIES 0x20728988
char g_region[104] = { 0 };
// GLOBAL: FACILITIES 0x207289f0
char g_country[104] = { 0 };
// GLOBAL: FACILITIES 0x20728a58
char g_state[104] = { 0 };
// GLOBAL: FACILITIES 0x20728ac0
char g_city[104] = { 0 };
// GLOBAL: FACILITIES 0x20728b28
char g_emptyScope[8] = { 0 };
// GLOBAL: FACILITIES 0x20728b30
char g_lastAirport[1008] = { 0 };
// GLOBAL: FACILITIES 0x20728f20
char g_lastId[1008] = { 0 };
// GLOBAL: FACILITIES 0x20729310
char g_airport[1008] = { 0 };
// GLOBAL: FACILITIES 0x20729700
char g_id[1008] = { 0 };

// Original: FACILITIES.DLL 0x207224e0
// FUNCTION: FACILITIES 0x207224e0
int ShowAirportDialog(AirportSelection* selection, LATLONALTPBH* position)
{
    g_selection = selection;
    g_airportDialog.position = position;
    if (InitAirportDialog())
        return 0;
    if (ImportTable.api.link->dialog_show(DIALOG_AIRPORT, &g_airportDialog))
        return 0;
    return ClearAirportDialog(&g_airportDialog) ? 0 : g_airportDialog.result;
}

// Original: FACILITIES.DLL 0x20722540
// FUNCTION: FACILITIES 0x20722540
int InitAirportDialog(void)
{
    g_airportDialog.result = 0;
    g_airportDialog.mode = g_searchMode;
    g_firstSearch = 1;
    g_airportDialog.units = ImportTable.global.state->units_of_measure;
    if (g_selection != 0) {
        g_selection->region = 0;
        g_selection->country = 0;
        g_selection->state = 0;
        g_selection->city = 0;
        g_selection->airport = 0;
        // Retail leaves the last member untouched.
    }
    ImportTable.api.link->string_copy(g_region, g_lastRegion);
    ImportTable.api.link->string_copy(g_country, g_lastCountry);
    ImportTable.api.link->string_copy(g_state, g_lastState);
    ImportTable.api.link->string_copy(g_city, g_lastCity);
    // STRING: FACILITIES 0x2072856c
    ImportTable.api.link->string_copy(g_airport, "");
    ImportTable.api.link->string_copy(g_id, "");
    return 0;
}

// Original: FACILITIES.DLL 0x20722630
// FUNCTION: FACILITIES 0x20722630
int AcceptAirport(AirportDialog* dialog)
{
    LATLONALTPBH position;

    g_searchMode = dialog->mode;
    if (dialog->airports.count) {
        switch (dialog->mode) {
        case SEARCH_BY_AREA:
            if (ConvertAreaPosition(dialog->airports.items[dialog->airports.selected].airport, &position))
                return -1;
            PlaceTowerAtRunway(&position);
            if (g_selection) {
                g_selection->region = ImportTable.api.link->string_duplicate(
                    dialog->areas.items[dialog->areas.selected].name);
                g_selection->airport = ImportTable.api.link->string_duplicate(
                    dialog->airports.items[dialog->airports.selected].name);
            }
            break;
        case SEARCH_BY_NAME:
        case SEARCH_BY_ID:
            if (GetSelectedPosition(dialog, &position))
                return -1;
            if (ReadTowerPosition(dialog))
                PlaceTowerAtRunway(&position);
            break;
        }
        // An unknown mode leaves position uninitialized in retail.
        *g_airportDialog.position = position;
        ImportTable.api.link->string_copy(g_lastRegion, g_region);
        ImportTable.api.link->string_copy(g_lastCountry, g_country);
        ImportTable.api.link->string_copy(g_lastState, g_state);
        ImportTable.api.link->string_copy(g_lastCity, g_city);
        ImportTable.api.link->string_copy(g_lastAirport, g_airport);
        ImportTable.api.link->string_copy(g_lastId, g_id);
    }
    return 0;
}

// Original: FACILITIES.DLL 0x207227d0
// FUNCTION: FACILITIES 0x207227d0
int ShowDirectoryFromAirport(void* dialog)
{
    ShowFacilityDirectory();
    return 0;
}

// Original: FACILITIES.DLL 0x207227e0
// FUNCTION: FACILITIES 0x207227e0
int SelectSearchMode(AirportDialog* dialog)
{
    if (ClearAirportDialog(dialog))
        return -1;
    if (SelectRegion(dialog))
        return -1;
    if (SearchById(dialog))
        return -1;
    return SearchAirport(dialog) ? -1 : 0;
}

// Original: FACILITIES.DLL 0x20722830
// FUNCTION: FACILITIES 0x20722830
int SelectRegion(AirportDialog* dialog)
{
    if (StoreScopes(dialog))
        return -1;
    return FillScopeLists(dialog) ? -1 : 0;
}

// Original: FACILITIES.DLL 0x20722860
// FUNCTION: FACILITIES 0x20722860
int SearchById(AirportDialog* dialog)
{
    FacilityCriterion criterion;
    criterion.type = NODE_AIRPORT_ID;
    criterion.name = dialog->id;
    if (FindMatches(&dialog->ids, 0, &criterion, 1))
        return -1;
    dialog->ids.selected = 0;
    return 0;
}

// Original: FACILITIES.DLL 0x207228b0
// FUNCTION: FACILITIES 0x207228b0
int SearchAirport(AirportDialog* dialog)
{
    FacilityCriterion criterion;
    AirportList* airports = &dialog->airports;

    if (FreeAirportMatches(airports, dialog->areaSearch))
        return -1;
    switch (dialog->mode) {
    case SEARCH_BY_AREA:
        if (FreeAirportMatches(airports, dialog->areaSearch))
            return -1;
        if (FillAreaAirports(dialog))
            return -1;
        dialog->areaSearch = 1;
        return 0;
    case SEARCH_BY_NAME:
        criterion.type = NODE_AIRPORT;
        criterion.name = 0;
        if (FindMatches((MatchList*)airports, &g_scopePath, &criterion, 0))
            return -1;
        dialog->areaSearch = 0;
        dialog->airports.selected = 0;
        break;
    case SEARCH_BY_ID:
        if (FindAirportOfId(dialog))
            return -1;
        dialog->areaSearch = 0;
        dialog->airports.selected = 0;
        break;
    }
    return 0;
}

// Original: FACILITIES.DLL 0x20722990
// FUNCTION: FACILITIES 0x20722990
int SelectAirport(AirportDialog* dialog)
{
    if (FreeRunwayList(&dialog->runways))
        return -1;
    if (dialog->mode >= SEARCH_BY_NAME && dialog->mode <= SEARCH_BY_ID && dialog->airports.count)
        if (FillRunwayList(dialog))
            return -1;
    return 0;
}

// Original: FACILITIES.DLL 0x207229e0
// FUNCTION: FACILITIES 0x207229e0
int FreeAirportMatches(AirportList* list, int areaSearch)
{
    unsigned i;
    if (areaSearch) {
        for (i = list->count; i > 0; ) {
            --i;
            if (ImportTable.api.link->memory_free((void**)&list->items[i].airport))
                return -1;
        }
    }
    return ClearMatches((MatchList*)list) ? -1 : 0;
}

// Original: FACILITIES.DLL 0x20722a50
// FUNCTION: FACILITIES 0x20722a50
int ClearMatches(MatchList* list)
{
    list->selected = 0;
    return FreeMatches(list) ? -1 : 0;
}

// Original: FACILITIES.DLL 0x20722a70
// FUNCTION: FACILITIES 0x20722a70
int FreeMatches(MatchList* list)
{
    while (list->count > 0) {
        --list->count;
        if (ImportTable.api.link->memory_free((void**)&list->items[list->count].name))
            return -1;
    }
    return ImportTable.api.link->memory_free((void**)&list->items) ? -1 : 0;
}

// Original: FACILITIES.DLL 0x20722ac0
// FUNCTION: FACILITIES 0x20722ac0
int FindMatches(MatchList* list, FacilityCriteria* path, FacilityCriterion* criterion, int unique)
{
    FacilityMatches matches;

    if (FreeMatches(list))
        return -1;
    if (FindFacilities(path, criterion, &matches, unique))
        return -1;
    if (matches.count && !matches.items[0].name[0]) {
        // Retail discards the empty name without freeing it.
        --matches.count;
        if (ImportTable.api.link->memory_copy(matches.items, matches.items + 1,
                                             matches.count * sizeof(FacilityMatch)))
            return -1;
    }
    list->count = matches.count;
    list->items = matches.items;
    return 0;
}

// Original: FACILITIES.DLL 0x20722b60
// FUNCTION: FACILITIES 0x20722b60
int FillScopeLists(AirportDialog* dialog)
{
    FacilityCriterion criterion;
    criterion.name = 0;
    criterion.type = NODE_REGION;
    if (FindScope(&dialog->regions, &g_scopePath, &criterion, &g_scopePath.items[0].name))
        return -1;
    criterion.type = NODE_COUNTRY;
    if (FindScope(&dialog->countries, &g_scopePath, &criterion, &g_scopePath.items[1].name))
        return -1;
    criterion.type = NODE_STATE;
    if (FindScope(&dialog->states, &g_scopePath, &criterion, &g_scopePath.items[2].name))
        return -1;
    criterion.type = NODE_CITY;
    return FindScope(&dialog->cities, &g_scopePath, &criterion, &g_scopePath.items[3].name) ? -1 : 0;
}

// Temporarily remove the current level from the filter and restore its selection.
// Original: FACILITIES.DLL 0x20722c40
// FUNCTION: FACILITIES 0x20722c40
int FindScope(MatchList* list, FacilityCriteria* path, FacilityCriterion* criterion, char** name)
{
    char* saved = *name;
    int result;

    *name = 0;
    result = FindMatches(list, path, criterion, 1);
    *name = saved;
    if (!name) {
        list->selected = 0;
        return result;
    }
    list->selected = list->count;
    while (list->selected > 0) {
        --list->selected;
        if (!ImportTable.api.link->string_compare(list->items[list->selected].name, *name)) {
            ++list->selected;
            break;
        }
    }
    return result;
}

// Original: FACILITIES.DLL 0x20722cd0
// FUNCTION: FACILITIES 0x20722cd0
int ClearAirportDialog(AirportDialog* dialog)
{
    if (ClearMatches(&dialog->regions))
        return -1;
    if (ClearMatches(&dialog->countries))
        return -1;
    if (ClearMatches(&dialog->states))
        return -1;
    if (ClearMatches(&dialog->cities))
        return -1;
    if (FreeAirportMatches(&dialog->airports, dialog->areaSearch))
        return -1;
    if (ClearMatches(&dialog->ids))
        return -1;
    if (FreeRunwayList(&dialog->runways))
        return -1;
    if (FreeRecordList(&dialog->areas))
        return -1;
    ImportTable.api.link->string_copy(dialog->id, g_emptyScope);
    return 0;
}

// Original: FACILITIES.DLL 0x20722db0
// FUNCTION: FACILITIES 0x20722db0
int FreeRecordList(AreaList* list)
{
    unsigned i;
    for (i = list->count; i > 0; ) {
        --i;
        if (ImportTable.api.link->memory_free((void**)&list->items[i].area))
            return -1;
    }
    return ClearMatches((MatchList*)list) ? -1 : 0;
}

// Original: FACILITIES.DLL 0x20722e10
// FUNCTION: FACILITIES 0x20722e10
int FreeRunwayList(RunwayList* list)
{
    while (list->count > 0) {
        RunwayItem* item = &list->items[--list->count];
        if (ImportTable.api.link->memory_free((void**)&item->name))
            return -1;
        if (ImportTable.api.link->memory_free((void**)&item->position))
            return -1;
    }
    if (list && ImportTable.api.link->memory_free((void**)&list->items))
        return -1;
    list->selected = 0;
    return 0;
}

// Original: FACILITIES.DLL 0x20722e80
// FUNCTION: FACILITIES 0x20722e80
int StoreScopes(AirportDialog* dialog)
{
    if (g_firstSearch) {
        g_firstSearch = 0;
        return 0;
    }
    if (StoreScope(&dialog->regions, g_region))
        return 0;
    if (StoreScope(&dialog->countries, g_country))
        return 0;
    if (StoreScope(&dialog->states, g_state))
        return 0;
    StoreScope(&dialog->cities, g_city);
    return 0;
}

// Original: FACILITIES.DLL 0x20722ef0
// FUNCTION: FACILITIES 0x20722ef0
int StoreScope(MatchList* list, char* name)
{
    if (!list->selected)
        ImportTable.api.link->string_copy(name, g_emptyScope);
    else
        ImportTable.api.link->string_copy(name, list->items[list->selected - 1].name);
    return 0;
}

// Original: FACILITIES.DLL 0x20722f40
// FUNCTION: FACILITIES 0x20722f40
int FindAirportOfId(AirportDialog* dialog)
{
    FacilityCriterion criterion;
    FacilityCriteria path;
    AirportList* airports = &dialog->airports;

    path.items = &criterion;
    path.count = 1;
    criterion.type = NODE_AIRPORT;
    criterion.name = 0;
    if (FreeMatches((MatchList*)airports))
        return -1;
    if (dialog->ids.items)
        if (GetFacilityPath(dialog->ids.items[dialog->ids.selected].node, &path, (FacilityMatches*)airports))
            return -1;
    return 0;
}

// Original: FACILITIES.DLL 0x20722fc0
// FUNCTION: FACILITIES 0x20722fc0
int MoveToPosition(LATLONALTPBH* position)
{
    ImportTable.api.link->memory_copy(&ImportTable.global.state->plane0time.lla, position, sizeof(LATLONALT));
    ImportTable.global.state->plane0time.heading = position->heading;
    ((MainLinkage*)ImportTable.global.state->sim_module_ptr)->limitLatitude();
    UpdateHemispheres();
    ImportTable.global.state->load_all_textures = 8;
    ImportTable.events.link->post(0x14, 0x33, 0);
    ImportTable.global.state->fs_clamp = 7;
    ImportTable.global.state->desired_altitude_set = 1;
    ImportTable.global.state->desired_altitude.i = ImportTable.global.state->plane0time.alt.i;
    ImportTable.global.state->desired_altitude.f = ImportTable.global.state->plane0time.alt.f;
    ImportTable.global.state->desired_heading_set = 2;
    ImportTable.global.state->desired_heading = ImportTable.global.state->plane0time.heading;
    ImportTable.flight.link->saveTemporaryFlight();
    return 0;
}

// Original: FACILITIES.DLL 0x20723090
// FUNCTION: FACILITIES 0x20723090
void UpdateHemispheres(void)
{
    if (ImportTable.global.state->plane0time.lat.i > 0)
        ImportTable.global.state->hemisphere_NS = 2;
    else
        ImportTable.global.state->hemisphere_NS = 3;
    if (ImportTable.global.state->plane0time.lon.hi >= 0x7fffffff)
        ImportTable.global.state->hemisphere_EW = 1;
    else
        ImportTable.global.state->hemisphere_EW = 0;
}

// Original: FACILITIES.DLL 0x207230e0
// FUNCTION: FACILITIES 0x207230e0
int GetSelectedPosition(AirportDialog* dialog, LATLONALTPBH* position)
{
    if (dialog->runways.count) {
        if (ImportTable.api.link->memory_copy(position, dialog->runways.items[dialog->runways.selected].position,
                                              sizeof(*position)))
            return -1;
        if (g_selection) {
            switch (dialog->mode) {
            case SEARCH_BY_ID:
                if (StoreSelection(dialog->ids.items[dialog->ids.selected].node))
                    return -1;
                break;
            case SEARCH_BY_NAME:
                if (StoreSelection(dialog->airports.items[dialog->airports.selected].node))
                    return -1;
                break;
            }
        }
    } else {
        if (ImportTable.api.link->memory_copy(position, &ImportTable.global.state->plane0time, sizeof(*position)))
            return -1;
    }
    return 0;
}

// Gather runway starts from each scenery file that contributes to the airport.
// The retail error paths leave the partial list and the current records allocated.
// Original: FACILITIES.DLL 0x207231a0
// FUNCTION: FACILITIES 0x207231a0
int FillRunwayList(AirportDialog* dialog)
{
    LATLONALTPBH* position;
    FacilityNode* node;
    unsigned index;
    FacilityId* references;
    unsigned size;
    void* records;
    unsigned recordSize;
    RecordArray runways = { 0, 0, 32, sizeof(RunwayItem), 0, 0, 0 };
    unsigned offset;
    char name[100];

    if (ReadFacilityNode(dialog->airports.items[dialog->airports.selected].node, &node, &size))
        return -1;
    references = (FacilityId*)(node->name + node->nameSize);
    for (index = 0; index < (unsigned)node->referenceCount; ++index) {
        if (!ImportTable.scenery.link->readFacilityRecords(&references[index], references[index].position, RECORD_10005,
                &records, &recordSize))
            return -1;
        for (offset = 0; offset < recordSize; ) {
            RunwayStart* start = (RunwayStart*)((char*)records + offset);
            if (start->kind == RUNWAY_START) {
                RunwayItem* item = ImportTable.api.link->table_create_entry(&runways);
                ImportTable.numeric.link->formatValue(&start->number, FORMAT_RUNWAY_NUMBER, name);
                switch (start->side) {
                case RUNWAY_CENTER:
                    ImportTable.api.link->string_concatenate(name, g_center);
                    break;
                case RUNWAY_RIGHT:
                    ImportTable.api.link->string_concatenate(name, g_right);
                    break;
                case RUNWAY_LEFT:
                    ImportTable.api.link->string_concatenate(name, g_left);
                    break;
                }
                item->name = ImportTable.api.link->string_duplicate(name);
                item->type = RUNWAY_START;
                if (ImportTable.api.link->memory_alloc(5, sizeof(*position), (void**)&position, 1))
                    return -1;
                position->lat = start->position.lat;
                position->lon = start->position.lon;
                position->alt = start->position.alt;
                position->heading = start->heading;
                item->position = position;
            }
            offset += start->header.size + sizeof(FacilityRecord);
        }
        if (ImportTable.api.link->memory_free(&records))
            return -1;
    }
    dialog->runways.count = runways.count;
    dialog->runways.selected = 0;
    dialog->runways.items = runways.records;
    if (!dialog->runways.count)
        if (ImportTable.api.link->memory_free((void**)&dialog->runways.items))
            return -1;
    ImportTable.api.link->memory_free((void**)&node);
    return 0;
}

// Original: FACILITIES.DLL 0x20723430
// FUNCTION: FACILITIES 0x20723430
int FillSceneryAreas(AirportDialog* dialog)
{
    void* record = 0;
    unsigned long size = 0;
    RecordArray areas = { 0, 0, 32, sizeof(AreaItem), 0, 0, 0 };

    if (dialog->areas.items)
        FreeRecordList(&dialog->areas);
    dialog->areas.count = 0;
    dialog->areas.items = 0;
    ImportTable.scenery.link->updateDatabase();
    while (ImportTable.scenery.link->nextFacilityGroup(&record, &size)) {
        AreaItem* item = ImportTable.api.link->table_create_entry(&areas);
        if (ImportTable.api.link->memory_alloc(5, sizeof(SceneryArea), (void**)&item->area, 0))
            return -1;
        if (ReadSceneryArea(item->area, record))
            return -1;
        item->name = item->area->name;
        item->type = 0;
    }
    dialog->areas.count = areas.count;
    dialog->areas.items = areas.records;
    dialog->areas.selected = 0;
    return 0;
}

// Original: FACILITIES.DLL 0x20723540
// FUNCTION: FACILITIES 0x20723540
int ReadSceneryArea(SceneryArea* area, void* record)
{
    ImportTable.utility.link->transferFields(record, g_areaFields, 4);
    area->area = g_areaNumber;
    area->file = g_fileNumber;
    area->position = g_areaPosition;
    area->name = ImportTable.api.link->string_duplicate(g_areaName);
    return 0;
}

// Original: FACILITIES.DLL 0x20723590
// FUNCTION: FACILITIES 0x20723590
int FillAreaAirports(AirportDialog* dialog)
{
    void* record = 0;
    unsigned long size = 0;
    RecordArray airports = { 0, 0, 32, sizeof(AirportItem), 0, 0, 0 };

    if (dialog->airports.items)
        if (FreeAirportMatches(&dialog->airports, dialog->areaSearch))
            return -1;
    dialog->airports.count = 0;
    dialog->airports.items = 0;
    if (dialog->areas.count) {
        SceneryArea* area = dialog->areas.items[dialog->areas.selected].area;
        ImportTable.scenery.link->beginFacilityGroup(area->position, area->area, area->file);
        while (ImportTable.scenery.link->nextFacility(&record, &size)) {
            AirportItem* item = ImportTable.api.link->table_create_entry(&airports);
            if (ImportTable.api.link->memory_alloc(5, sizeof(AreaAirport), (void**)&item->airport, 0))
                return -1;
            if (ReadAreaAirport(item->airport, record))
                return -1;
            item->name = item->airport->name;
            item->type = 0;
        }
        dialog->airports.count = airports.count;
        dialog->airports.items = airports.records;
        dialog->airports.selected = 0;
    }
    return 0;
}

// Original: FACILITIES.DLL 0x207236d0
// FUNCTION: FACILITIES 0x207236d0
int ReadAreaAirport(AreaAirport* airport, void* record)
{
    ImportTable.utility.link->transferFields(record, g_airportFields, 10);
    ImportTable.api.link->memory_copy(airport, &g_areaAirport, sizeof(*airport));
    airport->name = ImportTable.api.link->string_duplicate(g_airportName);
    return 0;
}

// The scenery coordinates use seven fractional latitude bits and eight altitude bits.
// Original: FACILITIES.DLL 0x20723720
// FUNCTION: FACILITIES 0x20723720
int ConvertAreaPosition(AreaAirport* airport, LATLONALTPBH* position)
{
    double altitude;
    position->lat.i = airport->latitude >> 7;
    // Retail keeps bits 7 through 14 here, overlapping the integer part.
    position->lat.f = (airport->latitude & 0xff80) << 1;
    position->lon.lo = 0;
    position->lon.hi = airport->longitude;
    altitude = (airport->altitude >> 8) + (airport->altitude & 0xff) / 256.0;
    ImportTable.utility.link->doubleToLatitude(&altitude, &position->alt);
    position->pitch = 0;
    position->bank = 0;
    position->heading = airport->heading << 16;
    return 0;
}

// Original: FACILITIES.DLL 0x207237c0
// FUNCTION: FACILITIES 0x207237c0
int UpdateSceneryAreas(AirportDialog* dialog)
{
    if (FreeRecordList(&dialog->areas))
        return -1;
    if (FreeAirportMatches(&dialog->airports, dialog->areaSearch))
        return -1;
    return FillSceneryAreas(dialog) ? -1 : 0;
}

// Transfer the names to the caller. Retail retains the path array and puts
// the airport ID in the last slot of the selection.
// Original: FACILITIES.DLL 0x20723810
// FUNCTION: FACILITIES 0x20723810
int StoreSelection(NodePosition node)
{
    unsigned i;
    if (GetFacilityPath(node, &g_selectionPath, &g_selectedPath))
        return -1;
    for (i = 0; i < g_selectedPath.count; ++i) {
        char* name = g_selectedPath.items[i].name;
        switch ((unsigned)g_selectedPath.items[i].type) {
        case NODE_REGION:
            g_selection->region = name;
            break;
        case NODE_COUNTRY:
            g_selection->country = name;
            break;
        case NODE_STATE:
            g_selection->state = name;
            break;
        case NODE_CITY:
            g_selection->city = name;
            break;
        case NODE_AIRPORT:
            g_selection->airport = name;
            break;
        case NODE_AIRPORT_ID:
            g_selection->airportId = name;
            break;
        }
    }
    return 0;
}

// Place the tower 30 metres above the start, offset 2000 metres at 35 degrees
// to the heading. Retail retains the tower's existing fractional latitude.
// Original: FACILITIES.DLL 0x207238c0
// FUNCTION: FACILITIES 0x207238c0
void PlaceTowerAtRunway(LATLONALTPBH* position)
{
    short sine, cosine;
    int meters;
    ANGL48 offset;
    double longitude;
    double towerFraction, offsetFraction;

    ImportTable.global.state->tower_position.lat.i = position->lat.i;
    ImportTable.global.state->tower_position.lon.hi = position->lon.hi;
    ImportTable.global.state->tower_position.alt.i = position->alt.i + 30;
    ImportTable.utility.link->sinCos((unsigned short)((position->heading >> 16) + 0x18e2), &sine, &cosine);
    ImportTable.global.state->tower_position.lat.i += (cosine * 2000) >> 16;
    meters = sine * 2000;
    ImportTable.utility.link->shortMetersToLongitude(&meters, &position->lat, &offset);
    longitude = ((towerFraction = ImportTable.global.state->tower_position.lon.lo / 65536.0) +
                 ImportTable.global.state->tower_position.lon.hi) +
                ((offsetFraction = offset.lo / 65536.0) + offset.hi);
    SplitLongitude(&longitude, &ImportTable.global.state->tower_position.lon);
}

// Original: FACILITIES.DLL 0x207239e0
// FUNCTION: FACILITIES 0x207239e0
void SplitLongitude(double* value, ANGL48* longitude)
{
    double angle = *value;
    if (angle < 0.0)
        angle = (g_fullTurn - angle * -65536.0) / 65536.0;
    longitude->hi = (long)angle;
    longitude->lo = (unsigned short)((angle - (long)angle) * 65536.0);
}

// Use the first tower record. With no references retail tests the uninitialized
// record pointer. A failed read leaves the node allocated.
// Original: FACILITIES.DLL 0x20723a40
// FUNCTION: FACILITIES 0x20723a40
int ReadTowerPosition(AirportDialog* dialog)
{
    FacilityNode* node;
    unsigned size;
    unsigned recordSize;
    RunwayStart* record;
    FacilityId* id;
    unsigned i;
    RunwayStart* start;
    int result = 0;

    if (ReadFacilityNode(dialog->airports.items[dialog->airports.selected].node, &node, &size))
        return -1;
    id = (FacilityId*)(node->name + node->nameSize);
    for (i = 0; i < (unsigned)node->referenceCount; ++i, ++id) {
        if (!ImportTable.scenery.link->readFacilityRecords(id, id->position, RECORD_START, (void**)&record, &recordSize))
            return -1;
        if (record)
            break;
    }
    start = record;
    if (start) {
        ImportTable.global.state->tower_position.lat = start->position.lat;
        ImportTable.global.state->tower_position.lon = start->position.lon;
        ImportTable.global.state->tower_position.alt = start->position.alt;
    } else {
        result = -1;
    }
    if (ImportTable.api.link->memory_free((void**)&record))
        return -1;
    if (ImportTable.api.link->memory_free((void**)&node))
        return -1;
    return result;
}

// Original: FACILITIES.DLL 0x20723b90
// FUNCTION: FACILITIES 0x20723b90
int ShowAirportHelp(void)
{
    ImportTable.api.link->application_event(AIRPORT_HELP_EVENT, 0);
    return 0;
}
