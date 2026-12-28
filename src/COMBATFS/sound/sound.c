// DirectSound playback and streaming.
//
// The retail sound functions form one contiguous block (0x004110a0-0x00412a1f)
// whose order interleaves device, buffer, registration and stream code, so
// they are kept in a single translation unit in that order. The module is C:
// every DirectSound call reloads lpVtbl through the C interface macros, and
// expressions follow the C front end's evaluation order.
#include "sound_internal.h"
#include "application/application_busy.h"
#include "application/application_state.h"
#include "application/events.h"
#include "modules/api_providers.h"
#include "graphics/graphics_initialization.h"
#include "memory/memory.h"
#include "wave_data.h"
#include <string.h>

// Reconstruction-only ABI views of the opaque PCM source. Only the accessed
// prefix is known; neither the full input type nor the middle word is verified.
typedef struct PcmDataPrefix { void* data; ULONG unknown; ULONG size; } PcmDataPrefix;
typedef struct MemoryPcmSource { PcmDataPrefix* pcm; WAVEFORMATEX* format; } MemoryPcmSource;
typedef char VerifyMemoryPcmSource[
    offsetof(PcmDataPrefix, size) == 8 &&
    offsetof(MemoryPcmSource, format) == 4 ? 1 : -1];

// The root also holds the primary buffer/format. Its next field is the
// registered-sound list head at 0x0041e528, not a separate overlapping global.
// GLOBAL: COMBATFS 0x0041e3a8
SoundRecord g_soundRoot = {0};
// GLOBAL: COMBATFS 0x0041e52c
HANDLE g_soundMutex = NULL;
// GLOBAL: COMBATFS 0x0041e530
HMODULE g_soundModule = NULL;
// GLOBAL: COMBATFS 0x0041e534
IDirectSound* g_directSound = NULL;
// GLOBAL: COMBATFS 0x0041e538
BOOL g_soundDeviceUnavailable = FALSE;
// GLOBAL: COMBATFS 0x0041c538
int g_soundInitializationStatus = -1;

// Original: COMBATFS.EXE 0x004110a0
// FUNCTION: COMBATFS 0x004110a0
BOOL IsSoundDeviceAvailable(void)
{
    return !g_soundDeviceUnavailable;
}

// Original: COMBATFS.EXE 0x004110b0
// FUNCTION: COMBATFS 0x004110b0
ULONG SetSoundFocus(int focused)
{
    SoundRecord* sound;
    SoundRecord* next;
    if (g_soundDeviceUnavailable == TRUE) return 0;
    SetApplicationBusy(TRUE);
    if (focused) {
        if (g_soundInitializationStatus && g_graphicsWindowState) {
            CreateSoundDevice();
            if (!g_soundInitializationStatus) {
                for (sound = g_soundRoot.next; sound; sound = sound->next) {
                    CreateSoundBuffer(sound);
                    if (sound->looping && sound->playing) {
                        // Retail passes its stored native volume through the public
                        // setter again, which subtracts another 10000.
                        SetSoundVolume(sound, sound->volume);
                        PlayRegisteredSound(sound, sound->looping, sound->playbackRate,
                            sound->completion, sound->completionContext);
                    }
                }
            } else g_soundInitializationStatus = -1;
        }
    } else {
        sound = g_soundRoot.next;
        if (sound) {
            do {
                next = sound->next;
                if (sound->completionPending && sound->completion) {
                    sound->completionPending = FALSE;
                    sound->completion(sound, sound->completionContext);
                }
                sound = next;
            } while (sound);
            sound = g_soundRoot.next;
            while (sound) {
                next = sound->next;
                ReleaseSoundBuffer(sound);
                sound = next;
            }
        }
        if (g_directSound) {
            IDirectSound_Release(g_directSound);
            g_directSound = NULL;
        }
        g_soundInitializationStatus = -1;
    }
    SetApplicationBusy(FALSE);
    return 0;
}

