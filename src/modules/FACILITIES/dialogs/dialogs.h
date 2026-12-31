#ifndef FACILITIES_DIALOGS_H
#define FACILITIES_DIALOGS_H

#include "database/facility_database.h"

#ifdef __cplusplus
extern "C" {
#endif

// Dialogs of the dialog module. dialog_show takes the ID and a parameter block, whose
// function pointers the dialog calls.
#define DIALOG_FACILITY_DIRECTORY 0x1307
#define DIALOG_POSITION 0x1308
#define DIALOG_AIRPORT 0x1309

// Names of a selected airport. The caller frees them.
typedef struct AirportSelection {
    char* region;
    char* country;
    char* state;
    char* city;
    char* airport;
    char* airportId; // +0x14
} AirportSelection;

int ShowFacilityDirectory(void); // 0x20721040, Linkage +0x30
int AcceptFacilityDirectory(void* dialog); // 0x20721090, does nothing. Other dialogs use it too
int ShowPositionDialog(void); // 0x20721e30, Linkage +0x28
int ShowAirportDialog(AirportSelection* selection, LATLONALTPBH* position); // 0x207224e0, Linkage +0x24, order of arguments as in retail
int MoveToPosition(LATLONALTPBH* position); // 0x20722fc0, Linkage +0x34
void UpdateHemispheres(void); // 0x20723090

#ifdef __cplusplus
}
#endif

#endif
