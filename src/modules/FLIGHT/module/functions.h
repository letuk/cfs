#ifndef FLIGHT_FUNCTIONS_H
#define FLIGHT_FUNCTIONS_H

#include "module/flight_file.h"

// Functions and data used by more than one unit.

// module/lifecycle.c
void ModuleInit(void); // 0x20751020
void ModuleDeinit(void); // 0x20751030

// dialogs/create_flight_dialog.c
int ShowCreateFlightDialog(void); // 0x20751040
int AcceptDialog(void* dialog); // 0x207515a0
extern char g_flightDescription[0x800]; // 0x2075d9a8
extern char g_emptyText[]; // 0x2075d898

// dialogs/save_flight_dialog.c
int ShowSaveFlightDialog(void); // 0x20751ac0

// dialogs/select_flight_dialog.c
int ShowChallengeDialog(void); // 0x20751df0
int ShowSelectFlightDialog(void); // 0x20751ef0
int SelectFlight(char* path, char* current); // 0x20751f70

// conversion/situation_conversion.c
void ConvertSituations(unsigned event, unsigned data); // 0x207525b0
void ConvertAdfFrequency(void* value, char* text, int parse); // 0x20758310

// flights/flight_file.c
int LoadStartupFlight(void); // 0x207583e0
int ReloadFlight(void); // 0x207584f0
int LoadFlight(const FlightReference* flight); // 0x20758500
int SaveFlight(const char* title, const char* description); // 0x20758650
int LoadCurrentVariables(const char* section, FlightVariable* variables, void* record); // 0x207587e0
int LoadVariables(const char* section, FlightVariable* variables, void* record, const FlightFile* file); // 0x20758840
int SaveVariables(const char* section, FlightVariable* variables, void* record, const FlightFile* file); // 0x20758960
void LoadVariable(const char* section, FlightVariable* variable, void* record, const FlightFile* file); // 0x20758990
int SaveVariable(const char* section, FlightVariable* variable, void* record, const FlightFile* file); // 0x20758a10
void ReadValue(const char* section, const char* keyword, void* value, int format, const void* conversion, const FlightFile* file); // 0x20758a40
int WriteValue(const char* section, const char* keyword, const void* value, int format, const void* conversion, const FlightFile* file); // 0x20758ab0
extern FlightFile g_flightFile; // 0x2075e1c0
extern FlightReference g_currentFlight; // 0x2075ebe0

// flights/flight_sections.c
void ConvertApplicationVersion(void* value, char* text, int parse); // 0x20758b30

// flights/flight_titles.c
int ReadFlightTitle(char* path, char* title); // 0x207590e0
int ReadFlightDescription(char* path, char* description); // 0x20759120
int SaveTemporaryFlight(void); // 0x20759160
int DeleteTemporaryFlight(void); // 0x207591e0
int IsStartupFlight(const char* path); // 0x207592a0

// flights/flight_override.c
extern char g_overridePath[]; // 0x2075d868
extern FILETYPE g_overrideType; // 0x2075d878

#endif