// Original: COMBATFS.EXE 0x004111d0
// FUNCTION: COMBATFS 0x004111d0
ULONG CreateSoundDevice(void)
{
    typedef HRESULT (WINAPI* CreateSound)(GUID*, IDirectSound**, IUnknown*);
    CreateSound create = (CreateSound)GetProcAddress(g_soundModule, "DirectSoundCreate");
    int status;
    if (!create) {
        status = 4;
    } else if (create(NULL, &g_directSound, NULL) != DS_OK) {
        status = 5;
    } else if (IDirectSound_SetCooperativeLevel(g_directSound, g_mainWindow, DSSCL_PRIORITY) != DS_OK) {
        status = 6;
    } else {
        DSBUFFERDESC description;
        memset(&description, 0, sizeof(description));
        description.dwSize = sizeof(description);
        description.dwFlags = DSBCAPS_PRIMARYBUFFER | DSBCAPS_CTRLVOLUME;
        if (IDirectSound_CreateSoundBuffer(g_directSound, &description, &g_soundRoot.buffer, NULL) != DS_OK) {
            status = 7;
        } else {
            IDirectSoundBuffer_SetFormat(g_soundRoot.buffer, &g_soundRoot.format);
            IDirectSoundBuffer_GetFormat(g_soundRoot.buffer, &g_soundRoot.format, sizeof(g_soundRoot.format), NULL);
            IDirectSoundBuffer_Play(g_soundRoot.buffer, 0, 0, DSBPLAY_LOOPING);
            status = 0;
        }
    }
    g_soundInitializationStatus = status;
    return status;
}

// Original: COMBATFS.EXE 0x004112d0
// FUNCTION: COMBATFS 0x004112d0
void InitializeSound(void)
{
    WAVEFORMATEX* format;
    DWORD sampleRate;
    g_soundRoot.size = sizeof(g_soundRoot);
    g_soundRoot.next = NULL;
    if (!waveOutGetNumDevs()) {
        g_soundDeviceUnavailable = TRUE;
        g_directSound = NULL;
    }
    g_soundMutex = CreateMutexA(NULL, FALSE, NULL);
    format = &g_soundRoot.format;
    format->wFormatTag = WAVE_FORMAT_PCM;
    format->cbSize = 0;
    format->nChannels = (WORD)GetPrivateProfileIntA("SOUND", "Channels", 2, g_profilePath);
    format->nSamplesPerSec = GetPrivateProfileIntA("SOUND", "SamplesPerSec", 22050, g_profilePath);
    format->wBitsPerSample = (WORD)GetPrivateProfileIntA("SOUND", "BitsPerSample", 16, g_profilePath);
    if (GetPrivateProfileIntA("SOUND", "AllowIdiotProofing", 1, g_profilePath) == 1) {
        if (format->nChannels < 1)
            format->nChannels = 1;
        else if (format->nChannels > 2)
            format->nChannels = 2;
        if (format->nSamplesPerSec < 11025)
            format->nSamplesPerSec = 11025;
        else if (format->nSamplesPerSec > 11025)
            format->nSamplesPerSec = 22050;
        if (format->wBitsPerSample < 8)
            format->wBitsPerSample = 8;
        else if (format->wBitsPerSample > 8)
            format->wBitsPerSample = 16;
    }
    sampleRate = format->nSamplesPerSec;
    format->nBlockAlign = (format->wBitsPerSample >> 3) * format->nChannels;
    format->nAvgBytesPerSec = sampleRate * format->nBlockAlign;
    g_soundModule = LoadLibraryA("DSOUND.DLL");
    if (!g_soundModule) {
        g_soundInitializationStatus = 3;
        if (g_directSound) {
            IDirectSound_Release(g_directSound);
            g_directSound = NULL;
        }
    } else {
        CreateSoundDevice();
    }
}

// Original: COMBATFS.EXE 0x00411470
// FUNCTION: COMBATFS 0x00411470
void ReleaseSound(void)
{
    if (g_soundDeviceUnavailable != TRUE) {
        while (g_soundRoot.next) {
            void* sound = g_soundRoot.next;
            UnregisterSound(&sound);
        }
        if (g_directSound) {
            IDirectSound_Release(g_directSound);
            g_directSound = NULL;
        }
        if (g_soundModule)
            FreeLibrary(g_soundModule);
        CloseHandle(g_soundMutex);
    }
}

// Original: COMBATFS.EXE 0x004114e0
// FUNCTION: COMBATFS 0x004114e0
void PollSoundCompletions(void)
{
    SoundRecord* sound;
    if (g_directSound) {
        for (sound = g_soundRoot.next; sound;) {
            SoundRecord* next = sound->next;
            if (sound->completionPending && sound->completion) {
                DWORD status;
                HRESULT result = IDirectSoundBuffer_GetStatus(sound->buffer, &status);
                if (result == DS_OK &&
                    !(status & (DSBSTATUS_PLAYING | DSBSTATUS_LOOPING))) {
                    sound->completionPending = FALSE;
                    sound->completion(sound, sound->completionContext);
                }
            }
            sound = next;
        }
    }
}

// Original: COMBATFS.EXE 0x00411540
// FUNCTION: COMBATFS 0x00411540
ULONG MapSoundBufferError(HRESULT status)
{
    switch (status) {
    case DSERR_INVALIDPARAM: return 0x9000b;
    case DSERR_INVALIDCALL: return 0x9000a;
    case DSERR_PRIOLEVELNEEDED: return 0x9000c;
    case DSERR_BUFFERLOST: return 0x90009;
    default: return 0x90004;
    }
}

