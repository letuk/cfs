#ifndef FACILITIES_POSITION_DIALOG_H
#define FACILITIES_POSITION_DIALOG_H

#include "dialogs/dialogs.h"

typedef struct PositionEdit {
    int status;
    char* text;
    int size;
    char* minimum;
    char* maximum;
} PositionEdit;

typedef struct PositionCoordinate {
    int status;
    char* text;
    int size;
    char* minimum;
    char* maximum;
    int changed;
} PositionCoordinate;

typedef struct PositionDialog {
    int result;
    int (*check)(struct PositionDialog*);
    int (*accept)(struct PositionDialog*);
    int (*copyAircraftToTower)(struct PositionDialog*);
    int (*selectFlight)(struct PositionDialog*);
    int (*showDirectory)(void*);
    int unknown18;
    int units;
    PositionCoordinate towerLatitude;
    PositionCoordinate towerLongitude;
    PositionEdit towerAltitude;
    PositionCoordinate aircraftLatitude;
    PositionCoordinate aircraftLongitude;
    PositionCoordinate aircraftAltitude;
    PositionEdit heading;
    PositionEdit speed;
} PositionDialog;

typedef char CheckPositionDialog[sizeof(PositionDialog) == 0xd4 ? 1 : -1];

int InitPositionDialog(void);
int AcceptPosition(PositionDialog* dialog);
int CheckPosition(PositionDialog* dialog);
int CopyAircraftToTower(PositionDialog* dialog);
int SelectFlight(PositionDialog* dialog);
int LoadPosition(void);
int ShowDirectoryFromAirport(void* dialog);

#endif
