#include "dialogs/facility_directory.h"
#include "module/record_array.h"

enum {
    SEARCH_AIRPORTS = 1,
    SEARCH_STATIONS = 2,
    FORMAT_LATITUDE = 0x15,
    FORMAT_LONGITUDE = 0x14,
    FORMAT_WHOLE_FEET = 0x1004e,
    FORMAT_SEVEN_DIGITS = 0x1001b,
    AIRPORT_FREQUENCY = 1,
    STATION_VOR = 1,
    STATION_VOR_DME = 2,
    STATION_NDB = 3,
    STATION_ILS = 4,
    STATION_KIND_8 = 8, // Meaning unknown.
    FLAG_VOR = 1,
    FLAG_NDB = 2,
    FLAG_VOR_DME = 4,
    FLAG_KIND_8 = 8,
    RUNWAY_LEFT = 1,
    RUNWAY_RIGHT = 2,
    RUNWAY_HALF_TURN = 18,
    RUNWAY_FULL_TURN = 36
};

typedef struct DirectoryGroup {
    FacilityRecord header;
    int type;
    int unknown0c;
} DirectoryGroup;

// GLOBAL: FACILITIES 0x20728080
char g_decimalPoint = '.';

// GLOBAL: FACILITIES 0x20728088
FacilityDirectory g_facilityDirectory = {
    0, AcceptFacilityDirectory, AcceptFacilityDirectory, SearchFacilityDirectory
};

// GLOBAL: FACILITIES 0x207280c0
FacilityCriterion g_regionCriteria[] = {
    { NODE_REGION }, { NODE_COUNTRY }, { NODE_STATE }
};
// GLOBAL: FACILITIES 0x207280d8
FacilityCriteria g_regionPath = { 3, g_regionCriteria };
// GLOBAL: FACILITIES 0x207280e0
FacilityCriterion g_airportCriterion = { NODE_AIRPORT };
// GLOBAL: FACILITIES 0x207280e8
FacilityCriterion g_nameCriteria[] = {
    { NODE_REGION }, { NODE_COUNTRY }, { NODE_STATE }, { NODE_CITY }
};
// GLOBAL: FACILITIES 0x20728108
FacilityCriteria g_namePath = { 4, g_nameCriteria };
// GLOBAL: FACILITIES 0x20728110
int g_stationTypes[] = { NODE_VOR, NODE_NDB };
// GLOBAL: FACILITIES 0x20728118
FacilityCriterion g_stationCriterion = { NODE_VOR };

// GLOBAL: FACILITIES 0x20728560
FacilityMatches g_facilityNames = { 0 };
// Nothing in the module uses this value.
// GLOBAL: FACILITIES 0x20728568
int g_unusedDirectoryValue = 0;

// Original: FACILITIES.DLL 0x20721040
// FUNCTION: FACILITIES 0x20721040
int ShowFacilityDirectory(void)
{
    if (InitFacilityDirectory())
        return -1;
    return ImportTable.api.link->dialog_show(DIALOG_FACILITY_DIRECTORY, &g_facilityDirectory) ? -1 : 0;
}

// Original: FACILITIES.DLL 0x20721070
// FUNCTION: FACILITIES 0x20721070
int InitFacilityDirectory(void)
{
    g_facilityDirectory.result = 0;
    g_facilityDirectory.airports = NULL;
    g_facilityDirectory.stations = NULL;
    g_facilityDirectory.airportCount = 0;
    g_facilityDirectory.stationCount = 0;
    return 0;
}

// Original: FACILITIES.DLL 0x20721090
// FUNCTION: FACILITIES 0x20721090
int AcceptFacilityDirectory(void* dialog)
{
    return 0;
}

// Original: FACILITIES.DLL 0x207210a0
// FUNCTION: FACILITIES 0x207210a0
int SearchFacilityDirectory(FacilityDirectory* dialog)
{
    if (dialog->searchFlags & SEARCH_AIRPORTS) {
        if (SearchAirports(dialog))
            return -1;
    }
    if (dialog->searchFlags & SEARCH_STATIONS) {
        if (SearchStations(dialog))
            return -1;
    }
    return 0;
}