// Original: COMBATFS.EXE 0x00411590
// FUNCTION: COMBATFS 0x00411590
ULONG CreateStreamingSoundBuffer(SoundRecord* sound)
{
    ULONG interval, minimum, span, bytes;
    switch (sound->type) {
    case TSOUND_SHARED:
        return (ULONG)-1;
    case TSOUND_FILE:
        if (!sound->data && !LoadWaveData(sound->filename, &sound->data,
            &sound->dataSize, &sound->format, &sound->stream.loopStart, &sound->stream.loopEnd, NULL)) {
            IDirectSoundBuffer_Release(sound->buffer);
            sound->buffer = NULL;
            return (ULONG)-1;
        }
        break;
    case TSOUND_FILE_DSBONLY:
        return (ULONG)-1;
    }
    if (!sound->data) return (ULONG)-1;

    // The buffer holds at least 200 ms and both unlooped ends with 100 ms margins.
    span = sound->stream.loopEnd - sound->stream.loopStart + sound->format.nBlockAlign;
    interval = sound->format.nAvgBytesPerSec * 50 / 1000;
    minimum = interval * 4;
    minimum = max(minimum, sound->stream.loopStart + interval * 2);
    minimum = max(minimum, sound->dataSize - sound->format.nBlockAlign - sound->stream.loopEnd + interval * 2);
    bytes = (minimum + span - 1) / span * span;
    {
        DSBUFFERDESC description;
        memset(&description, 0, sizeof(description));
        description.dwSize = sizeof(description);
        description.dwFlags = DSBCAPS_LOCSOFTWARE | DSBCAPS_CTRLFREQUENCY |
            DSBCAPS_CTRLPAN | DSBCAPS_CTRLVOLUME;
        description.dwBufferBytes = bytes;
        description.lpwfxFormat = &sound->format;
        if (IDirectSound_CreateSoundBuffer(g_directSound, &description, &sound->buffer, NULL) != DS_OK) {
            sound->buffer = NULL;
            return 0x90003;
        }
    }
    sound->stream.bufferSize = bytes;
    return 0;
}

// Original: COMBATFS.EXE 0x004116e0
// FUNCTION: COMBATFS 0x004116e0
ULONG CreateSoundBuffer(SoundRecord* sound)
{
    void* first = NULL;
    void* second = NULL;
    ULONG error = 0;
    DWORD firstBytes, secondBytes;
    DSBCAPS caps;
    HRESULT result;

    if (sound->buffer) return 0;
    if (!g_directSound || !sound || sound->type == TSOUND_FILE_NODSB) return 0x90003;
    if (sound->stream.state && sound->looping) {
        if (CreateStreamingSoundBuffer(sound)) {
            error = 0x90003;
            goto failed;
        }
    } else {
        if (sound->type == TSOUND_SHARED) {
            SoundRecord* parent = (SoundRecord*)sound->source;
            if (!parent->buffer) CreateSoundBuffer(parent);
            result = IDirectSound_DuplicateSoundBuffer(g_directSound, parent->buffer, &sound->buffer);
        } else {
            DSBUFFERDESC description;
            memset(&description, 0, sizeof(description));
            description.dwSize = sizeof(description);
            description.dwFlags = DSBCAPS_STATIC | DSBCAPS_CTRLFREQUENCY |
                DSBCAPS_CTRLPAN | DSBCAPS_CTRLVOLUME;
            description.dwBufferBytes = sound->dataSize;
            description.lpwfxFormat = &sound->format;
            result = IDirectSound_CreateSoundBuffer(g_directSound, &description, &sound->buffer, NULL);
        }
        if (result != DS_OK) {
            error = 0x90003;
            sound->buffer = NULL;
            goto failed;
        }
        if (sound->type != TSOUND_SHARED) {
            result = IDirectSoundBuffer_Lock(sound->buffer, 0, sound->dataSize, &first, &firstBytes,
                &second, &secondBytes, 0);
            if (result != DS_OK) {
                error = MapSoundBufferError(result);
                goto failed;
            }
            if (sound->type == TSOUND_FILE_DSBONLY && !sound->data &&
                !LoadWaveData(sound->filename, &sound->data, &sound->dataSize, &sound->format,
                    NULL, NULL, NULL))
                goto failed;
            memcpy(first, sound->data, sound->dataSize);
            if (sound->type == TSOUND_FILE_DSBONLY) FreeMemory(&sound->data);
            if (IDirectSoundBuffer_Unlock(sound->buffer, first, sound->dataSize, NULL, 0) != DS_OK) {
                error = 0x90005;
                goto failed;
            }
            first = NULL;
        }
    }
    result = IDirectSoundBuffer_SetVolume(sound->buffer, sound->volume);
    if (result != DS_OK) {
        error = 0x90006;
        goto failed;
    }
    result = IDirectSoundBuffer_SetPan(sound->buffer, 0);
    if (result != DS_OK) {
        error = 0x90007;
        goto failed;
    }
    caps.dwSize = sizeof(caps);
    result = IDirectSoundBuffer_GetCaps(sound->buffer, &caps);
    if (result != DS_OK) {
        error = 0x90008;
        // Retail places the shared failure cleanup here, before the success
        // tail; every earlier failure jumps into it.
failed:
        if (first) {
            IDirectSoundBuffer_Unlock(sound->buffer, first, sound->dataSize, NULL, 0);
            first = NULL;
        }
        if (sound->buffer) {
            IDirectSoundBuffer_Release(sound->buffer);
            sound->buffer = NULL;
        }
    } else
        sound->hardwareBuffer = (caps.dwFlags >> 2) & 1;
    return error;
}

