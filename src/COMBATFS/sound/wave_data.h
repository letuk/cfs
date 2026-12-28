#ifndef COMBATFS_WAVE_DATA_H
#define COMBATFS_WAVE_DATA_H

#include "sound.h"
#include <mmsystem.h>

#ifdef __cplusplus
extern "C" {
#endif

// Implemented in C++ (it owns a RiffReader) but called from the C sound code.
BOOL LoadWaveData(const char* name, void** data, ULONG* size, WAVEFORMATEX* format,
    ULONG* loopStart, ULONG* loopEnd, SOUND_REQUEST* request);

#ifdef __cplusplus
}
#endif

#endif