// Original: FACILITIES.DLL 0x207210e0
// FUNCTION: FACILITIES 0x207210e0
int SearchAirports(FacilityDirectory* dialog)
{
    FacilityMatches matches;
    RecordArray entries = { 0, 0, 32, sizeof(DirectoryAirport), 0, 0, NULL };
    unsigned region;
    unsigned index;

    for (region = 0; region < dialog->regionCount; ++region) {
        if (FindInRegion(dialog->regions[region], dialog->countries[region],
                         dialog->states[region], &g_airportCriterion, &matches))
            return -1;

        for (index = 0; index < matches.count; ++index) {
            DirectoryAirport* entry = ImportTable.api.link->table_create_entry(&entries);
            if (ReadAirportEntry(entry, &matches.items[index]))
                return -1;
        }
        if (ImportTable.api.link->memory_free((void**)&matches.items))
            return -1;
    }

    dialog->airportCount = entries.count;
    dialog->airports = entries.records;
    if (!dialog->airportCount) {
        if (ImportTable.api.link->memory_free((void**)&dialog->airports))
            return -1;
    } else {
        if (SortAirports(dialog->airports, dialog->airportCount, sizeof(DirectoryAirport)))
            return -1;
    }
    return 0;
}

// Original: FACILITIES.DLL 0x20721200
// FUNCTION: FACILITIES 0x20721200
int FindInRegion(char* region, char* country, char* state, FacilityCriterion* criterion, FacilityMatches* matches)
{
    g_regionCriteria[0].name = region;
    g_regionCriteria[1].name = country;
    g_regionCriteria[2].name = state;
    return FindFacilities(&g_regionPath, criterion, matches, 0) ? -1 : 0;
}

// Original: FACILITIES.DLL 0x20721240
// FUNCTION: FACILITIES 0x20721240
int ReadAirportEntry(DirectoryAirport* airport, FacilityMatch* match)
{
    unsigned size;
    FacilityNode* node;
    FacilityId* id;

    if (ReadFacilityNode(match->node, &node, &size))
        return -1;
    if (ReadFacilityNames(&airport->names, match))
        return -1;

    // Retail uses only the first reference and leaves the node allocated.
    id = (FacilityId*)(node->name + node->nameSize);
    if (ReadAirportPosition(airport, id))
        return -1;
    if (ReadAirportId(airport, id))
        return -1;
    if (ReadAirportFrequency(airport, id))
        return -1;
    return ReadRunways(airport, id) ? -1 : 0;
}

// Original: FACILITIES.DLL 0x207212e0
// FUNCTION: FACILITIES 0x207212e0
int ReadFacilityNames(DirectoryNames* names, FacilityMatch* match)
{
    unsigned i;

    if (ImportTable.api.link->memory_set(names, 0, sizeof(*names)))
        return -1;
    if (GetFacilityPath(match->node, &g_namePath, &g_facilityNames))
        return -1;

    // The next lookup overwrites the path without releasing the previous one.
    for (i = 0; i < g_facilityNames.count; ++i) {
        switch ((unsigned)g_facilityNames.items[i].type) {
        case NODE_REGION:
            names->region = ImportTable.api.link->string_duplicate(g_facilityNames.items[i].name);
            break;
        case NODE_COUNTRY:
            names->country = ImportTable.api.link->string_duplicate(g_facilityNames.items[i].name);
            break;
        case NODE_STATE:
            names->state = ImportTable.api.link->string_duplicate(g_facilityNames.items[i].name);
            break;
        case NODE_CITY:
            names->city = ImportTable.api.link->string_duplicate(g_facilityNames.items[i].name);
            break;
        }
    }
    names->facility = ImportTable.api.link->string_duplicate(match->name);
    return 0;
}

// Original: FACILITIES.DLL 0x207213f0
// FUNCTION: FACILITIES 0x207213f0
int ReadAirportPosition(DirectoryAirport* airport, FacilityId* id)
{
    AirportRecord* records;
    unsigned long size;
    if (!ImportTable.scenery.link->readFacilityRecords(id, id->position, RECORD_AIRPORT, (void**)&records, &size))
        return -1;

    if (records && size) {
        ImportTable.numeric.link->formatValue(&records->position.lat, FORMAT_LATITUDE, airport->latitude);
        ImportTable.numeric.link->formatValue(&records->position.lon, FORMAT_LONGITUDE, airport->longitude);
        ImportTable.numeric.link->formatValue(&records->position.alt, FORMAT_WHOLE_FEET, airport->altitude);
    } else {
        ImportTable.api.link->string_copy(airport->latitude, "");
        ImportTable.api.link->string_copy(airport->longitude, "");
        ImportTable.api.link->string_copy(airport->altitude, "");
    }
    return ImportTable.api.link->memory_free((void**)&records) ? -1 : 0;
}

