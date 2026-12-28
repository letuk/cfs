#include <stdio.h>
#include <stdlib.h>
#include "checklist/checklist.h"
#include "module/events.h"
#include "resources/resource.h"

static void DrawChecklist(unsigned type);
static int CloseChecklist(PIXPOINT* position, unsigned long flags);

// Keeps the lower right corner of a window attached to the lower right corner
// of the main window. Positions are fractions of 8192 by 6144 units.
// Original: MAIN.DLL 0x20931730
// FUNCTION: MAIN 0x20931730
void SnapWindowToCorner(SERVICE_FUNCTION_CODE code, AWIND* window, unsigned long value, void* data)
{
    unsigned long flags;
    unsigned long right;
    unsigned long bottom;
    int sizing;

    if (code == SERVICE_MOVE && IsChecklistVisible() == 1) {
        flags = window->window_flags;
        if (!(flags & 0x40000000)) {
            sizing = !(value & 0xffff0000);
            bottom = window->screen_uni.y + window->screen_uni.size_y;
            right = window->screen_uni.x + window->screen_uni.size_x;
            if (right > 8192 - 100 && right < 8192 + 100 && bottom > 6144 - 100 && bottom < 6144 + 100) {
                if (!sizing && !(flags & 0x5000000)) {
                    window->window_flags = flags | 0x5000000;
                    ImportTable.api.link->app_window_set(window);
                }
            } else if (!value && (flags & 0x5000000)) {
                window->window_flags = flags & ~0x5000000;
            }
        }
    }
}

// The variables follow SnapWindowToCorner, which uses none of them. In front of
// it they change the operand order that VC5 selects there.
// GLOBAL: MAIN 0x20951c0c
AWIND* g_checklistWindow;

// GLOBAL: MAIN 0x20951c10
unsigned g_checklistType;

// GLOBAL: MAIN 0x20951c18
int g_checklistRestored;

// GLOBAL: MAIN 0x209568a0
MOUSERECT g_checklistMouseAreas[3];

// GLOBAL: MAIN 0x20956928
HBITMAP g_checklistBitmap;

// Section 0 is the index. Section N holds the lines of checklist N - 1.
// GLOBAL: MAIN 0x20956940
ChecklistSection g_checklists[16];

// Original: MAIN.DLL 0x209317e0
// FUNCTION: MAIN 0x209317e0
static int LoadChecklists(void)
{
    char path[MAX_PATH];
    char token[256];
    char key[12];
    char* next;
    int entry;
    unsigned page;
    int line;

    if (g_checklists[0].count > 0) {
        for (entry = 0; entry <= (int)g_checklists[0].count; ++entry)
            ImportTable.api.link->menu_delete((unsigned short)(0x300 + entry));
    }
    if (ImportTable.aircraft.link->getName(&ImportTable.global.state->acc_plane0, 11, path, sizeof(path))) {
        ImportTable.api.link->string_copy(g_checklists[0].name, "lists");
        for (entry = 0; entry < 16; ++entry) {
            g_checklists[0].items[entry][0] = '\0';
            g_checklists[0].titles[entry][0] = '\0';
        }
        // Each entry of the index holds the menu text and the title of a page.
        for (entry = 0; ; ++entry) {
            // STRING: MAIN 0x20951c1c
            char buffer[1024] = "";
            _itoa(entry, key, 10);
            if (ImportTable.api.link->configuration_string_get_private(g_checklists[0].name, key,
                    buffer, sizeof(buffer), path, TYPE_CONFIG) == -1)
                break;
            next = NextToken(buffer, token, ',');
            ImportTable.api.link->string_copy(g_checklists[0].items[entry], token);
            if (next) {
                NextToken(next, token, ',');
                ImportTable.api.link->string_copy(g_checklists[0].titles[entry], token);
            }
            if (!g_checklists[0].items[entry][0] || entry >= 16)
                break;
        }
        g_checklists[0].count = entry;
        for (page = 1; page <= g_checklists[0].count; ++page) {
            ImportTable.api.link->string_copy(g_checklists[page].name, _itoa(page - 1, key, 10));
            for (line = 0; line < 16; ++line)
                g_checklists[page].items[line][0] = '\0';
            line = -1;
            do {
                ++line;
                _itoa(line, key, 10);
                ImportTable.api.link->configuration_string_get_private(g_checklists[page].name, key,
                    g_checklists[page].items[line], 256, path, TYPE_CONFIG);
            } while (g_checklists[page].items[line][0]);
            g_checklists[page].count = line;
        }
        if (g_checklists[0].count == 0) {
            ImportTable.api.link->menu_attribute_set(0x1208, 2);
            return 0;
        }
        ImportTable.api.link->menu_attribute_set(0x1208, 0);
        for (entry = 0; entry <= (int)(g_checklists[0].count - 1); ++entry)
            ImportTable.api.link->menu_append(0x1208, (unsigned short)(0x300 + entry),
                (unsigned long)g_checklists[0].items[entry], 0);
        return 1;
    }
    g_checklists[0].count = 0;
    return 0;
}

