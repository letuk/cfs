#ifndef FS6_FILE_TYPES_H
#define FS6_FILE_TYPES_H

#include <windows.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Original FILETYPE names and values from english/FrontUI.pdb (0x1087).
typedef enum FILETYPE
{
    TYPE_NONE = 0,
    TYPE_BGL = 1,
    TYPE_SITUATION = 2,
    TYPE_MODE = 3,
    TYPE_R8 = 4,
    TYPE_R81 = 5,
    TYPE_R82 = 6,
    TYPE_0 = 7,
    TYPE_1 = 8,
    TYPE_PALETTE = 9,
    TYPE_HAZEPALETTE = 10,
    TYPE_PCX = 11,
    TYPE_BMP = 12,
    TYPE_PIX = 13,
    TYPE_VIS = 14,
    TYPE_AIRCRAFT = 15,
    TYPE_GAUGE = 16,
    TYPE_ICON = 17,
    TYPE_BINARY = 18,
    TYPE_SOUND = 19,
    TYPE_MODEL = 20,
    TYPE_MODULE = 21,
    TYPE_FLTSIM = 22,
    TYPE_BOUND = 23,
    TYPE_NEEDLE = 24,
    TYPE_PANEL = 25,
    TYPE_ADVENTURE = 26,
    TYPE_SIM = 27,
    TYPE_LOG = 28,
    TYPE_VIDEO = 29,
    TYPE_TEMP = 30,
    TYPE_TXR = 31,
    TYPE_LESSON = 32,
    TYPE_CHALLENGE = 33,
    TYPE_DRIVER = 34,
    TYPE_SC1 = 35,
    TYPE_CONFIG = 36,
    TYPE_MISSION = 37,
    TYPE_QUICK_COMBAT = 38,
    TYPE_FLIGHT = 39,
    TYPE_CAMPAIGN = 40,
    TYPE_TEXT = 41,
    TYPE_FLIGHTPLAN = 42,
    TYPE_DAMAGEPROFILE = 43,
    TYPE_COMPILED_DAMAGEPROFILE = 44,
    TYPE_ADDON_BASE = 45,
    TYPE_ALL = -1,
    TYPE_DIRECTORY = -2
} FILETYPE;

#ifdef __cplusplus
}
#endif

#endif
