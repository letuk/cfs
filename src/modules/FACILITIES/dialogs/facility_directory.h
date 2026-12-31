#ifndef FACILITIES_FACILITY_DIRECTORY_H
#define FACILITIES_FACILITY_DIRECTORY_H

#include "dialogs/dialogs.h"

typedef struct DirectoryNames {
    char* region;
    char* country;
    char* state;
    char* city;
    char* facility;
} DirectoryNames;

typedef struct DirectoryRunway {
    int number;
    int side;
    int surface;
    char length[8];
    char ilsFrequency[11];
    char ilsName[13];
} DirectoryRunway;

typedef struct DirectoryAirport {
    DirectoryNames names;
    char id[11];
    char latitude[21];
    char longitude[21];
    char altitude[8];
    char frequency[11];
    int runwayCount;
    DirectoryRunway* runways;
} DirectoryAirport;

typedef struct DirectoryStation {
    DirectoryNames names;
    char id[11];
    char latitude[21];
    char longitude[21];
    char altitude[8];
    char frequency[11];
    unsigned flags;
} DirectoryStation;

typedef struct FacilityDirectory {
    int result;
    int (*check)(void*);
    int (*accept)(void*);
    int (*search)(struct FacilityDirectory*);
    unsigned regionCount;
    char** regions;
    char** countries;
    char** states;
    unsigned searchFlags;
    int airportCount;
    DirectoryAirport* airports;
    int stationCount;
    DirectoryStation* stations;
    int unknown34;
} FacilityDirectory;

typedef char CheckDirectorySizes[sizeof(DirectoryRunway) == 0x2c &&
    sizeof(DirectoryAirport) == 0x64 && sizeof(DirectoryStation) == 0x60 &&
    sizeof(FacilityDirectory) == 0x38 ? 1 : -1];

// Records in FE's variable-length group buffer include the eight-byte header.
typedef struct AirportRecord {
    FacilityRecord header;
    LATLONALT position;
} AirportRecord;

typedef struct RunwayRecord {
    FacilityRecord header;
    LATLONALT position;
    unsigned heading;
    int startType;
    unsigned length;
    int unknown2c;
    int side;
    int number;
    int surface;
} RunwayRecord;

typedef struct StationRecord {
    FacilityRecord header;
    LATLONALT position;
    int unknown20;
    unsigned frequency;
    int kind;
    int unknown2c[3];
    char id[1];
} StationRecord;

typedef struct FrequencyRecord {
    FacilityRecord header;
    unsigned frequency;
    int kind;
} FrequencyRecord;

int InitFacilityDirectory(void);
int SearchFacilityDirectory(FacilityDirectory* dialog);
int SearchAirports(FacilityDirectory* dialog);
int FindInRegion(char* region, char* country, char* state, FacilityCriterion* criterion, FacilityMatches* matches);
int ReadAirportEntry(DirectoryAirport* airport, FacilityMatch* match);
int ReadFacilityNames(DirectoryNames* names, FacilityMatch* match);
int ReadAirportPosition(DirectoryAirport* airport, FacilityId* id);
int ReadAirportId(DirectoryAirport* airport, FacilityId* id);
int ReadAirportFrequency(DirectoryAirport* airport, FacilityId* id);
int ReadRunways(DirectoryAirport* airport, FacilityId* id);
int ReadRunway(DirectoryRunway* entry, char* end, RunwayRecord* runway);
int ReadRunwayIls(DirectoryRunway* entry, char* end, RunwayRecord* runway);
int SearchStations(FacilityDirectory* dialog);
int ReadStationEntry(DirectoryStation* station, FacilityMatch* match);
int SortAirports(DirectoryAirport* airports, unsigned count, unsigned size);
int SortStations(DirectoryStation* stations, unsigned count, unsigned size);
int CompareStations(void* left, void* right);
int CompareAirports(void* left, void* right);
int FormatNdbFrequency(char* text, unsigned frequency, unsigned decimals);
int FormatFrequency(char* text, unsigned frequency, unsigned decimals);

#endif