// Original: COMBATFS.EXE 0x00411950
// FUNCTION: COMBATFS 0x00411950
ULONG RegisterSound(void* source, TSOUND type, void** output, SOUND_REQUEST* request)
{
    SoundRecord* sound = NULL;
    ULONG error = 0;
    if (request) {
        request->title_text = NULL;
        if (type != TSOUND_FILE && type != TSOUND_FILE_NODSB && type != TSOUND_FILE_DSBONLY)
            goto failed;
    }
    if (g_soundDeviceUnavailable == TRUE) {
        error = (ULONG)-1;
        goto failed;
    }
    if (type == TSOUND_SHARED || type == TSOUND_HANDLE) {
        SoundRecord* parent;
        if (ValidateSoundHandle(source)) goto failed;
        parent = (SoundRecord*)source;
        if (parent->type == TSOUND_SHARED || parent->type == TSOUND_HANDLE) goto failed;
    }
    AllocateMemory(1, sizeof(SoundRecord), (void**)&sound, FALSE);
    *output = sound;
    if (!sound) {
        error = 0x90001;
        goto failed;
    }
    sound->size = sizeof(SoundRecord);
    sound->data = NULL;
    sound->buffer = NULL;
    sound->completion = NULL;
    sound->completionPending = FALSE;
    sound->completionContext = NULL;
    sound->source = source;
    sound->type = type;
    sound->references = 1;
    sound->volume = 0;
    sound->looping = 0;
    memset(&sound->stream, 0, sizeof(sound->stream));
    sound->playing = 0;
    sound->reservedState = 0;
    sound->hardwareBuffer = FALSE;
    sound->playbackRate = 0.0;

    if (type == TSOUND_FILE || type == TSOUND_FILE_NODSB || type == TSOUND_FILE_DSBONLY) {
        strcpy(sound->filename, (const char*)source);
        strcat(sound->filename, ".wav");
        if (!LoadWaveData(sound->filename, &sound->data, &sound->dataSize,
            &sound->format, &sound->stream.loopStart, &sound->stream.loopEnd, request)) {
            error = 0x90002;
            // Retail places the shared failure exit here; every earlier and
            // later failure jumps into it.
failed:
            if (sound) {
                if (sound->data) FreeMemory(&sound->data);
                FreeMemory((void**)&sound);
            }
            *output = NULL;
            return error;
        }
        // Stream only when loop points exist and do not span the whole sound.
        if ((sound->stream.loopStart || sound->stream.loopEnd) && (sound->stream.loopStart ||
            sound->stream.loopEnd != sound->dataSize - sound->format.nBlockAlign)) {
            if (type == TSOUND_FILE_DSBONLY) sound->type = TSOUND_FILE;
            sound->stream.state = 1;
            sound->looping = 1;
        }
    } else if (type == TSOUND_MEMORY_PCM || type == TSOUND_MEMORY_PCM_NODSB) {
        MemoryPcmSource* pcm = (MemoryPcmSource*)source;
        sound->filename[0] = 0;
        sound->data = pcm->pcm->data;
        sound->dataSize = pcm->pcm->size;
        MoveMemoryBlock(&sound->format, pcm->format, sizeof(WAVEFORMATEX));
    } else if (type == TSOUND_SHARED || type == TSOUND_HANDLE) {
        SoundRecord* parent = (SoundRecord*)source;
        sound->filename[0] = 0;
        sound->dataSize = parent->dataSize;
        MoveMemoryBlock(&sound->format, &parent->format, sizeof(WAVEFORMATEX));
        sound->data = parent->data;
        if (parent->stream.state) {
            if (type == TSOUND_SHARED) sound->type = TSOUND_HANDLE;
            sound->stream = parent->stream;
            sound->stream.state = 1;
        }
    }
    if (g_directSound && !sound->stream.state &&
        (type == TSOUND_FILE || type == TSOUND_SHARED || type == TSOUND_HANDLE ||
         type == TSOUND_MEMORY_PCM || type == TSOUND_FILE_DSBONLY)) {
        error = CreateSoundBuffer(sound);
        if (error) goto failed;
    }
    WaitForSingleObject(g_soundMutex, INFINITE);
    sound->next = g_soundRoot.next;
    g_soundRoot.next = sound;
    ReleaseMutex(g_soundMutex);
    if (type == TSOUND_SHARED || type == TSOUND_HANDLE)
        ++((SoundRecord*)sound->source)->references;
    return error;
}

