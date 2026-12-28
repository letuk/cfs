#ifndef MAIN_CHECKLIST_H
#define MAIN_CHECKLIST_H

#include "module/functions.h"
#include <fs6/mouse_rectangles.h>
#include <fs6/pixrect.h>
#include <fs6/window_bounds.h>

#ifdef __cplusplus
extern "C" {
#endif

// One section of a checklist configuration file. Entry N of the section is
// stored under the key N. The first section, "lists", names the pages; the
// following sections, named by their number, hold the lines of each page.
typedef struct ChecklistSection {
    char name[MAX_PATH];
    char titles[16][256]; // Second token of the "lists" entries.
    char items[16][256];
    unsigned count;
} ChecklistSection;
typedef char CheckChecklistSection[sizeof(ChecklistSection) == 0x2108 ? 1 : -1];

extern void* g_resourceFile; // module/lifecycle.c, 0x20951c08

// text_tokens.c
char* NextToken(char* text, char* token, unsigned char separator); // 0x209316a0

// checklist_window.c
void SnapWindowToCorner(SERVICE_FUNCTION_CODE code, AWIND* window, unsigned long value, void* data); // 0x20931730
BOUNDS* CreateImageBounds(IMAGE* image); // 0x20931d60

#ifdef __cplusplus
}
#endif

#endif
