#ifndef SYM_MAPPER_SERVICES_H
#define SYM_MAPPER_SERVICES_H

#include <fs6/fs6link.h>
#include <fs6/global.h>
#include <fs6/graphics.h>
#include <fs6/app_window.h>
#include <fs6/view_block.h>

// Callback tables of the modules in the import table. Offsets come from the retail call
// sites, prototypes from the reconstructed modules and from the retail targets of others.

// G2D.DLL, module 13. Lines use GLOBAL::color_var, polygons GLOBAL::scolor_var.
typedef struct Graphics2DLinkage {
    FS6LINK header;
    void* unknown18[5];
    void (*drawHorizontalLine)(const IMAGE* image, int left, int right, int y); // +0x2c, retail target 0x20771130
    void (*drawVerticalLine)(const IMAGE* image, int x, int top, int bottom); // +0x30, retail target 0x20771429
    void (*drawLine)(const IMAGE* image, int fromX, int fromY, int toX, int toY); // +0x34, retail target 0x2077148b
    void* unknown38;
    void (*drawRectangle)(const IMAGE* image, int x, int y, int width, int height); // +0x3c, retail target 0x20771082
    void (*fillPolygon)(const IMAGE* image); // +0x40, retail target 0x20772467
    void (*addPolygonPoint)(AWIND* window, int x, int y, int depth); // +0x44, retail target 0x20772870
    void* unknown48[11];
    void (*drawSymbol)(AWIND* window, unsigned short symbol, short x, short y); // +0x74, retail target 0x20811810
} Graphics2DLinkage;
typedef char CheckGraphics2DLinkage[sizeof(Graphics2DLinkage) == 0x78 ? 1 : -1];

// G3D.DLL, module 14.
typedef struct Graphics3DLinkage {
    FS6LINK header;
    void* unknown18;
    void (*drawObject)(const void* commands); // +0x1c, retail target 0x208927c0
    void* unknown20[15];
    void (*setViewMatrix)(const ROTMTRX* matrix); // +0x5c, retail target 0x208917de
} Graphics3DLinkage;
typedef char CheckGraphics3DLinkage[sizeof(Graphics3DLinkage) == 0x60 ? 1 : -1];

// MAIN.DLL, module 3. Prototype from src/modules/MAIN/module/linkage.h.
typedef struct MainLinkage {
    FS6LINK header;
    void* unknown18[13];
    void (*checkSearchArea)(struct SearchArea* area); // +0x4c
} MainLinkage;
typedef char CheckMainLinkage[sizeof(MainLinkage) == 0x50 ? 1 : -1];

// UTIL.DLL, module 20. Prototypes from src/modules/UTIL/module/linkage.h.
typedef struct UtilityLinkage {
    FS6LINK header;
    void* unknown18[5];
    void (*sinCos)(unsigned short angle, short* sine, short* cosine); // +0x2c
    void* unknown30[5];
    void (*metersToLongitude)(const SIF48* meters, const SIF48* latitude, ANGL48* longitude); // +0x44
    void (*longitudeToMeters)(const ANGL48* longitude, const SIF48* latitude, SIF48* meters); // +0x48
} UtilityLinkage;
typedef char CheckUtilityLinkage[sizeof(UtilityLinkage) == 0x4c ? 1 : -1];

// WINDOW.DLL, module 10.
typedef struct WindowLinkage {
    FS6LINK header;
    void* unknown18[5];
    void (*scaleViewMatrix)(ROTMTRX* matrix); // +0x2c, retail target 0x20ad4ee8
    void* unknown30[27];
    void (*drawView)(AWIND* window); // +0x9c, retail target 0x20ad6b90
} WindowLinkage;
typedef char CheckWindowLinkage[sizeof(WindowLinkage) == 0xa0 ? 1 : -1];

#endif