// Original: MAIN.DLL 0x20931b00
// FUNCTION: MAIN 0x20931b00
void UpdateChecklistMenu(void)
{
    unsigned entry;

    if (g_checklists[0].count > 0) {
        ImportTable.api.link->menu_attribute_set(0x1208, 0);
        ImportTable.api.link->menu_attribute_set(0x1625, 0);
        for (entry = 0; entry <= g_checklists[0].count - 1; ++entry)
            ImportTable.api.link->menu_attribute_set((unsigned short)(0x300 + entry), 0);
    } else {
        ImportTable.api.link->menu_attribute_set(0x1208, 2);
    }
}

// Saved as "page,x,y". Page 0 means the window was closed, otherwise the page
// number is one-based. Both coordinates are -1 while the window is docked.
// Original: MAIN.DLL 0x20931b70
// FUNCTION: MAIN 0x20931b70
static void HandleChecklistEvent(unsigned event, unsigned data)
{
    char buffer[1024] = "";
    char token[256];
    char* next;
    unsigned page;
    int visible;
    int x;
    int y;

    switch (event) {
    case 0x70:
        if (IsChecklistVisible())
            DrawChecklist(g_checklistType);
        break;
    case 0x60:
        visible = IsChecklistVisible();
        g_checklistType = 0;
        ShowChecklist(0);
        if (LoadChecklists() == 1) {
            if (!g_checklistRestored) {
                if (ImportTable.api.link->configuration_string_get("PREFS", "CHECKLISTS", buffer, sizeof(buffer))) {
                    next = NextToken(buffer, token, ',');
                    page = atoi(token);
                    next = NextToken(next, token, ',');
                    x = atoi(token);
                    NextToken(next, token, ',');
                    y = atoi(token);
                    if (x >= 0 || y >= 0) {
                        g_checklistWindow->screen_uni.x = x;
                        g_checklistWindow->screen_uni.y = y;
                        g_checklistWindow->window_flags &= ~0x1000000;
                        g_checklistWindow->window_flags &= ~0x4000000;
                    }
                } else {
                    page = 1;
                    wsprintf(buffer, "%d,%d,%d", page, -1, -1);
                    ImportTable.api.link->configuration_string_set("PREFS", "CHECKLISTS", buffer);
                }
                if (page > 0) {
                    DrawChecklist(g_checklistType);
                    ShowChecklist(1);
                }
                g_checklistRestored = 1;
            } else if (visible == 1) {
                DrawChecklist(g_checklistType);
                ShowChecklist(visible);
            }
        }
        ImportTable.global.state->checklist_type = g_checklistType;
        break;
    }
}