// Original: FACILITIES.DLL 0x207214e0
// FUNCTION: FACILITIES 0x207214e0
int ReadAirportId(DirectoryAirport* airport, FacilityId* id)
{
    FacilityRecord* records;
    unsigned long size;
    if (!ImportTable.scenery.link->readFacilityRecords(id, id->position, RECORD_NAME, (void**)&records, &size))
        return -1;

    if (records && size) {
        ImportTable.api.link->string_copy(airport->id, (char*)(records + 1));
    } else {
        ImportTable.api.link->string_copy(airport->id, "");
    }
    return ImportTable.api.link->memory_free((void**)&records) ? -1 : 0;
}

// Original: FACILITIES.DLL 0x20721570
// FUNCTION: FACILITIES 0x20721570
int ReadAirportFrequency(DirectoryAirport* airport, FacilityId* id)
{
    char* records;
    unsigned offset;
    unsigned long size;
    if (!ImportTable.scenery.link->readFacilityRecords(id, id->position, RECORD_FREQUENCIES, (void**)&records, &size))
        return -1;

    if (records && size) {
        for (offset = 0; offset < size; ) {
            FrequencyRecord* record = (FrequencyRecord*)(records + offset);
            // Retail returns before freeing a matching buffer and leaves the
            // frequency untouched if none of the records matches.
            if (record->kind == AIRPORT_FREQUENCY)
                return FormatFrequency(airport->frequency, record->frequency, 3) ? -1 : 0;
            offset += record->header.size + sizeof(record->header);
        }
    } else {
        ImportTable.api.link->string_copy(airport->frequency, "");
    }
    return ImportTable.api.link->memory_free((void**)&records) ? -1 : 0;
}

// Original: FACILITIES.DLL 0x20721630
// FUNCTION: FACILITIES 0x20721630
int ReadRunways(DirectoryAirport* airport, FacilityId* id)
{
    unsigned long size;
    char* records;
    RecordArray entries;
    unsigned offset;

    if (!ImportTable.scenery.link->readFacilityGroup(id, id->position, RECORD_GROUP, (void**)&records, &size))
        return -1;

    entries.count = 0;
    entries.capacity = 0;
    entries.growth = 32;
    entries.recordSize = sizeof(DirectoryRunway);
    entries.iterationDepth = 0;
    entries.hasPendingRemovals = 0;
    entries.records = NULL;
    offset = sizeof(DirectoryGroup);
    if (records && size) {
        while (offset < size) {
            RunwayRecord* runway = (RunwayRecord*)(records + offset);
            if (runway->header.type == RECORD_RUNWAY) {
                DirectoryRunway* entry = ImportTable.api.link->table_create_entry(&entries);
                if (ReadRunway(entry, records + size, runway))
                    return -1;

                // Reuse the record for the opposite end of the runway.
                entry = ImportTable.api.link->table_create_entry(&entries);
                runway->heading += 0x80000000;
                switch (runway->side) {
                case RUNWAY_LEFT:
                    runway->side = RUNWAY_RIGHT;
                    break;
                case RUNWAY_RIGHT:
                    runway->side = RUNWAY_LEFT;
                    break;
                }
                runway->number -= RUNWAY_HALF_TURN;
                if (runway->number <= 0)
                    runway->number += RUNWAY_FULL_TURN;
                if (ReadRunway(entry, records + size, runway))
                    return -1;

                do {
                    offset += runway->header.size + sizeof(runway->header);
                    runway = (RunwayRecord*)(records + offset);
                } while (offset < size && runway->header.type != RECORD_RUNWAY);
            } else {
                offset += runway->header.size + sizeof(runway->header);
            }
        }
    }
    airport->runwayCount = entries.count;
    airport->runways = entries.records;
    if (!airport->runwayCount) {
        if (ImportTable.api.link->memory_free((void**)&airport->runways))
            return -1;
    }
    return ImportTable.api.link->memory_free((void**)&records) ? -1 : 0;
}

