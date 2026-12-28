#ifndef COMBATFS_SOUND_H
#define COMBATFS_SOUND_H

#include <windows.h>

#include <fs6/sound.h>

#ifdef __cplusplus
extern "C" {
#endif

BOOL IsSoundDeviceAvailable(void);
ULONG SetSoundFocus(int focused);
ULONG RegisterSound(void* source, TSOUND type, void** sound, SOUND_REQUEST* request);
ULONG UnregisterSound(void** sound);
void InitializeSound(void);
void ReleaseSound(void);
void PollSoundCompletions(void);
ULONG SetSoundRate(void* sound, double rate);
ULONG SetSoundVolume(void* sound, LONG volume);
ULONG SetSoundPanning(void* sound, LONG pan);
ULONG GetSoundStatus(void* sound, SOUND_STATUS* status);
ULONG StopSound(void* sound);
ULONG PlayRegisteredSound(void* sound, int looping, double rate, SoundCompletion completion, void* context);

#ifdef __cplusplus
}
#endif

#endif
