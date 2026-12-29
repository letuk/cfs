#ifndef BGL_EDIT_SERVICES_H
#define BGL_EDIT_SERVICES_H

#include <fs6/app_window.h>
#include <fs6/fs6link.h>
#include <fs6/global.h>
#include <fs6/view_block.h>

// Callback tables of the modules in BGL_EDIT's import table. Offsets come from the
// retail call sites, prototypes from the sources of the reconstructed modules and
// from the retail targets of all others.

// CHAIN.DLL, module 4. Prototypes from src/modules/CHAIN/module/linkage.h.
typedef void (*EventHandler)(unsigned value, unsigned data);
typedef struct EventLinkage {
    FS6LINK header;
    int (*add)(unsigned chain, EventHandler handler); // +0x18
    int (*remove)(unsigned chain, EventHandler handler); // +0x1c
} EventLinkage;
typedef char CheckEventLinkage[sizeof(EventLinkage) == 0x20 ? 1 : -1];

// Header of an object in a scenery library. The file format does not align its members.
#pragma pack(push, 1)
typedef struct LibraryObjectHeader {
    GUID id;
    unsigned char unknown10[9];
    unsigned radius; // +0x19
    unsigned scale; // +0x1d
    int category; // +0x21
    unsigned char unknown25[4];
    char name[0x33]; // +0x29
} LibraryObjectHeader;
#pragma pack(pop)
typedef char CheckLibraryObjectHeader[sizeof(LibraryObjectHeader) == 0x5c ? 1 : -1];

// FE.DLL, module 18. Prototype from src/modules/FE/module/linkage.h.
typedef struct SceneryLinkage {
    FS6LINK header;
    void* unknown18[10];
    int (*nextLibraryObject)(LibraryObjectHeader* header, int first); // +0x40, returns 1 if it found an object
} SceneryLinkage;
typedef char CheckSceneryLinkage[sizeof(SceneryLinkage) == 0x44 ? 1 : -1];

// G3D.DLL, module 14.
typedef struct Graphics3DLinkage {
    FS6LINK header;
    void* unknown18[2];
    void (*drawScenery)(const void* commands); // +0x20, runs scenery commands, retail target 0x20891573
    void* unknown24[3];
    // +0x30, adds an object to the sorted drawing list, retail target 0x20896980
    int (*queueObject)(const void* drawing, const void* parameters);
    void* unknown34[8];
    // G3D 0x20897b13 takes a small action code or the size of a command stream.
    // A size between 21 and 999 replaces the edited object's drawing.
    void (*setEditedObject)(unsigned actionOrSize, const void* data); // +0x54
} Graphics3DLinkage;
typedef char CheckGraphics3DLinkage[sizeof(Graphics3DLinkage) == 0x58 ? 1 : -1];

// NUMERIC.DLL, module 17. Prototypes from src/modules/NUMERIC/module/linkage.h.
typedef struct NumericLinkage {
    FS6LINK header;
    char* (*formatValue)(const void* value, int format, char* text); // +0x18
    int (*parseValue)(const char* text, int format, void* value); // +0x1c
} NumericLinkage;
typedef char CheckNumericLinkage[sizeof(NumericLinkage) == 0x20 ? 1 : -1];

// UTIL.DLL, module 20. Prototypes from src/modules/UTIL/module/linkage.h.
typedef struct UtilityLinkage {
    FS6LINK header;
    void* unknown18[11];
    void (*metersToLongitude)(const SIF48* meters, const SIF48* latitude, ANGL48* longitude); // +0x44
    void (*longitudeToMeters)(const ANGL48* longitude, const SIF48* latitude, SIF48* meters); // +0x48
    void* unknown4c[18];
    // +0x94
    int (*showMessage)(int buttons, int icon, const char*, const char*, const char*, const char*, const char*, int);
    void* unknown98[8];
    void (*latitudeToDouble)(double* meters, const SIF48* latitude); // +0xb8
} UtilityLinkage;
typedef char CheckUtilityLinkage[sizeof(UtilityLinkage) == 0xbc ? 1 : -1];

// WINDOW.DLL, module 10.
typedef struct WindowLinkage {
    FS6LINK header;
    void* unknown18[8];
    AWIND* (*createView)(VIEW_TYPE type, int mode); // +0x38, retail target 0x20ad2ba0
    void (*closeView)(AWIND* window, int force); // +0x3c, retail target 0x20ad2d30
} WindowLinkage;
typedef char CheckWindowLinkage[sizeof(WindowLinkage) == 0x40 ? 1 : -1];

#endif
