#include <stdio.h>
#include <stdlib.h>
#include "checklist/checklist.h"
#include "resources/resource.h"

// GLOBAL: MAIN 0x20951c14
AWIND* g_overlayWindow;

// GLOBAL: MAIN 0x20956924
HBITMAP g_overlayBitmap;

// The layout of the overlay menu uses the format of a checklist file. The
// titles of section 0 are the window title and the headings of the blocks.
// Section 1 holds the margin, the line and block spacing and the left edges of
// the four columns. Sections 2 to 9 are the text blocks, two per column.
// GLOBAL: MAIN 0x209779c0
ChecklistSection g_overlaySections[16];

// Original: MAIN.DLL 0x209325c0
// FUNCTION: MAIN 0x209325c0
static int LoadOverlayMenu(void)
{
    char directory[MAX_PATH];
    char name[MAX_PATH];
    char token[256];
    char key[12];
    char* next;
    int entry;
    unsigned page;
    int line;

    struct {
        FILETYPE type;
        char path[MAX_PATH];
    } file;

    file.type = TYPE_CONFIG;
    ImportTable.api.link->string_copy(name, "overlaymenu");
    ImportTable.api.link->resource_string_get(0x9055, directory, sizeof(directory));
    ImportTable.api.link->file_path_make(file.path, 0, directory, name);
    if (ImportTable.api.link->file_exist(file.path, file.type) != -1) {
        ImportTable.api.link->string_copy(g_overlaySections[0].name, "lists");
        for (entry = 0; entry < 16; ++entry) {
            g_overlaySections[0].items[entry][0] = '\0';
            g_overlaySections[0].titles[entry][0] = '\0';
        }
        for (entry = 0; ; ++entry) {
            char buffer[1024] = "";
            _itoa(entry, key, 10);
            if (ImportTable.api.link->configuration_string_get_private(g_overlaySections[0].name, key,
                    buffer, sizeof(buffer), file.path, TYPE_CONFIG) == -1)
                break;
            next = NextToken(buffer, token, ',');
            ImportTable.api.link->string_copy(g_overlaySections[0].items[entry], token);
            if (next) {
                NextToken(next, token, ',');
                ImportTable.api.link->string_copy(g_overlaySections[0].titles[entry], token);
            }
            if (!g_overlaySections[0].items[entry][0] || entry >= 16)
                break;
        }
        g_overlaySections[0].count = entry;
        for (page = 1; page <= g_overlaySections[0].count; ++page) {
            ImportTable.api.link->string_copy(g_overlaySections[page].name, _itoa(page - 1, key, 10));
            for (line = 0; line < 16; ++line)
                g_overlaySections[page].items[line][0] = '\0';
            line = -1;
            do {
                ++line;
                _itoa(line, key, 10);
                ImportTable.api.link->configuration_string_get_private(g_overlaySections[page].name, key,
                    g_overlaySections[page].items[line], 256, file.path, TYPE_CONFIG);
            } while (g_overlaySections[page].items[line][0]);
            g_overlaySections[page].count = line;
        }
    } else {
        g_overlaySections[0].count = 0;
        return 0;
    }
}

// Original: MAIN.DLL 0x20932890
// FUNCTION: MAIN 0x20932890
static void DrawOverlayMenu(void)
{
    BITMAP bitmap;
    PIXRECT rect;
    PIXRECT area;
    int columns[4];
    int tops[2];
    unsigned char* source;
    char* target;
    int height;
    int width;
    int x;
    int y;
    int margin;
    int lineSpacing;
    int blockSpacing;
    int top;
    int column;
    int block;
    int line;

    GetObject(g_overlayBitmap, sizeof(bitmap), &bitmap);
    bitmap.bmWidthBytes = (bitmap.bmWidth + 3) & ~3;
    height = g_overlayWindow->screen_pix.size_y;
    width = g_overlayWindow->screen_pix.size_x;
    for (y = 0; y < height; ++y) {
        source = (unsigned char*)bitmap.bmBits + y * bitmap.bmWidthBytes;
        target = g_overlayWindow->offscreen.rowtbl[y];
        for (x = 0; x < width; ++x)
            *target++ = ImportTable.graphics2d.link->data98[*source++];
    }
    if (!g_overlayWindow->window_bounds)
        g_overlayWindow->window_bounds = CreateImageBounds(&g_overlayWindow->offscreen);
    if (g_overlaySections[0].items[0]) {
        margin = atoi(g_overlaySections[1].items[0]);
        lineSpacing = atoi(g_overlaySections[1].items[1]);
        blockSpacing = atoi(g_overlaySections[1].items[2]);
        for (column = 0; column < 4; ++column)
            columns[column] = atoi(g_overlaySections[1].items[3 + column]);

        rect.left = columns[0];
        rect.top = margin;
        rect.right = g_overlayWindow->screen_pix.size_x - 10;
        // A color of -1 only measures the text and stores its extent in the rectangle.
        ImportTable.api.link->app_window_print_clip(g_overlayWindow, &rect, -1, -1,
            g_overlaySections[0].titles[0], 3, 0);
        rect.left = (rect.left - rect.right + g_overlayWindow->screen_pix.size_x) / 2;
        rect.right = g_overlayWindow->screen_pix.size_x - margin;
        ImportTable.api.link->app_window_print_clip(g_overlayWindow, &rect, 0, -1,
            g_overlaySections[0].titles[0], 3, 0);

        rect.bottom += blockSpacing;
        top = rect.bottom;
        for (column = 0; column < 4; ++column) {
            rect.bottom = top;
            rect.left = columns[column];
            for (block = 0; block < 2; ++block) {
                // Columns 0 and 2 have headings. Their neighbors on the right
                // start at the same height.
                if (column == 0 || column == 2) {
                    rect.top = rect.bottom;
                    ImportTable.api.link->app_window_print_clip(g_overlayWindow, &rect, -1, -1,
                        g_overlaySections[0].titles[1 + column * 2 + block], 5, 0);
                    rect.right = g_overlayWindow->screen_pix.size_x - margin;
                    rect.bottom += lineSpacing;
                    ImportTable.api.link->app_window_print_clip(g_overlayWindow, &rect, 0, -1,
                        g_overlaySections[0].titles[1 + column * 2 + block], 5, 0);
                    tops[block] = rect.bottom;
                } else {
                    rect.bottom = tops[block];
                }
                for (line = 0; line < (int)g_overlaySections[2 + column * 2 + block].count; ++line) {
                    rect.top = rect.bottom;
                    ImportTable.api.link->app_window_print_clip(g_overlayWindow, &rect, -1, -1,
                        g_overlaySections[2 + column * 2 + block].items[line], 4, 0);
                    rect.right = g_overlayWindow->screen_pix.size_x - margin;
                    rect.bottom += lineSpacing;
                    ImportTable.api.link->app_window_print_clip(g_overlayWindow, &rect, 0, -1,
                        g_overlaySections[2 + column * 2 + block].items[line], 4, 0);
                }
                if (column == 0 || column == 2)
                    rect.bottom += blockSpacing;
            }
        }
        area.left = area.top = 0;
        area.right = g_overlayWindow->blit_size.x;
        area.bottom = g_overlayWindow->blit_size.y;
        ImportTable.api.link->app_window_rect_add(g_overlayWindow, &area);
    }
}

