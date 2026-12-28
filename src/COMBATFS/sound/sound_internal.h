#ifndef COMBATFS_SOUND_INTERNAL_H
#define COMBATFS_SOUND_INTERNAL_H

#include "sound.h"
#include <mmsystem.h>
#include <dsound.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Inferred private names. The public sound handle is opaque; retail records
// use heap allocation, explicit reference counts and C callbacks. This is a
// verified C record ABI, not a C++ object's virtual dispatch table.
#pragma pack(push, 4)
// Loop and streaming state; retail clears and copies it as one block.
typedef struct SoundStream SoundStream;
struct SoundStream
{
    ULONG loopStart;
    ULONG loopEnd;
    ULONG bufferSize;
    LONG state;
    ULONG previousPlayCursor;
    ULONG stopCursor;
};

typedef struct SoundRecord SoundRecord;
struct SoundRecord
{
    ULONG size;
    void* data;
    ULONG dataSize;
    WAVEFORMATEX format;
    void* source;
    TSOUND type;
    LONG references;
    DWORD frequency;
    LONG nativePan;
    LONG looping;
    SoundStream stream;
    LONG playing;
    ULONG reservedState; // Initialized to zero; its role remains unresolved.
    BOOL hardwareBuffer;
    double playbackRate;
    LONG volume;
    LONG pan;
    SoundCompletion completion;
    void* completionContext;
    BOOL completionPending;
    IDirectSoundBuffer* buffer;
    char filename[MAX_PATH];
    SoundRecord* next;
};
#pragma pack(pop)

typedef char VerifySoundRecord[
    sizeof(WAVEFORMATEX) == 18 && sizeof(DSBUFFERDESC) == 20 &&
    sizeof(SoundRecord) == 0x184 && offsetof(SoundRecord, data) == 4 &&
    offsetof(SoundRecord, dataSize) == 8 && offsetof(SoundRecord, format) == 0xc &&
    offsetof(SoundRecord, source) == 0x20 && offsetof(SoundRecord, type) == 0x24 &&
    offsetof(SoundRecord, references) == 0x28 && offsetof(SoundRecord, frequency) == 0x2c &&
    offsetof(SoundRecord, nativePan) == 0x30 && offsetof(SoundRecord, looping) == 0x34 &&
    offsetof(SoundRecord, stream) == 0x38 && sizeof(SoundStream) == 0x18 &&
    offsetof(SoundRecord, playing) == 0x50 && offsetof(SoundRecord, reservedState) == 0x54 &&
    offsetof(SoundRecord, hardwareBuffer) == 0x58 && offsetof(SoundRecord, playbackRate) == 0x5c &&
    offsetof(SoundRecord, volume) == 0x64 && offsetof(SoundRecord, pan) == 0x68 &&
    offsetof(SoundRecord, completion) == 0x6c && offsetof(SoundRecord, completionContext) == 0x70 &&
    offsetof(SoundRecord, completionPending) == 0x74 && offsetof(SoundRecord, buffer) == 0x78 &&
    offsetof(SoundRecord, filename) == 0x7c && offsetof(SoundRecord, next) == 0x180 ? 1 : -1];

extern SoundRecord g_soundRoot;
extern HANDLE g_soundMutex;
extern HMODULE g_soundModule;
extern IDirectSound* g_directSound;
extern BOOL g_soundDeviceUnavailable;
extern int g_soundInitializationStatus;

ULONG CreateSoundDevice(void);
int ValidateSoundHandle(void* sound);
void ReleaseSoundBuffer(SoundRecord* sound);
ULONG AppendSound(void* source, TSOUND type, void* handle, SOUND_REQUEST* request, int control);
ULONG MapSoundBufferError(HRESULT status);
ULONG CreateStreamingSoundBuffer(SoundRecord* sound);
ULONG CreateSoundBuffer(SoundRecord* sound);
void FillSoundSilence(void* destination, ULONG bytes, SoundRecord* sound);
void FillSoundStream(IDirectSoundBuffer* buffer, SoundRecord* sound, ULONG offset,
    ULONG bytes, int section);
int IsSoundCursorInRange(ULONG cursor, ULONG start, ULONG end);
void UpdateSoundStreams(void);

#ifdef __cplusplus
}
#endif

#endif