// Lists the opaque runs of every image row as rectangles.
// Original: MAIN.DLL 0x20931d60
// FUNCTION: MAIN 0x20931d60
BOUNDS* CreateImageBounds(IMAGE* image)
{
    BOUNDS* bounds;
    BOUNDS* result;
    unsigned long* data;
    char* pixel;
    int remaining;
    int start;
    int x;
    int y;
    unsigned long size;

    if (ImportTable.api.link->memory_alloc(1, sizeof(BOUNDS) + image->dim.y * 10 * 5 * sizeof(unsigned long),
            (void**)&bounds, 0))
        return 0;
    ImportTable.api.link->memory_copy(bounds, "FS6BOUNDS", sizeof(bounds->new_format.id));
    bounds->new_format.version = 1;
    bounds->new_format.item_count = 0;
    data = bounds->new_format.data;
    for (y = 0; y < image->dim.y; ++y) {
        x = 0;
        remaining = image->dim.x;
        pixel = image->rowtbl[y];
        while (remaining) {
            // Color 0 of the translation table is transparent.
            while (*pixel == *(char*)ImportTable.graphics2d.link->data98 && remaining) {
                --remaining;
                ++x;
                ++pixel;
            }
            start = x;
            while (*pixel != *(char*)ImportTable.graphics2d.link->data98 && remaining) {
                --remaining;
                ++x;
                ++pixel;
            }
            if (start != x) {
                *data++ = 1;
                *data++ = start;
                *data++ = y;
                *data++ = x;
                *data++ = y + 1;
                ++bounds->new_format.item_count;
            }
        }
    }
    size = (bounds->new_format.item_count + 1) * 5 * sizeof(unsigned long);
    if (ImportTable.api.link->memory_alloc(1, size, (void**)&result, 0))
        return bounds;
    ImportTable.api.link->memory_copy(result, bounds, size);
    ImportTable.api.link->memory_free((void**)&bounds);
    return result;
}

// Original: MAIN.DLL 0x20931ed0
// FUNCTION: MAIN 0x20931ed0
int CreateChecklistWindow(void)
{
    char title[1024] = "";
    DIBSECTION section;
    int result;

    ImportTable.api.link->resource_string_get(0x1566, title, sizeof(title));
    ImportTable.windows.link->createAppWindow(&g_checklistWindow, title, WINDOW_TYPE_MISC);
    g_checklistWindow->window_flags |= 0x15000000;
    g_checklistWindow->screen_uni.x = 0x1644;
    g_checklistWindow->screen_uni.y = 1000;
    g_checklistWindow->screen_uni.size_x = 400;
    g_checklistWindow->screen_uni.size_y = 400;
    g_checklistWindow->service_function = SnapWindowToCorner;
    g_checklistWindow->layer = 0x5000;
    g_checklistWindow->offscreen_num = 0;
    result = ImportTable.api.link->app_window_open(g_checklistWindow);
    if (result == 0) {
        g_checklistBitmap = (HBITMAP)LoadImage((HINSTANCE)g_resourceFile, MAKEINTRESOURCE(IDB_FRAMED_PARCHMENT), IMAGE_BITMAP,
            0, 0, LR_CREATEDIBSECTION | LR_DEFAULTSIZE);
        if (g_checklistBitmap) {
            GetObject(g_checklistBitmap, sizeof(section), &section);
            g_checklistWindow->min.x = section.dsBm.bmWidth;
            g_checklistWindow->max.x = section.dsBm.bmWidth;
            g_checklistWindow->min.y = section.dsBm.bmHeight;
            g_checklistWindow->max.y = section.dsBm.bmHeight;
        }
        ImportTable.api.link->app_window_set(g_checklistWindow);
        ImportTable.events.link->add(CHAIN_NOTIFICATION, HandleChecklistEvent);
        g_checklists[0].count = 0;

        // The close box in the lower right corner, followed by the end of the
        // parent area and the end of the list.
        g_checklistMouseAreas[0].rect_type = MOUSE_RECT_PARENT;
        g_checklistMouseAreas[0].relative_box.x = g_checklistWindow->max.x - 28;
        g_checklistMouseAreas[0].relative_box.y = g_checklistWindow->max.y - 27;
        g_checklistMouseAreas[0].relative_box.size_x = 12;
        g_checklistMouseAreas[0].relative_box.size_y = 12;
        g_checklistMouseAreas[0].cursor = CURSOR_HAND;
        g_checklistMouseAreas[0].help_id = 0;
        g_checklistMouseAreas[0].mouse_flags = 0x20000000;
        g_checklistMouseAreas[0].event_id = 0;
        g_checklistMouseAreas[0].mouse_function = CloseChecklist;
        g_checklistMouseAreas[0].api_data = 0;
        g_checklistMouseAreas[1].rect_type = MOUSE_RECT_END_PARENT;
        g_checklistMouseAreas[1].relative_box.x = 0;
        g_checklistMouseAreas[1].relative_box.y = 0;
        g_checklistMouseAreas[1].relative_box.size_x = 0;
        g_checklistMouseAreas[1].relative_box.size_y = 0;
        g_checklistMouseAreas[1].cursor = CURSOR_NONE;
        g_checklistMouseAreas[1].help_id = 0;
        g_checklistMouseAreas[1].mouse_flags = 0;
        g_checklistMouseAreas[1].event_id = 0;
        g_checklistMouseAreas[1].mouse_function = 0;
        g_checklistMouseAreas[1].api_data = 0;
        g_checklistMouseAreas[2].rect_type = MOUSE_RECT_EOL;
        g_checklistMouseAreas[2].relative_box.x = 0;
        g_checklistMouseAreas[2].relative_box.y = 0;
        g_checklistMouseAreas[2].relative_box.size_x = 0;
        g_checklistMouseAreas[2].relative_box.size_y = 0;
        g_checklistMouseAreas[2].cursor = CURSOR_NONE;
        g_checklistMouseAreas[2].help_id = 0;
        g_checklistMouseAreas[2].mouse_flags = 0;
        g_checklistMouseAreas[2].event_id = 0;
        g_checklistMouseAreas[2].mouse_function = 0;
        g_checklistMouseAreas[2].api_data = 0;
        ImportTable.api.link->mouse_sense_register(g_checklistWindow, g_checklistMouseAreas, 0, 0);
    }
    return result;
}

