#ifndef MAIN_FUNCTIONS_H
#define MAIN_FUNCTIONS_H

#include "module/linkage.h"

#ifdef __cplusplus
extern "C" {
#endif

// Functions called across subsystem boundaries. The defining subsystem owns the
// signature. Names are reconstructions. Argument counts follow the retail stack
// cleanup; parameter and return types may be refined by the owner.

// module/
void ShowAboutDialog(void); // 0x209310f0

// checklist/
void UpdateChecklistMenu(void); // 0x20931b00
int CreateChecklistWindow(void); // 0x20931ed0
int IsChecklistVisible(void); // 0x209323e0
void SelectChecklist(int type); // 0x209323f0
void DestroyChecklistWindow(void); // 0x20932460
int CreateOverlayMenu(void); // 0x20932c10
void DestroyOverlayMenu(void); // 0x20932dd0

// clock/
void HandleClockNotification(unsigned event, unsigned data); // 0x20934210
void LoadClockVariables(unsigned file); // 0x20932e10
void SaveClockVariables(unsigned file); // 0x20932e50
int ConvertDayOfYear(unsigned short* day, unsigned short* year, unsigned char* month, unsigned short* dayOfMonth); // 0x20933a90

// environment/
int InitializeEnvironment(void); // 0x20936a10
void ShutdownEnvironment(void); // 0x20936ab0

// logbook/
void UpdateFlightTime(void); // 0x2093fa40
int LoadLogbookList(void); // 0x2093daf0
typedef struct LogbookDialog LogbookDialog;
int HandleLogbookDialog(int message, unsigned index, LogbookDialog* dialog); // 0x2093def0
int DeleteLogbookFile(char* filename); // 0x2093e8a0

// display/
void CheckPerformanceMode(int mode); // 0x209418d0
void UpdateWindowTitles(void); // 0x20941a10

// numeric/
int ReadNumericField(struct DialogEdit* field, int format, const struct NumericRange* range); // 0x20943510

// navigation/
void InitializeNavigation(void); // 0x20943ebe
void ShutdownNavigation(void); // 0x20943f58
int FindNdbStation(unsigned short frequency, unsigned short extension, const LATLONALT* position, struct ADF_INFO_STRUCTURE* info); // 0x20945aff
extern int g_dme1Distance; // 0x20950f48
extern int g_dme1Speed; // 0x20950f4c
extern int g_dme2Distance; // 0x20950f50
extern int g_dme2Speed; // 0x20950f54

// weather/
void InitializeWeatherAreas(void); // 0x20946230
void InitializeWeatherData(void); // 0x20946370
int LoadWeatherDialog(void); // 0x209463b0
void StoreWeatherDialog(void); // 0x20946fe0

#ifdef __cplusplus
}
#endif

#endif
