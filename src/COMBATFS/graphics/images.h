#ifndef COMBATFS_IMAGES_H
#define COMBATFS_IMAGES_H

#include <windows.h>

#include <fs6/graphics.h>

#ifdef __cplusplus
extern "C" {
#endif

extern const ULONG g_imageBytesPerPixel[IMG_MAX];
ULONG CreateImage(IMAGE** output, ULONG width, ULONG height, IMG_FORMAT format);
ULONG ReleaseImageStorage(IMAGE* image);
ULONG DestroyImage(IMAGE* image);
ULONG ResizeImage(IMAGE* image, ULONG width, ULONG height);

#ifdef __cplusplus
}
#endif

#endif
