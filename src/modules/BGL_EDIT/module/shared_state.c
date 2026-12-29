// Variables that the original left without an initial value. The linker puts them behind all
// others. scripts/build/BGL_EDIT.common sets their order.
#include "dialogs/layout_dialogs.h"
#include "export/scenery_source.h"
#include "tool/layout_tool.h"

// GLOBAL: BGL_EDIT 0x206ae64c
AFILE* g_sourceFile;

// GLOBAL: BGL_EDIT 0x206ae650
AFILE* g_objectListFile;

// GLOBAL: BGL_EDIT 0x206ae654
int g_omitPositions;

// GLOBAL: BGL_EDIT 0x206ae658
int g_hasHeading;

// GLOBAL: BGL_EDIT 0x206ae65c
AWIND* g_sideView;

// GLOBAL: BGL_EDIT 0x206ae660
int g_savedSlewDigGen;

// GLOBAL: BGL_EDIT 0x206ae664
AWIND* g_topView;

// GLOBAL: BGL_EDIT 0x206ae668
PlacedObject* g_placedObjects;

// GLOBAL: BGL_EDIT 0x206ae66c
AWIND* g_savedCurrentWindow;

// GLOBAL: BGL_EDIT 0x206ae670
int g_savedSlewActive;

// GLOBAL: BGL_EDIT 0x206ae674
unsigned g_placedObjectCount;

// GLOBAL: BGL_EDIT 0x206ae678
AWIND* g_savedActiveWindow;

// GLOBAL: BGL_EDIT 0x206ae680
LibraryDrawing g_libraryDrawing;

// GLOBAL: BGL_EDIT 0x206ae6c4
int g_savedImageComplexity;

// GLOBAL: BGL_EDIT 0x206ae6c8
int g_savedDrawUserAircraft;

// GLOBAL: BGL_EDIT 0x206ae6cc
LibraryObject* g_libraryObjects;

// GLOBAL: BGL_EDIT 0x206ae6d0
unsigned char* g_scenery;

// GLOBAL: BGL_EDIT 0x206ae6d4
unsigned g_libraryObjectCount;

// GLOBAL: BGL_EDIT 0x206ae6d8
ANGL48 g_lastLongitude;

// GLOBAL: BGL_EDIT 0x206ae6e0
SIF48 g_runwayAltitude;

// GLOBAL: BGL_EDIT 0x206ae6e8
SIF48 g_lastLatitude;
