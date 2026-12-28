#ifndef MAIN_LINKAGE_H
#define MAIN_LINKAGE_H

#include "module/imports.h"

#ifdef __cplusplus
extern "C" {
#endif

// Writable FS6 module 3 ABI. Entry addresses and argument counts are verified
// against retail. Names are reconstructions; linkageXX has no recovered name.
typedef struct MainLinkage {
    FS6LINK header;
    void (*runFrame)(void); // +0x18
    void (*limitLatitude)(void); // +0x1c
    int (*handleCommand)(unsigned command, unsigned data); // +0x20
    void (*updateFrameTiming)(void); // +0x24
    void (*startMain)(void); // +0x28
    void (*shutdownMain)(void); // +0x2c
    void (*disableMenus)(void); // +0x30
    void (*enableMenus)(void); // +0x34
    void (*computeBearing)(const LATLONALT*, const LATLONALT*, unsigned short*, int*); // +0x38
    void (*updateTimeZone)(int, unsigned short); // +0x3c
    int (*getNavDeviation)(int, short*); // +0x40
    int (*findVorStation)(unsigned short, const LATLONALT*, struct VOR_INFO_STRUCTURE*); // +0x44
    int (*getDmeReading)(int, int*); // +0x48
    void (*checkSearchArea)(struct SearchArea*); // +0x4c
    int (*startSmoke)(const LATLONALTPBH* position, int type, int* handle); // +0x50
    void (*drawSmoke)(void); // +0x54
    void (*stopSmoke)(int* handle); // +0x58
    void (*recordFlightTime)(void); // +0x5c
    void (*updateCloudTextures)(void); // +0x60
    void (*drawClouds)(int layer); // +0x64
    void (*drawSky)(void); // +0x68
    void (*updateDaylight)(void); // +0x6c
    void (*advanceClock)(unsigned seconds); // +0x70
    void (*updateClockReadout)(void); // +0x74
    void (*drawEfis)(void); // +0x78
    int (*loadPreferences)(void); // +0x7c
    int (*savePreferences)(void); // +0x80
    int (*resetPreferences)(int mode); // +0x84
    void (*drawAxisIndicator)(AWIND*); // +0x88
    int (*showNextChecklist)(void); // +0x8c
    void (*showChecklist)(int); // +0x90
    void (*toggleOverlayMenu)(void); // +0x94
    int (*showClockDialog)(void); // +0x98
    void (*setTimeOfDay)(int); // +0x9c
    char* (*formatClock)(void); // +0xa0
    int (*showWeatherDialog)(void); // +0xa4
    int (*applyWeatherPreset)(const struct WeatherPreset*); // +0xa8
    int (*selectAircraft)(void); // +0xac
    void (*applyPerformanceMode)(int); // +0xb0
    struct DisplayDialog* (*getDisplayDialog)(void); // +0xb4
    void (*loadHardwarePage)(struct HardwarePage* page); // +0xb8
    void (*closeHardwarePage)(struct HardwarePage* page, int save); // +0xbc
    int (*loadDisplayDialog)(void); // +0xc0
    int (*storeDisplayDialog)(void); // +0xc4
    int (*beginDisplaySettings)(void); // +0xc8
    int (*endDisplaySettings)(void); // +0xcc
    int* (*getPerformanceMode)(void); // +0xd0
    int (*setClock)(int, int, int); // +0xd4
} MainLinkage;
typedef char CheckMainLinkage[sizeof(MainLinkage) == 0xd8 ? 1 : -1];

extern __declspec(dllexport) MainLinkage Linkage;

void ModuleInit(void);
void ModuleDeinit(void);

void RunFrame(void); // 0x2093ba50, Linkage +0x18
void LimitLatitude(void); // 0x2093c060, Linkage +0x1c
int HandleCommand(unsigned command, unsigned data); // 0x20939dd0, Linkage +0x20
void UpdateFrameTiming(void); // 0x20942ee0, Linkage +0x24
void StartMain(void); // 0x20942920, Linkage +0x28
void ShutdownMain(void); // 0x20942c70, Linkage +0x2c
void DisableMenus(void); // 0x20942da0, Linkage +0x30
void EnableMenus(void); // 0x20942e20, Linkage +0x34
void ComputeBearing(const LATLONALT* origin, const LATLONALT* target, unsigned short* bearing, int* distance); // 0x2094524d, Linkage +0x38
void UpdateTimeZone(int localTimeChanged, unsigned short day); // 0x209444ca, Linkage +0x3c
int GetNavDeviation(int receiver, short* deviation); // 0x209459da, Linkage +0x40
int FindVorStation(unsigned short frequency, const LATLONALT* position, struct VOR_INFO_STRUCTURE* info); // 0x20945a1b, Linkage +0x44
int GetDmeReading(int, int*); // 0x20945c50, Linkage +0x48
void CheckSearchArea(struct SearchArea* area); // 0x209447f1, Linkage +0x4c
int StartSmoke(const LATLONALTPBH* position, int type, int* handle); // 0x20942470, Linkage +0x50
void DrawSmoke(void); // 0x20942660, Linkage +0x54
void StopSmoke(int* handle); // 0x209428e0, Linkage +0x58
void RecordFlightTime(void); // 0x2093ec70, Linkage +0x5c
void UpdateCloudTextures(void); // 0x20936e25, Linkage +0x60
void DrawClouds(int layer); // 0x20936c79, Linkage +0x64
void DrawSky(void); // 0x20936b09, Linkage +0x68
void UpdateDaylight(void); // 0x20937ffe, Linkage +0x6c
void AdvanceClock(unsigned seconds); // 0x209431d0, Linkage +0x70
void UpdateClockReadout(void); // 0x2094315e, Linkage +0x74
void DrawEfis(void); // 0x20936180, Linkage +0x78
int LoadPreferences(void); // 0x2093c0a0, Linkage +0x7c
int SavePreferences(void); // 0x2093ca90, Linkage +0x80
int ResetPreferences(int mode); // 0x2093d3d0, Linkage +0x84
void DrawAxisIndicator(AWIND* window); // 0x20931310, Linkage +0x88
int ShowNextChecklist(void); // 0x20932410, Linkage +0x8c
void ShowChecklist(int); // 0x209323b0, Linkage +0x90
void ToggleOverlayMenu(void); // 0x20932db0, Linkage +0x94
int ShowClockDialog(void); // 0x20932f00, Linkage +0x98
void SetTimeOfDay(int timeOfDay); // 0x209337d0, Linkage +0x9c
char* FormatClock(void); // 0x20932e70, Linkage +0xa0
int ShowWeatherDialog(void); // 0x20945cf0, Linkage +0xa4
int ApplyWeatherPreset(const struct WeatherPreset*); // 0x209461b0, Linkage +0xa8
int SelectAircraft(void); // 0x20931160, Linkage +0xac
void ApplyPerformanceMode(int); // 0x20941780, Linkage +0xb0
struct DisplayDialog* GetDisplayDialog(void); // 0x20942410, Linkage +0xb4
void LoadHardwarePage(struct HardwarePage* page); // 0x209422a0, Linkage +0xb8
void CloseHardwarePage(struct HardwarePage* page, int save); // 0x20942330, Linkage +0xbc
int LoadDisplayDialog(void); // 0x20941d90, Linkage +0xc0
int StoreDisplayDialog(void); // 0x20941e70, Linkage +0xc4
int BeginDisplaySettings(void); // 0x20942420, Linkage +0xc8
int EndDisplaySettings(void); // 0x20942450, Linkage +0xcc
int* GetPerformanceMode(void); // 0x20942460, Linkage +0xd0
int SetClock(int hour, int minute, int second); // 0x20934230, Linkage +0xd4

#ifdef __cplusplus
}
#endif

#endif