// Original: MAIN.DLL 0x20932140
// FUNCTION: MAIN 0x20932140
static int CloseChecklist(PIXPOINT* position, unsigned long event)
{
    if (IsChecklistVisible() == 1)
        ImportTable.api.link->application_event(0x1625, 0);
    return 1;
}

// Original: MAIN.DLL 0x20932170
// FUNCTION: MAIN 0x20932170
static void DrawChecklist(unsigned type)
{
    char title[1024] = "";
    char text[1024] = "";
    BITMAP bitmap;
    PIXRECT rect;
    PIXRECT area;
    unsigned char* source;
    char* target;
    int height;
    int width;
    int x;
    int y;
    int line;

    GetObject(g_checklistBitmap, sizeof(bitmap), &bitmap);
    bitmap.bmWidthBytes = (bitmap.bmWidth + 3) & ~3;
    height = g_checklistWindow->screen_pix.size_y;
    width = g_checklistWindow->screen_pix.size_x;
    for (y = 0; y < height; ++y) {
        source = (unsigned char*)bitmap.bmBits + y * bitmap.bmWidthBytes;
        target = g_checklistWindow->offscreen.rowtbl[y];
        for (x = 0; x < width; ++x)
            *target++ = ImportTable.graphics2d.link->data98[*source++];
    }
    if (!g_checklistWindow->window_bounds)
        g_checklistWindow->window_bounds = CreateImageBounds(&g_checklistWindow->offscreen);
    if (g_checklists[0].items[type]) {
        rect.left = 20;
        rect.top = 40;
        rect.right = g_checklistWindow->screen_pix.size_x - 10;
        // A color of -1 only measures the text and stores its extent in the rectangle.
        ImportTable.api.link->app_window_print_clip(g_checklistWindow, &rect, -1, -1,
            g_checklists[0].titles[type], 5, 0);
        rect.left = (rect.left - rect.right + g_checklistWindow->screen_pix.size_x) / 2;
        rect.right = g_checklistWindow->screen_pix.size_x - 10;
        ImportTable.api.link->app_window_print_clip(g_checklistWindow, &rect, 0, -1,
            g_checklists[0].titles[type], 5, 0);
        rect.left = 20;
        rect.bottom += 8;
        for (line = 0; line < (int)g_checklists[type + 1].count; ++line) {
            rect.top = rect.bottom;
            ImportTable.api.link->app_window_print_clip(g_checklistWindow, &rect, -1, -1,
                g_checklists[type + 1].items[line], 4, 0);
            rect.right = g_checklistWindow->screen_pix.size_x - 20;
            rect.bottom += 8;
            ImportTable.api.link->app_window_print_clip(g_checklistWindow, &rect, 0, -1,
                g_checklists[type + 1].items[line], 4, 0);
        }
        area.left = area.top = 0;
        area.right = g_checklistWindow->blit_size.x;
        area.bottom = g_checklistWindow->blit_size.y;
        ImportTable.api.link->app_window_rect_add(g_checklistWindow, &area);
    }
}

