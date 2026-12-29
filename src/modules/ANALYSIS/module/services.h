#ifndef ANALYSIS_SERVICES_H
#define ANALYSIS_SERVICES_H

#include <fs6/fs6link.h>
#include <fs6/global.h>
#include <fs6/graphics.h>

// Callback tables of the modules in ANALYSIS's import table. Offsets come from the
// retail call sites, prototypes from the sources of the reconstructed modules and
// from the retail targets of all others.

// CHAIN.DLL, module 4. Prototypes from src/modules/CHAIN/module/linkage.h.
typedef int (*EventHandler)(unsigned value, unsigned data);

typedef struct EventLinkage {
    FS6LINK header;
    int (*add)(unsigned chain, EventHandler handler); // +0x18
    int (*remove)(unsigned chain, EventHandler handler); // +0x1c
} EventLinkage;
typedef char CheckEventLinkage[sizeof(EventLinkage) == 0x20 ? 1 : -1];

// G2D.DLL, module 13. Draws with GLOBAL::color_var.
typedef struct Graphics2DLinkage {
    FS6LINK header;
    void* unknown18[5];
    void (*drawHorizontalLine)(const IMAGE* image, int left, int right, int y); // +0x2c, retail target 0x20771130
    void (*drawVerticalLine)(const IMAGE* image, int x, int top, int bottom); // +0x30, retail target 0x20771429
    void (*drawLine)(const IMAGE* image, int fromX, int fromY, int toX, int toY); // +0x34, retail target 0x2077148b
} Graphics2DLinkage;
typedef char CheckGraphics2DLinkage[sizeof(Graphics2DLinkage) == 0x38 ? 1 : -1];

// G3D.DLL, module 14.
typedef struct Graphics3DLinkage {
    FS6LINK header;
    void* unknown18[2];
    void (*drawScenery)(const unsigned short* commands); // +0x20, runs scenery commands, retail target 0x20891573
} Graphics3DLinkage;
typedef char CheckGraphics3DLinkage[sizeof(Graphics3DLinkage) == 0x24 ? 1 : -1];

// NUMERIC.DLL, module 17. Prototype from src/modules/NUMERIC/module/linkage.h.
typedef struct NumericLinkage {
    FS6LINK header;
    char* (*formatValue)(const void* value, int format, char* text); // +0x18
} NumericLinkage;
typedef char CheckNumericLinkage[sizeof(NumericLinkage) == 0x1c ? 1 : -1];

// UTIL.DLL, module 20. Prototypes from src/modules/UTIL/module/linkage.h.
typedef struct DialogField DialogField;

// Options of comparePositions
#define COMPARE_DISTANCE 1
#define COMPARE_LEVEL 8 // Ignores the altitudes

typedef struct UtilityLinkage {
    FS6LINK header;
    void* unknown18[12];
    void (*longitudeToMeters)(const ANGL48* longitude, const SIF48* latitude, SIF48* meters); // +0x48
    void* unknown4c[2];
    void (*comparePositions)(const LATLONALT* from, const LATLONALT* to, unsigned char options, unsigned* distance, unsigned short* bearing, unsigned char* scale); // +0x54
    void* unknown58[9];
    int (*readDialogFields)(DialogField* fields, int count, void* dialog, int checkOnly); // +0x7c
    int (*writeDialogFields)(DialogField* fields, int count, void* dialog); // +0x80
    void* unknown84[10];
    void (*doubleToLongitude)(const double* value, ANGL48* longitude); // +0xac
    void (*longitudeToDouble)(double* value, const ANGL48* longitude); // +0xb0
    void (*doubleToLatitude)(const double* meters, SIF48* latitude); // +0xb4
    void (*latitudeToDouble)(double* meters, const SIF48* latitude); // +0xb8
} UtilityLinkage;
typedef char CheckUtilityLinkage[sizeof(UtilityLinkage) == 0xbc ? 1 : -1];

#endif
