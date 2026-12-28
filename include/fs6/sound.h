#ifndef FS6_SOUND_H
#define FS6_SOUND_H

#include <windows.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Original shared C ABI names/types from FrontUI.pdb (0x104b, 0x134e, 0x1350).
typedef enum TSOUND
{
    TSOUND_INVALID = 0, TSOUND_NULL = 0, TSOUND_MEMORY_PCM = 1,
    TSOUND_FILE = 2, TSOUND_MEMORY_PCM_NODSB = 3, TSOUND_FILE_NODSB = 4,
    TSOUND_FILE_DSBONLY = 5, TSOUND_SHARED = 6, TSOUND_HANDLE = 7,
    TSOUND_SRC_MAX = 4
} TSOUND;
typedef struct SOUND_REQUEST { ULONG request; char* title_text; } SOUND_REQUEST;
typedef struct SOUND_STATUS { int playing; } SOUND_STATUS;
typedef void (*SoundCompletion)(void* sound, void* context);

#ifdef __cplusplus
}
#endif

#endif