// Original: FACILITIES.DLL 0x207217e0
// FUNCTION: FACILITIES 0x207217e0
int ReadRunway(DirectoryRunway* entry, char* end, RunwayRecord* runway)
{
    entry->surface = runway->surface;
    ImportTable.numeric.link->formatValue(&runway->length, FORMAT_SEVEN_DIGITS, entry->length);
    entry->number = runway->number;
    entry->side = runway->side;
    return ReadRunwayIls(entry, end, runway) ? -1 : 0;
}

// Original: FACILITIES.DLL 0x20721830
// FUNCTION: FACILITIES 0x20721830
int ReadRunwayIls(DirectoryRunway* entry, char* end, RunwayRecord* runway)
{
    int found = 0;
    unsigned frequency;
    char* name;
    StationRecord* station = (StationRecord*)((char*)runway + runway->header.size + sizeof(runway->header));

    // The last qualifying ILS wins. Retail leaves both strings alone on a miss.
    while ((char*)station < end && station->header.type == RECORD_STATION) {
        if (!IsStationAhead(&runway->position.lat, &runway->position.lon, runway->heading,
                            &station->position.lat, &station->position.lon) && station->kind == STATION_ILS) {
            frequency = station->frequency;
            found = 1;
            name = station->id;
        }
        station = (StationRecord*)((char*)station + station->header.size + sizeof(station->header));
    }
    if (found) {
        FormatFrequency(entry->ilsFrequency, frequency, 2);
        ImportTable.api.link->string_copy(entry->ilsName, name);
    }
    return 0;
}

// Original: FACILITIES.DLL 0x207218d0
// FUNCTION: FACILITIES 0x207218d0
int SearchStations(FacilityDirectory* dialog)
{
    FacilityMatches matches;
    RecordArray entries = { 0, 0, 32, sizeof(DirectoryStation), 0, 0, NULL };
    unsigned region;
    unsigned index;
    int* type;

    for (region = 0; region < dialog->regionCount; ++region) {
        for (type = g_stationTypes; type < g_stationTypes + 2; ++type) {
            g_stationCriterion.type = *type;
            if (FindInRegion(dialog->regions[region], dialog->countries[region],
                             dialog->states[region], &g_stationCriterion, &matches))
                return -1;

            for (index = 0; index < matches.count; ++index) {
                DirectoryStation* entry = ImportTable.api.link->table_create_entry(&entries);
                if (ReadStationEntry(entry, &matches.items[index]))
                    return -1;
            }
            if (ImportTable.api.link->memory_free((void**)&matches.items))
                return -1;
        }
    }

    dialog->stations = entries.records;
    dialog->stationCount = entries.count;
    if (!dialog->stationCount) {
        if (ImportTable.api.link->memory_free((void**)&dialog->stations))
            return -1;
    } else {
        if (SortStations(dialog->stations, dialog->stationCount, sizeof(DirectoryStation)))
            return -1;
    }
    return 0;
}

// Original: FACILITIES.DLL 0x20721a20
// FUNCTION: FACILITIES 0x20721a20
int ReadStationEntry(DirectoryStation* station, FacilityMatch* match)
{
    FacilityNode* node;
    unsigned nodeSize;
    unsigned long size;
    FacilityId* id;
    StationRecord* records;
    unsigned offset;
    StationRecord* record;

    if (ReadFacilityNode(match->node, &node, &nodeSize))
        return -1;
    id = (FacilityId*)(node->name + node->nameSize);
    if (!ImportTable.scenery.link->readFacilityRecords(id, id->position, RECORD_STATION, (void**)&records, &size))
        return -1;
    if (ReadFacilityNames(&station->names, match))
        return -1;

    record = records;
    offset = 0;
    if (record && size) {
        ImportTable.numeric.link->formatValue(&record->position.lat, FORMAT_LATITUDE, station->latitude);
        ImportTable.numeric.link->formatValue(&record->position.lon, FORMAT_LONGITUDE, station->longitude);
        ImportTable.numeric.link->formatValue(&record->position.alt, FORMAT_WHOLE_FEET, station->altitude);
        ImportTable.api.link->string_copy(station->id, record->id);
        station->flags = 0;
        while (offset < size) {
            record = (StationRecord*)((char*)records + offset);
            switch (record->kind) {
            case STATION_VOR:
                station->flags |= FLAG_VOR;
                if (FormatFrequency(station->frequency, record->frequency, 2))
                    return -1;
                break;
            case STATION_NDB:
                station->flags |= FLAG_NDB;
                if (FormatNdbFrequency(station->frequency, record->frequency, 1))
                    return -1;
                break;
            case STATION_KIND_8:
                station->flags |= FLAG_VOR_DME | FLAG_KIND_8;
                break;
            case STATION_VOR_DME:
                station->flags |= FLAG_VOR_DME;
                if (FormatFrequency(station->frequency, record->frequency, 2))
                    return -1;
                break;
            }
            offset += record->header.size + sizeof(record->header);
        }
    }

    if (ImportTable.api.link->memory_free((void**)&node))
        return -1;
    if (records && ImportTable.api.link->memory_free((void**)&records))
        return -1;
    return 0;
}

