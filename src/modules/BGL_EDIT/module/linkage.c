#include "dialogs/layout_dialogs.h"
#include "tool/layout_tool.h"

// GLOBAL: BGL_EDIT 0x206ab000
__declspec(dllexport) LayoutImports ImportTable = {
    { 1, 0 }, { 2, 0 }, { 4, 0 }, { 18, 0 }, { 14, 0 }, { 17, 0 }, { 20, 0 }, { 10, 0 }, { 0, 0 }
};

// GLOBAL: BGL_EDIT 0x206ab048
DLGTBL g_dialogs[] = {
    { DIALOG_ADD_OBJECT, ShowAddDialog, 12 },
    { DIALOG_PLACED_OBJECTS, ShowPlacedObjectsDialog, 12 },
    { DIALOG_EDIT_OBJECT, ShowEditObjectDialog, 12 },
    { DIALOG_OPTIONS, ShowOptionsDialog, 12 },
    { DIALOG_RUNWAY, ShowRunwayDialog, 12 },
    { DIALOG_BUILDING, ShowBuildingDialog, 12 },
    { DIALOG_GROUP, ShowGroupDialog, 12 },
    { 0, 0, 0 }
};

// GLOBAL: BGL_EDIT 0x206ab0a8
__declspec(dllexport) LayoutLinkage Linkage = {
    { 41, ModuleInit, ModuleDeinit, 0, 0, g_dialogs },
    Unused18,
    0
};
