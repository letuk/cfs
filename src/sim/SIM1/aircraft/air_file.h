#ifndef SIM1_AIR_FILE_H
#define SIM1_AIR_FILE_H

#include "module/state.h"
#include "dynamics/tables.h"
#include "ground/contact.h"

// Private output of the AIR record reader. On-disk fields can be less
// aligned than these structures and several records need unit conversion.
#pragma pack(push, 4)
struct AirEngine {
    double displacement, compression;
    int cylinders;
    double parameters[4];
    int flags;
    double pressure1, pressure2;
    double limits[3];
    int options;
    double pressure3, factor;
};
struct AirPropeller {
    int type;
    double diameter, inertia;
    double maximumPitch, minimumPitch;
    double parameters[3];
    double angle, factor;
};
struct AirGeometry {
    int reference;
    short length, span, dimensions[3];
    int area;
    short offsets[2];
};
#pragma pack(pop)
#pragma pack(push, 2)
struct AirTurbine {
    short parameters[11];
    int reference;
    short limits[4];
    int scales[2];
    short settings[2];
    int value;
};
struct AirPosition {
    short x, y, z;
};
struct EnginePositionFeet {
    double x, y, z;
};
typedef unsigned AirStationRecord[14];
struct AirStation {
    AirStationRecord data;
    unsigned char reserved[24];
};
struct AirFile {
    unsigned category;
    int flag259;
    short record768[6];
    AirPosition position;
    short unknown1a;
    int positionValue, positionAngle;
    FUEL_TANKS tanks;
    unsigned char unknown7c[0x290 - 0x7c];
    short fuelDensity;
    unsigned char unknown292[0x33c - 0x292];
    short record789;
    unsigned char unknown33e[0x1218 - 0x33e];
    int hasEngine;
    AirEngine engine;
    int hasPropeller;
    AirPropeller propeller;
    unsigned char unknown12e0[0x1420 - 0x12e0];
    AircraftCurve<5> correction[8];
    unsigned char unknown16c0[16];
    double scales[3];
    unsigned char unknown16e8[8];
    AirGeometry geometry;
    short values4613[5], values4614[4];
    AirTurbine turbine;
    AirStation stations[15];
    int gearFlags[2];
    ContactPoint contacts[10];
    int gearParameters[6];
    int wheelCount;
    AirPosition enginePosition[4];
    EnginePositionFeet engineFeet[4];
    unsigned char unknown23f0[0x30e6 - 0x23f0];
    unsigned char model;
    unsigned char unknown30e7[0x3102 - 0x30e7];
    unsigned emptyWeight;
    unsigned char unknown3106[0x31e4 - 0x3106];
    unsigned char fixedWing[140];
    unsigned char unknown3270[0x3540 - 0x3270];
};
#pragma pack(pop)

typedef char CheckAirFile0[sizeof(AirEngine) == 116 ? 1 : -1];
typedef char CheckAirFile1[sizeof(AirPropeller) == 76 ? 1 : -1];
typedef char CheckAirFile2[sizeof(AirTurbine) == 50 ? 1 : -1];
typedef char CheckAirFile3[sizeof(AirGeometry) == 24 ? 1 : -1];
typedef char CheckAirFile4[sizeof(AirFile) == 0x3540 ? 1 : -1];
typedef char CheckAirFile5[offsetof(AirFile, tanks) == 0x24 ? 1 : -1];
typedef char CheckAirFile6[offsetof(AirFile, hasPropeller) == 0x1290 ? 1 : -1];
typedef char CheckAirFile7[offsetof(AirFile, correction) == 0x1420 ? 1 : -1];
typedef char CheckAirFile8[offsetof(AirFile, geometry) == 0x16f0 ? 1 : -1];
typedef char CheckAirFile9[offsetof(AirFile, stations) == 0x174c ? 1 : -1];
typedef char CheckAirFile10[offsetof(AirFile, contacts) == 0x1c04 ? 1 : -1];
typedef char CheckEnginePositions[offsetof(AirFile, enginePosition) == 0x2378 ? 1 : -1];
typedef char CheckAirFile11[offsetof(AirFile, engineFeet) == 0x2390 ? 1 : -1];
typedef char CheckAirFile12[offsetof(AirFile, fixedWing) == 0x31e4 ? 1 : -1];

typedef void AirReader(AirFile*, void*, const void*, unsigned);
AirReader ReadAirFlag, ReadAirPosition, ReadTankCapacities, ReadAirWord, ReadFixedWing;
AirReader ReadAirEngine, ReadAirPropeller, ReadAirTurbine, ReadEnginePositions;
AirReader ReadWheelContacts, ReadBodyContacts, ReadAirStations, ReadAirGeometry;
AirReader ReadAirRecord4613, ReadAirRecord4614;
void ApplyAirTransfers(AirFile* data);
void StartAircraft();
int ActivateAircraft(AirFile* data);
int LoadAircraft(AIRCRAFT_CONTAINER* aircraft);
int LoadCurrentAircraft();
int LoadAirFile(AIRCRAFT_CONTAINER* aircraft, AirFile* data);

#endif
