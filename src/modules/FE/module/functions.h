#ifndef FE_FUNCTIONS_H
#define FE_FUNCTIONS_H

#include "module/linkage.h"

#ifdef __cplusplus
extern "C" {
#endif

// Functions called across subsystem boundaries that are not in the Linkage
// table. The defining subsystem owns the signature. Names are reconstructions.

// database/
void ReleaseAreas(void); // 0x20731d04

// boosters/
void HandleBoosterTimer(unsigned value, unsigned data); // 0x20736070, chain 3
struct BoosterEntry* LoadBoosters(short position); // 0x20736462, the caller stores the result in g_boosters
void ReloadBoosters(short position); // 0x207364e0, position 0 stops all boosters
extern struct BoosterEntry* g_boosters; // 0x20741880

// textures/
void* DecompressTexture(void* pixels, AFILE* file); // 0x20736820, returns the end of the pixels

#ifdef __cplusplus
}
#endif

#endif
