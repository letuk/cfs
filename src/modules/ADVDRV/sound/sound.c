#include "sound/sound.h"
#include "adventure/program.h"
#include "module/imports.h"

#define IDS_SOUND_DIRECTORY 0x900c // WAV

#define VOLUME_GROUP 4
#define SOUND_CONTROL_STOP 0x11

int QueueSound(char* path);
void OnSoundEnd(void* sound, void* data);

// GLOBAL: ADVDRV 0x2061ba64
int g_noSoundDevice = FALSE;

// GLOBAL: ADVDRV 0x2061ba68
void* g_playingSound = NULL;

// Sounds that follow the playing one are appended to it.
// GLOBAL: ADVDRV 0x2061ba6c
void* g_queuedSound = NULL;

// Returns an empty path if the file does not exist.
// Original: ADVDRV.DLL 0x206179b0
// FUNCTION: ADVDRV 0x206179b0
void FindSoundFile(char* name, char* path)
{
    ImportTable.api.link->file_path_make(path, 0, g_soundDirectory, name);
    if (!ImportTable.api.link->file_exist(path, TYPE_SOUND))
        return;
    ImportTable.api.link->file_path_make(path, 0, g_waveDirectory, name);
    if (!ImportTable.api.link->file_exist(path, TYPE_SOUND))
        return;
    ImportTable.api.link->file_path_make(path, 0, g_cacheDirectory, name);
    if (!ImportTable.api.link->file_exist(path, TYPE_SOUND))
        return;
    if (g_userWaveDirectory[0]) {
        ImportTable.api.link->file_path_make(path, 0, g_userWaveDirectory, name);
        if (!ImportTable.api.link->file_exist(path, TYPE_SOUND))
            return;
    }
    ImportTable.api.link->string_copy(path, name);
    if (ImportTable.api.link->file_exist(path, TYPE_SOUND))
        path[0] = '\0';
}

// An empty name ends all sounds.
// Original: ADVDRV.DLL 0x20617a90
// FUNCTION: ADVDRV 0x20617a90
int PlaySoundFile(char* name)
{
    char path[MAX_PATH];

    if (!g_noSoundDevice) {
        if (name && *name) {
            FindSoundFile(name, path);
            if (path[0])
                return QueueSound(path);
        } else {
            if (g_playingSound)
                ImportTable.api.link->sound_unregister(&g_playingSound);
            if (g_queuedSound)
                ImportTable.api.link->sound_unregister(&g_queuedSound);
        }
    }
    return FALSE;
}

// Original: ADVDRV.DLL 0x20617b20
// FUNCTION: ADVDRV 0x20617b20
void InitializeSound(void)
{
    g_noSoundDevice = !ImportTable.api.link->sound_device_available();
}

// Original: ADVDRV.DLL 0x20617b40
// FUNCTION: ADVDRV 0x20617b40
void UnregisterSounds(void)
{
    if (g_playingSound)
        ImportTable.api.link->sound_unregister(&g_playingSound);
    if (g_queuedSound)
        ImportTable.api.link->sound_unregister(&g_queuedSound);
}

// Original: ADVDRV.DLL 0x20617b80
// FUNCTION: ADVDRV 0x20617b80
void StopSounds(void)
{
    if (ImportTable.api.link->sound_device_available() == TRUE) {
        if (g_playingSound) {
            ImportTable.api.link->sound_stop(g_playingSound);
            ImportTable.api.link->sound_unregister(&g_playingSound);
        }
        if (g_queuedSound) {
            ImportTable.api.link->sound_stop(g_queuedSound);
            ImportTable.api.link->sound_unregister(&g_queuedSound);
        }
        ImportTable.sounds.link->control(SOUND_CONTROL_STOP, 0);
    }
}

// Original: ADVDRV.DLL 0x20617bf0
// FUNCTION: ADVDRV 0x20617bf0
void SetSoundDirectory(void)
{
    char directory[0x100];

    ImportTable.api.link->resource_string_get(IDS_SOUND_DIRECTORY, directory, sizeof(directory));
    ImportTable.api.link->file_path_make(g_soundDirectory, 0, g_directory, directory);
}

// Original: ADVDRV.DLL 0x20617c40
// FUNCTION: ADVDRV 0x20617c40
void CheckSoundSetting(void)
{
    if (!g_noSoundDevice && !ImportTable.global.state->sound_master && g_playingSound)
        StopSounds();
}

// Original: ADVDRV.DLL 0x20617c70
// FUNCTION: ADVDRV 0x20617c70
int QueueSound(char* path)
{
    unsigned long error;

    if (!g_playingSound) {
        if (!ImportTable.api.link->sound_register(path, TSOUND_FILE, &g_playingSound, 0)) {
            ImportTable.api.link->sound_volume_set(g_playingSound, ImportTable.sounds.link->getVolume(VOLUME_GROUP));
            ImportTable.api.link->sound_play(g_playingSound, FALSE, 0.0, OnSoundEnd, 0);
            return TRUE;
        }
        return FALSE;
    }
    if (!g_queuedSound) {
        error = ImportTable.api.link->sound_register(path, TSOUND_FILE, &g_queuedSound, 0);
        return !error;
    }
    error = ImportTable.api.link->sound_append(path, TSOUND_FILE, g_queuedSound, 0, SOUND_APPEND_RE_REGISTER);
    return !error;
}

// Original: ADVDRV.DLL 0x20617d40
// FUNCTION: ADVDRV 0x20617d40
void OnSoundEnd(void* sound, void* data)
{
    ImportTable.api.link->sound_unregister(&sound);
    g_playingSound = g_queuedSound;
    if (g_queuedSound) {
        g_queuedSound = NULL;
        ImportTable.api.link->sound_volume_set(g_playingSound, ImportTable.sounds.link->getVolume(VOLUME_GROUP));
        ImportTable.api.link->sound_play(g_playingSound, FALSE, 0.0, OnSoundEnd, 0);
    } else if (g_waitState == WAIT_SOUND) {
        g_waitState = WAIT_NONE;
    }
}

// Original: ADVDRV.DLL 0x20617dc0
// FUNCTION: ADVDRV 0x20617dc0
int IsSoundPlaying(void)
{
    return g_playingSound != NULL;
}
