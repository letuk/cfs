#ifndef FS6_GRAPHICS_H
#define FS6_GRAPHICS_H

#include <windows.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Original shared C ABI types and fields from english/FrontUI.pdb.
typedef enum IMG_FORMAT
{
    IMG_8_BIT_MONOCHROME = 0,
    IMG_8_BIT_INDEXED = 1,
    IMG_15_BIT = 2,
    IMG_16_BIT = 3,
    IMG_24_BIT = 4,
    IMG_32_BIT = 5,
    IMG_MAX = 6
} IMG_FORMAT;

typedef struct PIXPOINT PIXPOINT;
struct PIXPOINT
{
    LONG x;
    LONG y;
};

typedef struct IMAGE IMAGE;
struct IMAGE
{
    IMG_FORMAT format;
    PIXPOINT dim;
    ULONG pitch;
    char** rowtbl;
    ULONG len;
    char* image;
    void* surface;
};

#ifdef __cplusplus
}
#endif

#endif