// Original: COMBATFS.EXE 0x00411cf0
// FUNCTION: COMBATFS 0x00411cf0
int ValidateSoundHandle(void* sound)
{
    SoundRecord* record;
    if (sound) {
        for (record = &g_soundRoot; record; record = record->next)
            if (record == sound)
                return 0;
    }
    return -1;
}

// Original: COMBATFS.EXE 0x00411d30
// FUNCTION: COMBATFS 0x00411d30
void ReleaseSoundBuffer(SoundRecord* sound)
{
    if (sound->type != TSOUND_FILE_NODSB) {
        WaitForSingleObject(g_soundMutex, INFINITE);
        if (sound->buffer) {
            IDirectSoundBuffer_Release(sound->buffer);
            sound->buffer = NULL;
        }
        if (sound->stream.state) {
            sound->stream.state = 1;
            sound->stream.previousPlayCursor = 0;
        }
        ReleaseMutex(g_soundMutex);
    }
}

// Original: COMBATFS.EXE 0x00411d90
// FUNCTION: COMBATFS 0x00411d90
ULONG UnregisterSound(void** handle)
{
    SoundRecord* sound;
    if (g_soundDeviceUnavailable == TRUE)
        return 0;
    if (ValidateSoundHandle(*handle) != 0)
        return 0x90019;
    sound = (SoundRecord*)*handle;
    if (sound->type == TSOUND_SHARED || sound->type == TSOUND_HANDLE) {
        void* source = sound->source;
        UnregisterSound(&source);
    }
    --sound->references;
    if (sound->references == 0) {
        SoundRecord* record = &g_soundRoot;
        SoundRecord** link;
        WaitForSingleObject(g_soundMutex, INFINITE);
        // The root has no predecessor. A match there leaves its link intact.
        link = &sound->next;
        while (record) {
            if (record == sound) {
                *link = record->next;
                break;
            }
            link = &record->next;
            record = record->next;
        }
        ReleaseMutex(g_soundMutex);
        ReleaseSoundBuffer(sound);
        if (sound->type != TSOUND_SHARED && sound->type != TSOUND_HANDLE && sound->data)
            FreeMemory(&sound->data);
        FreeMemory((void**)&sound);
    }
    *handle = NULL;
    return 0;
}

// Appends the samples of another sound to a registered sound. A file source
// is registered temporarily for its data; with REG_CTRL
// SOUND_APPEND_RE_REGISTER the playback buffer is recreated afterwards, and
// a NULL source of type TSOUND_NULL only recreates it.
// Original: COMBATFS.EXE 0x00411e90
// FUNCTION: COMBATFS 0x00411e90
ULONG AppendSound(void* source, TSOUND type, void* handle, SOUND_REQUEST* request, int control)
{
    SoundRecord* registered = NULL;
    SoundRecord* sound;
    if (request) request->title_text = NULL;
    if (!g_directSound) return 0;

    sound = (SoundRecord*)handle;
    if (ValidateSoundHandle(sound)) return (ULONG)-1;
    if (source || type || control != SOUND_APPEND_RE_REGISTER) {
        SoundRecord* appended;
        char* data;
        ULONG result;
        if (type != TSOUND_FILE && type != TSOUND_HANDLE && type != TSOUND_SHARED) return 0;
        if (type == TSOUND_FILE) {
            ULONG status = RegisterSound(source, TSOUND_FILE_NODSB, (void**)&registered, request);
            if (status) return status;
            appended = registered;
        } else if (type == TSOUND_HANDLE || type == TSOUND_SHARED) {
            appended = (SoundRecord*)source;
            if (ValidateSoundHandle(appended)) return (ULONG)-1;
        }

        AllocateMemory(1, appended->dataSize + sound->dataSize, (void**)&data, FALSE);
        memcpy(data, sound->data, sound->dataSize);
        memcpy(data + sound->dataSize, appended->data, appended->dataSize);
        sound->dataSize += appended->dataSize;
        FreeMemory(&sound->data);
        sound->data = data;
        if (type == TSOUND_FILE) UnregisterSound((void**)&registered);
        ReleaseSoundBuffer(sound);
        result = 0;
        if (control == SOUND_APPEND_RE_REGISTER) result = CreateSoundBuffer(sound);
        return result;
    }
    return CreateSoundBuffer(sound);
}

