#ifndef ADVDRV_SOUND_H
#define ADVDRV_SOUND_H

#include <windows.h>

// Directories of the wave files, in the order of the search. The working
// directory follows last.
extern char g_soundDirectory[0x100]; // Next to the adventure
extern char g_waveDirectory[0x100];
extern char g_cacheDirectory[0x100]; // Files copied from the CD
extern char g_userWaveDirectory[0x100]; // From the entry WAVE of the configuration

extern char g_sourceWaveDirectory[0x100]; // On the CD

void FindSoundFile(char* name, char* path); // 0x206179b0
int PlaySoundFile(char* name); // 0x20617a90
void InitializeSound(void); // 0x20617b20
void UnregisterSounds(void); // 0x20617b40
void StopSounds(void); // 0x20617b80
void SetSoundDirectory(void); // 0x20617bf0
void CheckSoundSetting(void); // 0x20617c40
int IsSoundPlaying(void); // 0x20617dc0

#endif
