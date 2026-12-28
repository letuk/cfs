#include "mouse_sense_internal.h"
#include "ui/app_window_internal.h"
#include "application/application_state.h"
#include <commctrl.h>
#include "memory/memory.h"
#include "memory/record_array.h"

typedef char VerifyMouseToolInfo[sizeof(TOOLINFOA) == 44 && offsetof(TOOLINFOA, uId) == 12 &&
    offsetof(TOOLINFOA, rect) == 16 && offsetof(TOOLINFOA, hinst) == 32 &&
    offsetof(TOOLINFOA, lpszText) == 36 ? 1 : -1];


// Original: COMBATFS.EXE 0x0040f5b0
// FUNCTION: COMBATFS 0x0040f5b0
ULONG RegisterMouseSense(AWIND* window, MOUSERECT* rectangles, LONG x, LONG y)
{
    AppWindowData* data = (AppWindowData*)window->api_data;
    MouseSenseRecord* record;
    if (!data->tooltip)
        data->tooltip = CreateWindowExA(WS_EX_TOPMOST, TOOLTIPS_CLASSA, NULL, TTS_ALWAYSTIP,
            CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
            NULL, NULL, g_instance, NULL);
    record = (MouseSenseRecord*)FindRecord(&data->mouseRectangles,
        offsetof(MouseSenseRecord, mouse), &rectangles, sizeof(rectangles), FALSE);
    if (record)
        return (ULONG)-1;
    record = (MouseSenseRecord*)AppendRecord(&data->mouseRectangles);
    // Start with an inverted rectangle; the layout pass accumulates bounds.
    record->rectangle.left = window->screen_pix.size_x;
    record->rectangle.right = 0;
    record->rectangle.top = window->screen_pix.size_y;
    record->rectangle.bottom = 0;
    record->mouse = rectangles;
    if (!CreateMouseRectangleStates(window, rectangles, x, y, 1, &record->rectangle))
        return (ULONG)-1;
    return ValidateMouseRectangles(rectangles);
}

// Original: COMBATFS.EXE 0x0040f670
// FUNCTION: COMBATFS 0x0040f670
ULONG UpdateMouseSense(AWIND* window, MOUSERECT* rectangles)
{
    MouseRectangleState* state = (MouseRectangleState*)rectangles->api_data;
    if (!LayoutMouseRectangles(window, rectangles, state->originX, state->originY, state->depth))
        return (ULONG)-1;
    return ValidateMouseRectangles(rectangles);
}

// Original: COMBATFS.EXE 0x0040f6b0
// FUNCTION: COMBATFS 0x0040f6b0
ULONG UnregisterMouseSense(AWIND* window, MOUSERECT* rectangles)
{
    AppWindowData* data = (AppWindowData*)window->api_data;
    RecordArray* records = &data->mouseRectangles;
    void* record = FindRecord(records, offsetof(MouseSenseRecord, mouse),
                              &rectangles, sizeof(rectangles), FALSE);
    if (!record)
        return (ULONG)-1;
    RemoveRecord(records, record);
    if (!ReleaseMouseRectangleStates(window, rectangles))
        return (ULONG)-1;
    if (!records->count) {
        DestroyWindow(data->tooltip);
        data->tooltip = NULL;
    }
    return 0;
}

// Original: COMBATFS.EXE 0x0040f720
// FUNCTION: COMBATFS 0x0040f720
ULONG SetMouseSenseHelp(int enabled)
{
    g_mouseSenseHelpEnabled = enabled;
    return 0;
}

// Original: COMBATFS.EXE 0x0040f730
// FUNCTION: COMBATFS 0x0040f730
int CreateMouseRectangleStates(AWIND* window, MOUSERECT* rectangles, LONG x, LONG y, int depth,
                               RECT* bounds)
{
    AppWindowData* data = (AppWindowData*)window->api_data;
    TOOLINFOA tool;
    int index = 0;
    while (rectangles[index].rect_type != MOUSE_RECT_EOL) {
        MOUSERECT* current = rectangles + index;
        MouseRectangleState* state;
        if (current->rect_type == MOUSE_RECT_END_PARENT)
            break;
        AllocateMemory(1, sizeof(MouseRectangleState), (void**)&state, FALSE);
        current->api_data = state;
        state->rectangle.left = rectangles[index].relative_box.x + x;
        state->rectangle.right = rectangles[index].relative_box.size_x + 1 + state->rectangle.left;
        if (bounds->left > state->rectangle.left)
            bounds->left = state->rectangle.left;
        if (bounds->right < state->rectangle.right)
            bounds->right = state->rectangle.right;
        state->rectangle.top = rectangles[index].relative_box.y + y;
        state->rectangle.bottom = state->rectangle.top + rectangles[index].relative_box.size_y + 1;
        if (bounds->top > state->rectangle.top)
            bounds->top = state->rectangle.top;
        if (bounds->bottom < state->rectangle.bottom)
            bounds->bottom = state->rectangle.bottom;
        state->originX = x;
        state->originY = y;
        if (current->help_id) {
            tool.cbSize = sizeof(tool);
            tool.uFlags = 0;
            tool.hwnd = data->child;
            tool.hinst = g_languageModule;
            tool.uId = (UINT)current->api_data;
            tool.lpszText = (LPSTR)current->help_id;
            tool.rect.left = state->rectangle.left * data->imageToClientX >> 16;
            tool.rect.right = state->rectangle.right * data->imageToClientX >> 16;
            tool.rect.top = state->rectangle.top * data->imageToClientY >> 16;
            tool.rect.bottom = state->rectangle.bottom * data->imageToClientY >> 16;
            // The final lParam member remains uninitialized, as in retail.
            SendMessageA(data->tooltip, TTM_ADDTOOLA, 0, (LPARAM)&tool);
        }
        if (current->rect_type == MOUSE_RECT_PARENT) {
            state->depth = depth + 1;
            index += CreateMouseRectangleStates(window, rectangles + index + 1,
                state->rectangle.left, state->rectangle.top, state->depth, bounds);
        } else {
            state->depth = depth;
        }
        ++index;
    }
    return index + 1;
}