// Original: COMBATFS.EXE 0x00411fe0
// FUNCTION: COMBATFS 0x00411fe0
ULONG PlayRegisteredSound(void* handle, int looping, double rate, SoundCompletion completion, void* context)
{
    SoundRecord* sound;
    LONG previousLooping;
    IDirectSoundBuffer* buffer;
    HRESULT result;
    DWORD status = 0;
    if (g_soundDeviceUnavailable == TRUE) return (ULONG)-1;
    sound = (SoundRecord*)handle;
    if (ValidateSoundHandle(sound) || sound->type == TSOUND_FILE_NODSB) return 0x9001c;
    sound->playbackRate = rate;
    previousLooping = InterlockedExchange(&sound->looping, looping);
    if (sound->completion && sound->completionPending) {
        sound->completionPending = FALSE;
        sound->completion(sound, sound->completionContext);
    }
    if (completion) {
        if (!g_directSound) completion(sound, context);
        else {
            sound->completion = completion;
            sound->completionPending = TRUE;
            sound->completionContext = context;
        }
    }
    if (!g_directSound) return 0;
    sound->frequency = (DWORD)(rate != 0.0 ? sound->format.nSamplesPerSec * rate :
        sound->format.nSamplesPerSec);
    // Streaming sounds need a buffer sized for the current looping mode.
    if (sound->stream.state) {
        if (sound->buffer) {
            if (sound->looping != previousLooping) {
                ReleaseSoundBuffer(sound);
                CreateSoundBuffer(sound);
            }
        } else
            CreateSoundBuffer(sound);
    }
    buffer = sound->buffer;
    if (!buffer) return (ULONG)-1;
    result = IDirectSoundBuffer_GetStatus(buffer, &status);
    if (result != DS_OK) return (ULONG)-1;
    if ((status & DSBSTATUS_PLAYING) == DSBSTATUS_PLAYING) {
        if (sound->looping) {
            if (sound->stream.state) {
                WaitForSingleObject(g_soundMutex, INFINITE);
                switch (sound->stream.state) {
                case 1:
                case 3:
                    // Retail lists these states, so the jump table starts at 1.
                    break;
                case 2:
                case 4:
                case 5:
                    IDirectSoundBuffer_Stop(buffer);
                    IDirectSoundBuffer_SetCurrentPosition(buffer, 0);
                    FillSoundStream(sound->buffer, sound, 0, sound->stream.bufferSize, 0);
                    sound->stream.state = 2;
                    sound->stream.previousPlayCursor = 0;
                    break;
                }
                ReleaseMutex(g_soundMutex);
            }
        } else if (IDirectSoundBuffer_SetCurrentPosition(buffer, 0) != DS_OK)
            return 0x9001b;
    } else if (sound->looping && sound->stream.state) {
        FillSoundStream(sound->buffer, sound, 0, sound->stream.bufferSize, 0);
        sound->stream.state = 2;
    }
    IDirectSoundBuffer_SetFrequency(buffer, sound->frequency);
    sound->playing = 1;
    result = IDirectSoundBuffer_Play(buffer, 0, 0, sound->looping != 0);
    if (result != DS_OK) {
        sound->playing = 0;
        return 0x9001a;
    }
    return 0;
}

// Original: COMBATFS.EXE 0x00412240
// FUNCTION: COMBATFS 0x00412240
ULONG SetSoundRate(void* handle, double rate)
{
    SoundRecord* sound;
    if (g_soundDeviceUnavailable == TRUE)
        return 0;
    sound = (SoundRecord*)handle;
    if (ValidateSoundHandle(sound) != 0 || sound->type == TSOUND_FILE_NODSB)
        return 0x9002d;
    sound->playbackRate = rate;
    if (!g_directSound)
        return 0;
    sound->frequency = (DWORD)(rate != 0.0 ? sound->format.nSamplesPerSec * rate + 0.5 :
        sound->format.nSamplesPerSec);
    if (sound->buffer && IDirectSoundBuffer_SetFrequency(sound->buffer, sound->frequency) != DS_OK)
        return 0x9002c;
    return 0;
}

