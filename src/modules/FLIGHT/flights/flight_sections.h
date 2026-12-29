#ifndef FLIGHT_SECTIONS_H
#define FLIGHT_SECTIONS_H

#include "module/functions.h"

enum {
    FLIGHT_FOLDER_PILOTS = 0x9002,
    FLIGHT_FOLDER_SITUATIONS = 0x9004,
    FLIGHT_DEFAULT_NAME = 0x901a,
    FLIGHT_TEMPORARY_NAME = 0x2201,
    FLIGHT_DEFAULT_MISSING = 0xf461
};

void LoadMainSection(FlightFile* file);
void SaveMainSection(FlightFile* file);
void LoadTowerSection(FlightFile* file);
void SaveTowerSection(FlightFile* file);
void LoadTrackSection(FlightFile* file);
void SaveTrackSection(FlightFile* file);
void LoadControlsSection(FlightFile* file);
void SaveControlsSection(FlightFile* file);
void LoadOptionsSection(FlightFile* file);
void SaveOptionsSection(FlightFile* file);
void LoadDynamicSection(FlightFile* file);
void SaveDynamicSection(FlightFile* file);
void LoadEFISSection(FlightFile* file);
void SaveEFISSection(FlightFile* file);
void LoadAvionicsSection(FlightFile* file);
void SaveAvionicsSection(FlightFile* file);
void LoadAutoPilotSection(FlightFile* file);
void SaveAutoPilotSection(FlightFile* file);
void LoadSlewSection(FlightFile* file);
void SaveSlewSection(FlightFile* file);
void LoadRealismSection(FlightFile* file);
void SaveRealismSection(FlightFile* file);
void LoadCrashSection(FlightFile* file);
void SaveCrashSection(FlightFile* file);
void LoadPlaneSection(FlightFile* file);
void SavePlaneSection(FlightFile* file);

// Values of the [Plane] section whose format differs from GLOBAL, defined in flight_sections.c.
extern double g_pitch; // 0x2075ece8
extern double g_heading; // 0x2075ecf0
extern char g_aircraftTitle[MAX_PATH]; // 0x2075ed00
extern double g_bank; // 0x2075ee08

// flights/flight_variables.c
extern FlightVariable g_mainVariables[]; // 0x2075ca90
extern FlightVariable g_towerVariables[]; // 0x2075cb08
extern FlightVariable g_trackVariables[]; // 0x2075cb68
extern FlightVariable g_controlVariables[]; // 0x2075cbc8
extern FlightVariable g_optionVariables[]; // 0x2075ce18
extern FlightVariable g_dynamicVariables[]; // 0x2075d010
extern FlightVariable g_efisVariables[]; // 0x2075d130
extern FlightVariable g_avionicsVariables[]; // 0x2075d210
extern FlightVariable g_autopilotVariables[]; // 0x2075d2e8
extern FlightVariable g_slewVariables[]; // 0x2075d510
extern FlightVariable g_realismVariables[]; // 0x2075d5d0
extern FlightVariable g_crashVariables[]; // 0x2075d710
extern FlightVariable g_planeVariables[]; // 0x2075d788

#endif