// Original: MAIN.DLL 0x20932c10
// FUNCTION: MAIN 0x20932c10
int CreateOverlayMenu(void)
{
    char title[1024] = "";
    DIBSECTION section;
    int result;

    ImportTable.api.link->resource_string_get(0x1566, title, sizeof(title));
    ImportTable.windows.link->createAppWindow(&g_overlayWindow, title, WINDOW_TYPE_MISC);
    g_overlayWindow->window_flags |= 0x10600000;
    g_overlayWindow->screen_uni.x = 0x1644;
    g_overlayWindow->screen_uni.y = 1000;
    g_overlayWindow->screen_uni.size_x = 400;
    g_overlayWindow->screen_uni.size_y = 400;
    g_overlayWindow->service_function = SnapWindowToCorner;
    g_overlayWindow->layer = 0x5000;
    g_overlayWindow->offscreen_num = 0;
    result = ImportTable.api.link->app_window_open(g_overlayWindow);
    if (result == 0) {
        g_overlayBitmap = (HBITMAP)LoadImage((HINSTANCE)g_resourceFile, MAKEINTRESOURCE(IDB_CRUMPLED_PAPER), IMAGE_BITMAP,
            0, 0, LR_CREATEDIBSECTION | LR_DEFAULTSIZE);
        if (g_overlayBitmap) {
            GetObject(g_overlayBitmap, sizeof(section), &section);
            g_overlayWindow->min.x = section.dsBm.bmWidth;
            g_overlayWindow->max.x = section.dsBm.bmWidth;
            g_overlayWindow->min.y = section.dsBm.bmHeight;
            g_overlayWindow->max.y = section.dsBm.bmHeight;
        }
        ImportTable.api.link->app_window_set(g_overlayWindow);
        LoadOverlayMenu();
    }
    return result;
}

// Original: MAIN.DLL 0x20932d60
// FUNCTION: MAIN 0x20932d60
static void SetOverlayMenuVisible(int visible)
{
    if (visible)
        ImportTable.windows.link->showWindow(g_overlayWindow);
    else
        ImportTable.windows.link->hideWindow(g_overlayWindow);
}

// Original: MAIN.DLL 0x20932d90
// FUNCTION: MAIN 0x20932d90
static int IsOverlayMenuVisible(void)
{
    return (g_overlayWindow->window_flags & 0x80000000) != 0;
}

// Original: MAIN.DLL 0x20932da0
// FUNCTION: MAIN 0x20932da0
static void ShowOverlayMenu(void)
{
    DrawOverlayMenu();
    SetOverlayMenuVisible(1);
}

// Original: MAIN.DLL 0x20932db0
// FUNCTION: MAIN 0x20932db0
void ToggleOverlayMenu(void)
{
    if (!IsOverlayMenuVisible())
        ShowOverlayMenu();
    else
        SetOverlayMenuVisible(0);
}

// Original: MAIN.DLL 0x20932dd0
// FUNCTION: MAIN 0x20932dd0
void DestroyOverlayMenu(void)
{
    ImportTable.api.link->app_window_close(g_overlayWindow);
    ImportTable.api.link->memory_free((void**)&g_overlayWindow->window_bounds);
    ImportTable.windows.link->destroyAppWindow(&g_overlayWindow);
}
