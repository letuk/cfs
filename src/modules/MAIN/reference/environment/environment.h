#ifndef MAIN_ENVIRONMENT_H
#define MAIN_ENVIRONMENT_H

#include "module/functions.h"
#include "module/events.h"
#include <fs6/view_block.h>


extern unsigned short g_cloudDensity;
extern unsigned char g_textureLayer;
extern unsigned char g_textureBase;
extern unsigned char g_textureShift;
extern unsigned short g_cloudTransparency;
extern unsigned short g_skyCloudFlags;
extern unsigned short g_cumulusFlags;
extern unsigned short g_cumulusReady;
extern unsigned short g_cloudSeedPairs[16][2];
extern unsigned short g_resetCumulus;
extern unsigned short g_gridDelay;
extern LATLONALT g_lowerCloud;
extern LATLONALT g_upperCloud;
extern LATLONALT g_cumulusOrigin;
extern long g_windLatitude;
extern long g_windLongitude;
extern long g_upperWindLatitude;
extern long g_upperWindLongitude;
extern long g_cloudLatitude;
extern long g_cloudLongitude;
extern long g_cumulusLatitude;
extern unsigned short g_cloudColor;
extern unsigned short g_cloudTexture[2];
extern void* g_scenery;
extern unsigned short g_sceneryVariables[25];
struct CloudTextureCommands;
extern CloudTextureCommands g_cloudTextureCommands[2];

struct CumulusScenery {
    void* position;
    void* drawing;
};

extern CumulusScenery g_cumulusScenery[16];
void UpdateCumulusGrid();

#endif