// Original: COMBATFS.EXE 0x00412320
// FUNCTION: COMBATFS 0x00412320
ULONG SetSoundVolume(void* handle, LONG volume)
{
    SoundRecord* sound;
    if (g_soundDeviceUnavailable == TRUE)
        return 0;
    sound = (SoundRecord*)handle;
    if (ValidateSoundHandle(sound) != 0 || sound->type == TSOUND_FILE_NODSB)
        return -1;
    sound->volume = volume - 10000;
    if (g_directSound && sound->buffer) {
        HRESULT result = IDirectSoundBuffer_SetVolume(sound->buffer, sound->volume);
        if (result != DS_OK) {
            switch (result) {
            case DSERR_INVALIDPARAM: return 0x90042;
            case DSERR_CONTROLUNAVAIL: return 0x90041;
            case DSERR_PRIOLEVELNEEDED: return 0x90043;
            default: return 0x90040;
            }
        }
    }
    return 0;
}

// Original: COMBATFS.EXE 0x004123b0
// FUNCTION: COMBATFS 0x004123b0
ULONG SetSoundPanning(void* handle, LONG pan)
{
    SoundRecord* sound;
    HRESULT result;
    if (g_soundDeviceUnavailable == TRUE)
        return 0;
    sound = (SoundRecord*)handle;
    if (ValidateSoundHandle(sound) != 0 || sound->type == TSOUND_FILE_NODSB)
        return -1;
    sound->pan = pan;
    if (!g_directSound)
        return 0;
    sound->nativePan = pan;
    result = sound->buffer ? IDirectSoundBuffer_SetPan(sound->buffer, pan) : DS_OK;
    if (result != DS_OK) {
        switch (result) {
        case DSERR_INVALIDPARAM: return 0x90052;
        case DSERR_CONTROLUNAVAIL: return 0x90051;
        case DSERR_PRIOLEVELNEEDED: return 0x90053;
        default: return 0x90050;
        }
    }
    return 0;
}

// Original: COMBATFS.EXE 0x00412450
// FUNCTION: COMBATFS 0x00412450
ULONG GetSoundStatus(void* handle, SOUND_STATUS* status)
{
    status->playing = 0;
    if (g_directSound) {
        SoundRecord* sound;
        DWORD bufferStatus;
        if (ValidateSoundHandle(handle) != 0)
            return -1;
        sound = (SoundRecord*)handle;
        if (IDirectSoundBuffer_GetStatus(sound->buffer, &bufferStatus) != DS_OK)
            return -1;
        status->playing = bufferStatus & DSBSTATUS_PLAYING;
    }
    return 0;
}

// Original: COMBATFS.EXE 0x004124b0
// FUNCTION: COMBATFS 0x004124b0
ULONG StopSound(void* handle)
{
    SoundRecord* sound;
    if (g_soundDeviceUnavailable == TRUE)
        return 0;
    if (!handle)
        return 0;
    sound = (SoundRecord*)handle;
    if (ValidateSoundHandle(sound) != 0 || sound->type == TSOUND_FILE_NODSB)
        return 0x9003e;
    InterlockedExchange(&sound->playing, 0);
    // A looping stream keeps its buffer running until the stream stops it.
    if (!sound->stream.state || !sound->looping) {
        if (!g_directSound)
            return 0;
        if (!sound->buffer)
            return 0;
        if (IDirectSoundBuffer_Stop(sound->buffer) != DS_OK)
            return 0x9003d;
    }
    return 0;
}

// Original: COMBATFS.EXE 0x00412540
// FUNCTION: COMBATFS 0x00412540
void FillSoundSilence(void* destination, ULONG bytes, SoundRecord* sound)
{
    if (sound->format.wBitsPerSample == 8)
        memset(destination, 0x80, bytes);
    else
        memset(destination, 0, bytes);
}

