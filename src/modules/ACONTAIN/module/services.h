#ifndef ACONTAIN_SERVICES_H
#define ACONTAIN_SERVICES_H

#include <fs6/app_window.h>
#include <fs6/fs6link.h>
#include <fs6/global.h>
#include <fs6/view_block.h>

// Callback tables of the modules in ACONTAIN's import table. Offsets come from the
// retail call sites, argument counts from the stack cleanup of the retail targets.

// CHAIN.DLL, module 4. Prototype from src/modules/CHAIN/module/linkage.h.
typedef struct EventLinkage {
    FS6LINK header;
    void* unknown18[2];
    void (*post)(unsigned chain, unsigned value, unsigned data); // +0x20
} EventLinkage;
typedef char CheckEventLinkage[sizeof(EventLinkage) == 0x24 ? 1 : -1];

// G2D.DLL, module 13.
typedef struct Graphics2DLinkage {
    FS6LINK header;
    int (*updatePalette)(void); // +0x18, retail target 0x2077106b
    void* unknown1c[20];
    int (*updateBrightness)(void); // +0x6c, applies GLOBAL::brightness, retail target 0x20771e08
    void* unknown70[13];
    int (*beginDrawing)(AWIND* window); // +0xa4, retail target 0x2081e950
    int (*endDrawing)(AWIND* window); // +0xa8, retail target 0x2081ea90
    void* unknownac[7];
    int (*selectImage)(AWIND* window, IMAGE* image); // +0xc8, retail target 0x2081e7f0
    void* unknowncc;
    int (*fillRectangle)(IMAGE* image, int x, int y, int sizeX, int sizeY); // +0xd0, retail target 0x208155e0
} Graphics2DLinkage;
typedef char CheckGraphics2DLinkage[sizeof(Graphics2DLinkage) == 0xd4 ? 1 : -1];

// G3D.DLL, module 14.
typedef struct Graphics3DLinkage {
    FS6LINK header;
    int (*drawObject)(const void* drawing, const void* parameters); // +0x18, retail target 0x208927f0
    void* unknown1c[5];
    int (*queueObject)(const void* drawing, const void* parameters); // +0x30, adds an object to the sorted drawing list, retail target 0x20896980
    void* unknown34[5];
    int (*releaseTextures)(void); // +0x48, retail target 0x208ad5e0
    void* unknown4c[4];
    int (*setViewMatrix)(const ROTMTRX* matrix); // +0x5c, retail target 0x208917de
} Graphics3DLinkage;
typedef char CheckGraphics3DLinkage[sizeof(Graphics3DLinkage) == 0x60 ? 1 : -1];

// PANELS.DLL, module 15.
typedef struct PanelLinkage {
    FS6LINK header;
    int (*loadPanels)(AIRCRAFT_CONTAINER* aircraft); // +0x18, retail target 0x20a32d20
    int (*unloadPanels)(void); // +0x1c, retail target 0x20a32e70
} PanelLinkage;
typedef char CheckPanelLinkage[sizeof(PanelLinkage) == 0x20 ? 1 : -1];

// UTIL.DLL, module 20. Prototype from src/modules/UTIL/module/linkage.h.
typedef struct UtilityLinkage {
    FS6LINK header;
    void* unknown18[31];
    int (*showMessage)(int buttons, int icon, const char*, const char*, const char*, const char*, const char*, int); // +0x94
} UtilityLinkage;
typedef char CheckUtilityLinkage[sizeof(UtilityLinkage) == 0x98 ? 1 : -1];

// WINDOW.DLL, module 10.
typedef struct WindowLinkage {
    FS6LINK header;
    void* unknown18[4];
    int (*createRotation)(unsigned short pitch, unsigned short bank, unsigned short heading, ROTMTRX* matrix); // +0x28, retail target 0x20ad4c8d
    int (*scaleRotation)(ROTMTRX* matrix); // +0x2c, adapts a rotation to the current window, retail target 0x20ad4ee8
} WindowLinkage;
typedef char CheckWindowLinkage[sizeof(WindowLinkage) == 0x30 ? 1 : -1];

// Aircraft models (.mdl), which are modules themselves.
typedef struct ModelLinkage {
    FS6LINK header;
    void (*load)(AIRCRAFT_CONTAINER* aircraft); // +0x18, sets the header of the container
    void (*initialize)(AIRCRAFT_VISUAL_MODEL_PARAMS* parameters); // +0x1c
    void (*unload)(void); // +0x20
} ModelLinkage;
typedef char CheckModelLinkage[sizeof(ModelLinkage) == 0x24 ? 1 : -1];

#endif
