#include "images.h"
#include "memory/memory.h"
#include <stddef.h>

typedef char VerifyImageLayout[
    sizeof(IMAGE) == 32 && offsetof(IMAGE, dim) == 4 &&
    offsetof(IMAGE, pitch) == 12 && offsetof(IMAGE, rowtbl) == 16 &&
    offsetof(IMAGE, len) == 20 && offsetof(IMAGE, image) == 24 &&
    offsetof(IMAGE, surface) == 28 ? 1 : -1];

// GLOBAL: COMBATFS 0x004190c8
const ULONG g_imageBytesPerPixel[IMG_MAX] = {1, 1, 2, 2, 3, 4};

// Original: COMBATFS.EXE 0x0040cc10
// FUNCTION: COMBATFS 0x0040cc10
ULONG CreateImage(IMAGE** output, ULONG width, ULONG height, IMG_FORMAT format)
{
    if (format >= 0 && format < IMG_MAX) {
        IMAGE* image;
        AllocateMemory(1, sizeof(IMAGE), (void**)&image, TRUE);
        image->format = format;
        if (ResizeImage(image, width, height) == 0) {
            *output = image;
            return 0;
        }
    }
    return -1;
}

// Original: COMBATFS.EXE 0x0040cc70
// FUNCTION: COMBATFS 0x0040cc70
ULONG ReleaseImageStorage(IMAGE* image)
{
    if (image->rowtbl)
        FreeMemory((void**)&image->rowtbl);
    if (image->image)
        FreeMemory((void**)&image->image);
    return 0;
}

// Original: COMBATFS.EXE 0x0040cca0
// FUNCTION: COMBATFS 0x0040cca0
ULONG DestroyImage(IMAGE* image)
{
    if (image) {
        ReleaseImageStorage(image);
        FreeMemory((void**)&image);
    }
    return 0;
}

// Original: COMBATFS.EXE 0x0040ccc0
// FUNCTION: COMBATFS 0x0040ccc0
ULONG ResizeImage(IMAGE* image, ULONG width, ULONG height)
{
    if (!image->image || image->dim.x != (LONG)width || image->dim.y != (LONG)height) {
        ReleaseImageStorage(image);
        image->dim.x = width;
        image->dim.y = height;
        image->pitch = (g_imageBytesPerPixel[image->format] * width + 3) & ~3UL;
        image->len = height * image->pitch;
        AllocateMemory(1, image->len, (void**)&image->image, TRUE);
        if (!image->image)
            return -1;
        AllocateMemory(1, image->dim.y * sizeof(char*), (void**)&image->rowtbl, TRUE);
        if (!image->rowtbl)
            return -1;
        char* row = image->image;
        LONG y = 0;
        while (y < image->dim.y) {
            image->rowtbl[y++] = row;
            row += image->pitch;
        }
    }
    return 0;
}