// Original: COMBATFS.EXE 0x00412570
// FUNCTION: COMBATFS 0x00412570
void FillSoundStream(IDirectSoundBuffer* buffer, SoundRecord* sound, ULONG offset,
    ULONG bytes, int section)
{
    void* first;
    void* second;
    DWORD firstBytes, secondBytes;
    char* destination;
    ULONG remaining, loopStart, span, count;
    if (IDirectSoundBuffer_Lock(buffer, offset, bytes, &first, &firstBytes, &second, &secondBytes, 0) != DS_OK)
        return;
    // Retail rejects split locks without unlocking either region.
    if (second || secondBytes) return;
    destination = (char*)first;
    remaining = firstBytes;
    loopStart = sound->stream.loopStart;
    span = sound->stream.loopEnd - loopStart + sound->format.nBlockAlign;
    switch (section) {
    case 0:
        count = loopStart;
        memcpy(destination, sound->data, count);
        while ((remaining -= count) != 0) {
            destination += count;
            count = min(remaining, span);
            memcpy(destination, (char*)sound->data + loopStart, count);
        }
        break;
    case 1:
        {
            ULONG position = (sound->stream.bufferSize + offset - loopStart) % span;
            count = min(remaining, span - position);
            memcpy(destination, (char*)sound->data + loopStart + position, count);
            while ((remaining -= count) != 0) {
                destination += count;
                count = min(remaining, span);
                memcpy(destination, (char*)sound->data + loopStart, count);
            }
        }
        break;
    case 2:
        {
            ULONG tail = sound->dataSize - sound->format.nBlockAlign - sound->stream.loopEnd;
            ULONG position = (offset - sound->stream.stopCursor + sound->stream.bufferSize) %
                sound->stream.bufferSize;
            if (position < tail) {
                count = min(remaining, tail - position);
                memcpy(destination, (char*)sound->data + loopStart + span + position, count);
                remaining -= count;
                destination += count;
            }
            FillSoundSilence(destination, remaining, sound);
        }
        break;
    }
    IDirectSoundBuffer_Unlock(buffer, first, firstBytes, NULL, 0);
}

// Original: COMBATFS.EXE 0x00412760
// FUNCTION: COMBATFS 0x00412760
int IsSoundCursorInRange(ULONG cursor, ULONG start, ULONG end)
{
    if (end > start) {
        if (start > cursor || cursor > end) return 0;
    } else if (cursor > end && start > cursor) return 0;
    return 1;
}

// Original: COMBATFS.EXE 0x004127a0
// FUNCTION: COMBATFS 0x004127a0
void UpdateSoundStreams(void)
{
    SoundRecord* sound;
    if (g_soundDeviceUnavailable || !g_directSound) return;
    if (WaitForSingleObject(g_soundMutex, 0) == WAIT_TIMEOUT) return;
    for (sound = g_soundRoot.next; sound; sound = sound->next) {
        LONG state = sound->stream.state;
        LONG playing = sound->playing;
        ULONG previous = sound->stream.previousPlayCursor;
        IDirectSoundBuffer* buffer = sound->buffer;
        DWORD cursor, writeCursor;
        if (!state || !buffer || !sound->looping || !sound->stream.bufferSize ||
            IDirectSoundBuffer_GetCurrentPosition(buffer, &cursor, &writeCursor) != DS_OK)
            continue;
        // Skip updates until the cursor has moved a fifth of 50 ms of audio.
        if (IsSoundCursorInRange(cursor, previous,
            (previous + sound->format.nAvgBytesPerSec * 50 / 1000 / 5) % sound->stream.bufferSize))
            continue;
        switch (state) {
        case 2:
            FillSoundStream(buffer, sound, previous,
                (previous > cursor ? sound->stream.bufferSize : cursor) - previous, 1);
            if (previous < sound->stream.loopStart) break;
            state = 3;
            // Fall through: a pending stop can begin the tail in this update.
        case 3:
            if (!playing) {
                ULONG span = sound->format.nBlockAlign + sound->stream.loopEnd - sound->stream.loopStart;
                ULONG stop = (((sound->format.nAvgBytesPerSec * 50 / 1000 + span + cursor - 1) / span) * span +
                    sound->stream.loopStart) % sound->stream.bufferSize;
                BOOL ahead;
                sound->stream.stopCursor = stop;
                ahead = stop < cursor;
                FillSoundStream(buffer, sound, stop,
                    ahead ? cursor - stop : sound->stream.bufferSize - stop, 2);
                if (!ahead && cursor)
                    FillSoundStream(buffer, sound, 0, cursor, 2);
                state = 4;
            }
            break;
        case 4: {
            BOOL wrapped = cursor < previous;
            FillSoundStream(buffer, sound, previous,
                (wrapped ? sound->stream.bufferSize : cursor) - previous, 2);
            if (wrapped && cursor)
                FillSoundStream(buffer, sound, 0, cursor, 2);
            if (IsSoundCursorInRange(sound->stream.stopCursor, previous, cursor)) state = 5;
            break;
        }
        case 5:
            if ((cursor - sound->stream.stopCursor + sound->stream.bufferSize) % sound->stream.bufferSize >
                sound->dataSize - sound->stream.loopEnd - sound->format.nBlockAlign) {
                IDirectSoundBuffer_Stop(buffer);
                IDirectSoundBuffer_SetCurrentPosition(buffer, 0);
                cursor = 0;
                state = 1;
            }
            break;
        default:
            continue;
        }
        sound->stream.previousPlayCursor = cursor;
        InterlockedExchange(&sound->stream.state, state);
    }
    ReleaseMutex(g_soundMutex);
}