// Original: MAIN.DLL 0x209323b0
// FUNCTION: MAIN 0x209323b0
void ShowChecklist(int visible)
{
    if (visible)
        ImportTable.windows.link->showWindow(g_checklistWindow);
    else
        ImportTable.windows.link->hideWindow(g_checklistWindow);
}

// Original: MAIN.DLL 0x209323e0
// FUNCTION: MAIN 0x209323e0
int IsChecklistVisible(void)
{
    return (g_checklistWindow->window_flags & 0x80000000) != 0;
}

// Original: MAIN.DLL 0x209323f0
// FUNCTION: MAIN 0x209323f0
void SelectChecklist(int type)
{
    g_checklistType = type;
    DrawChecklist(type);
    ShowChecklist(1);
}

// Shows the next page. After the last page the window is toggled off.
// Original: MAIN.DLL 0x20932410
// FUNCTION: MAIN 0x20932410
int ShowNextChecklist(void)
{
    unsigned type;

    if (!IsChecklistVisible())
        type = -1;
    else
        type = g_checklistType;
    ++type;
    if (type >= g_checklists[0].count)
        type = -1;
    g_checklistType = type;
    if (type == -1)
        return ImportTable.api.link->application_event(0x1625, 0);
    return ImportTable.api.link->application_event(0x300 + type, 0);
}

// Original: MAIN.DLL 0x20932460
// FUNCTION: MAIN 0x20932460
void DestroyChecklistWindow(void)
{
    char buffer[1024] = "";

    if (IsChecklistVisible()) {
        if (g_checklistWindow->window_flags & 0x1000000) {
            wsprintf(buffer, "%d,%d,%d", g_checklistType + 1, -1, -1);
            ImportTable.api.link->configuration_string_set("PREFS", "CHECKLISTS", buffer);
        } else {
            wsprintf(buffer, "%d,%d,%d", g_checklistType + 1, g_checklistWindow->screen_uni.x,
                g_checklistWindow->screen_uni.y);
            ImportTable.api.link->configuration_string_set("PREFS", "CHECKLISTS", buffer);
        }
    } else {
        wsprintf(buffer, "%d,%d,%d", 0, g_checklistWindow->screen_uni.x, g_checklistWindow->screen_uni.y);
        ImportTable.api.link->configuration_string_set("PREFS", "CHECKLISTS", buffer);
    }
    ImportTable.api.link->mouse_sense_unregister(g_checklistWindow, g_checklistMouseAreas);
    ImportTable.events.link->remove(CHAIN_NOTIFICATION, HandleChecklistEvent);
    ImportTable.api.link->app_window_close(g_checklistWindow);
    ImportTable.api.link->memory_free((void**)&g_checklistWindow->window_bounds);
    ImportTable.windows.link->destroyAppWindow(&g_checklistWindow);
}
