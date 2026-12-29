#ifndef BGL_EDIT_LAYOUT_DIALOGS_H
#define BGL_EDIT_LAYOUT_DIALOGS_H

#include <windows.h>

// Dialog IDs of the host. Linkage maps them to the functions that create the windows.
#define DIALOG_ADD_OBJECT 0x1801
#define DIALOG_PLACED_OBJECTS 0x1802
#define DIALOG_EDIT_OBJECT 0x1803
#define DIALOG_OPTIONS 0x1804
#define DIALOG_RUNWAY 0x1805
#define DIALOG_BUILDING 0x1806
#define DIALOG_GROUP 0x1807

void* ShowAddDialog(void* parent, void* data); // 0x206a2580
void* ShowRunwayDialog(void* parent, void* data); // 0x206a3510
void* ShowBuildingDialog(void* parent, void* data); // 0x206a39f0
void* ShowPlacedObjectsDialog(void* parent, void* data); // 0x206a4cf0
void* ShowEditObjectDialog(void* parent, void* data); // 0x206a54a0
void* ShowGroupDialog(void* parent, void* data); // 0x206a59a0
void* ShowOptionsDialog(void* parent, void* data); // 0x206a5fa0

extern int g_omitPositions; // 0x206ae654

int ReadPlacedObjects(int omitPositions); // 0x206a6540
int IsCategorySelected(int category); // 0x206a6380
void FreePlacedObjects(void); // 0x206a6ab0

#endif