// Original: COMBATFS.EXE 0x0040f910
// FUNCTION: COMBATFS 0x0040f910
int LayoutMouseRectangles(AWIND* window, MOUSERECT* rectangles, LONG x, LONG y, int depth)
{
    AppWindowData* data = (AppWindowData*)window->api_data;
    TOOLINFOA tool;
    int index = 0;
    while (rectangles[index].rect_type != MOUSE_RECT_EOL) {
        MOUSERECT* current = rectangles + index;
        MouseRectangleState* state;
        if (current->rect_type == MOUSE_RECT_END_PARENT)
            break;
        state = (MouseRectangleState*)current->api_data;
        state->rectangle.left = current->relative_box.x + x;
        state->rectangle.right = state->rectangle.left + current->relative_box.size_x + 1;
        state->rectangle.top = current->relative_box.y + y;
        state->rectangle.bottom = state->rectangle.top + current->relative_box.size_y + 1;
        state->originX = x;
        state->originY = y;
        if (current->help_id) {
            // Retail initializes only these identity fields before deletion.
            tool.cbSize = sizeof(tool);
            tool.uId = (UINT)current->api_data;
            tool.hwnd = data->child;
            SendMessageA(data->tooltip, TTM_DELTOOLA, 0, (LPARAM)&tool);
            tool.uFlags = 0;
            tool.hinst = g_languageModule;
            tool.lpszText = MAKEINTRESOURCEA((WORD)current->help_id);
            tool.rect.left = state->rectangle.left * data->imageToClientX >> 16;
            tool.rect.right = state->rectangle.right * data->imageToClientX >> 16;
            tool.rect.top = state->rectangle.top * data->imageToClientY >> 16;
            tool.rect.bottom = state->rectangle.bottom * data->imageToClientY >> 16;
            // The final lParam member remains uninitialized, as in retail.
            SendMessageA(data->tooltip, TTM_ADDTOOLA, 0, (LPARAM)&tool);
        }
        if (current->rect_type == MOUSE_RECT_PARENT) {
            state->depth = depth + 1;
            index += LayoutMouseRectangles(window, rectangles + index + 1,
                state->rectangle.left, state->rectangle.top, depth + 1);
        } else {
            state->depth = depth;
        }
        ++index;
    }
    return index + 1;
}

// Original: COMBATFS.EXE 0x0040fa80
// FUNCTION: COMBATFS 0x0040fa80
int ReleaseMouseRectangleStates(AWIND* window, MOUSERECT* rectangles)
{
    AppWindowData* data = (AppWindowData*)window->api_data;
    TOOLINFOA tool;
    int index = 0;
    while (rectangles[index].rect_type != MOUSE_RECT_EOL) {
        MOUSERECT* current = &rectangles[index];
        if (current->rect_type == MOUSE_RECT_END_PARENT)
            break;
        if (current->help_id && data->tooltip) {
            // Retail initializes only the identity fields for deletion.
            tool.cbSize = sizeof(tool);
            tool.hwnd = data->child;
            tool.uId = (UINT)current->api_data;
            SendMessageA(data->tooltip, TTM_DELTOOLA, 0, (LPARAM)&tool);
        }
        FreeMemory(&current->api_data);
        if (current->rect_type == MOUSE_RECT_PARENT)
            index += ReleaseMouseRectangleStates(window, &rectangles[index + 1]);
        ++index;
    }
    return index + 1;
}

// Original: COMBATFS.EXE 0x0040fb40
// FUNCTION: COMBATFS 0x0040fb40
ULONG ValidateMouseRectangles(MOUSERECT* rectangles)
{
    int index = 0;
    while (rectangles[index].rect_type != MOUSE_RECT_EOL) {
        int count = ValidateMouseRectangleChildren(rectangles + index);
        if (!count) return (ULONG)-1;
        index += count + 1;
    }
    return 0;
}

// Original: COMBATFS.EXE 0x0040fb90
// FUNCTION: COMBATFS 0x0040fb90
int ValidateMouseRectangleChildren(MOUSERECT* parent)
{
    int index = 1;
    while (parent[index].rect_type != MOUSE_RECT_END_PARENT) {
        if (parent[index].relative_box.x + parent[index].relative_box.size_x > parent->relative_box.size_x ||
            parent[index].relative_box.y + parent[index].relative_box.size_y > parent->relative_box.size_y)
            return 0;
        if (parent[index].rect_type == MOUSE_RECT_PARENT) {
            int count = ValidateMouseRectangleChildren(parent + index);
            if (!count) return 0;
            index += count;
        }
        ++index;
    }
    return index;
}