// Original: FACILITIES.DLL 0x20721c30
// FUNCTION: FACILITIES 0x20721c30
int SortAirports(DirectoryAirport* airports, unsigned count, unsigned size)
{
    ImportTable.api.link->memory_sort(airports, count, size, CompareAirports);
    return 0;
}

// Original: FACILITIES.DLL 0x20721c60
// FUNCTION: FACILITIES 0x20721c60
int SortStations(DirectoryStation* stations, unsigned count, unsigned size)
{
    ImportTable.api.link->memory_sort(stations, count, size, CompareStations);
    return 0;
}

// Original: FACILITIES.DLL 0x20721c90
// FUNCTION: FACILITIES 0x20721c90
int CompareStations(void* left, void* right)
{
    DirectoryStation* a = left;
    DirectoryStation* b = right;
    int result;

    if ((a->flags & FLAG_NDB) && !(b->flags & FLAG_NDB))
        return 1;
    if ((b->flags & FLAG_NDB) && !(a->flags & FLAG_NDB))
        return -1;

    // Retail tests the inline ID buffers before comparing the facility names.
    if (a->names.country && b->names.country) {
        result = ImportTable.api.link->string_compare_ignore_case(a->names.country, b->names.country);
        if (result)
            return result;
    }
    if (a->names.state && b->names.state) {
        result = ImportTable.api.link->string_compare_ignore_case(a->names.state, b->names.state);
        if (result)
            return result;
    }
    if (a->id && b->id) {
        result = ImportTable.api.link->string_compare_ignore_case(a->names.facility, b->names.facility);
        if (result)
            return result;
    }
    return 0;
}

// Original: FACILITIES.DLL 0x20721d40
// FUNCTION: FACILITIES 0x20721d40
int CompareAirports(void* left, void* right)
{
    DirectoryAirport* a = left;
    DirectoryAirport* b = right;

    if (a->names.city && b->names.city)
        return ImportTable.api.link->string_compare(a->names.city, b->names.city);
    return 0;
}

// Original: FACILITIES.DLL 0x20721d70
// FUNCTION: FACILITIES 0x20721d70
int FormatNdbFrequency(char* text, unsigned frequency, unsigned decimals)
{
    unsigned digits = frequency << 16;
    unsigned i;

    // Retail writes no trailing null after the final digit.
    text[0] = 0;
    for (i = 0; i < 3; ++i) {
        text[i] = (char)((digits >> 28) & 15) + '0';
        digits <<= 4;
    }
    if (decimals > 0) {
        text[i] = g_decimalPoint;
        text += i + 1;
        for (i = decimals; i > 0; --i) {
            *text = (char)((digits >> 28) & 15) + '0';
            digits <<= 4;
            ++text;
        }
    }
    return 0;
}

// Original: FACILITIES.DLL 0x20721dd0
// FUNCTION: FACILITIES 0x20721dd0
int FormatFrequency(char* text, unsigned frequency, unsigned decimals)
{
    unsigned digits = frequency << 4;
    unsigned i;

    // Retail writes no trailing null after the final digit.
    text[0] = 0;
    for (i = 0; i < 3; ++i) {
        text[i] = (char)((digits >> 28) & 15) + '0';
        digits <<= 4;
    }
    if (decimals > 0) {
        text[i] = g_decimalPoint;
        text += i + 1;
        for (i = decimals; i > 0; --i) {
            *text = (char)((digits >> 28) & 15) + '0';
            digits <<= 4;
            ++text;
        }
    }
    return 0;
}
