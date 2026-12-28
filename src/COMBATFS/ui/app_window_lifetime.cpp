#include "ui/window_classes.h"
#include "modules/api_providers.h"
#include "app_window_internal.h"
#include "application/application_platform.h"
#include "application/application_state.h"
#include "application/events.h"
#include "memory/memory.h"
#include <fs6/pixrect.h>
#include <fs6/rgb32.h>
#include "window_mode.h"

// Reconstruction-only storage between the saved bitmap and image format.
// The role of the zero-filled range [0x0041e540, 0x0041e548) is unknown.
BYTE reserved41e540[8] = {0};
// GLOBAL: COMBATFS 0x0041e548
IMG_FORMAT g_previousWindowImageFormat = IMG_8_BIT_MONOCHROME;
// GLOBAL: COMBATFS 0x0041e54c
AppWindowLayer* g_appWindowLayers = NULL;
// GLOBAL: COMBATFS 0x0041e550
BOOL g_appWindowZOrderUpdating = FALSE;

// Original: COMBATFS.EXE 0x00412da0
// FUNCTION: COMBATFS 0x00412da0
ULONG OpenAppWindow(AWIND* window)
{
    AppWindowData* data;

    if (!window) return (ULONG)-1;
    AllocateMemory(1, sizeof(AppWindowData), (void**)&data, TRUE);
    window->api_data = data;
    data->dirtyRectangles.count = 0;
    data->dirtyRectangles.capacity = 0;
    data->dirtyRectangles.growth = 32;
    data->dirtyRectangles.recordSize = sizeof(PIXRECT);
    data->dirtyRectangles.iterationDepth = 0;
    data->dirtyRectangles.hasPendingRemovals = FALSE;
    data->dirtyRectangles.records = NULL;
    data->mouseRectangles.count = 0;
    data->mouseRectangles.capacity = 0;
    data->mouseRectangles.growth = 32;
    data->mouseRectangles.recordSize = 20;
    data->mouseRectangles.iterationDepth = 0;
    data->mouseRectangles.hasPendingRemovals = FALSE;
    data->mouseRectangles.records = NULL;

    data->child = CreateWindowExA(0, g_childWindowClass, window->window_title,
        WS_CHILD | WS_CLIPSIBLINGS, window->screen_pix.x, window->screen_pix.y,
        window->screen_pix.size_x, window->screen_pix.size_y, g_mainWindow, NULL,
        g_instance, window);
    if (!data->child) {
        ReportApplicationError(0xf004);
        FreeMemory(&window->api_data);
        return (ULONG)-1;
    }
    ShowWindow(data->child, SW_HIDE);
    UpdateWindow(data->child);
    data->floating = CreateWindowExA(WS_EX_TOOLWINDOW, g_floatingWindowClass, window->window_title,
        WS_POPUP | WS_CLIPSIBLINGS | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME,
        0, 0, 0, 0, g_mainWindow, NULL, g_instance, window);
    if (!data->floating) {
        ReportApplicationError(0xf004);
        FreeMemory(&window->api_data);
        return (ULONG)-1;
    }
    ShowWindow(data->floating, SW_HIDE);
    UpdateWindow(data->floating);
    InsertAppWindowLayer(window);
    SendMessageA(data->child, WM_USER + 103, 0, 0);
    return 0;
}

// Original: COMBATFS.EXE 0x00412f40
// FUNCTION: COMBATFS 0x00412f40
void CloseAppWindow(AWIND* window)
{
    if (window) {
        AppWindowData* data = (AppWindowData*)window->api_data;
        RemoveAppWindowLayer(window);
        DestroyWindow(data->child);
        DestroyWindow(data->floating);
        if (window->api_data) {
            ReleaseRecordArray(&data->dirtyRectangles);
            ReleaseRecordArray(&data->mouseRectangles);
            FreeMemory(&window->api_data);
        }
    }
}

// Binds an application window to a dialog created by the caller instead of
// creating the child and floating windows itself.
// Original: COMBATFS.EXE 0x004132d0
// FUNCTION: COMBATFS 0x004132d0
ULONG OpenAppWindowDialog(void* dialog, AWIND* window)
{
    if (!window) return (ULONG)-1;
    AppWindowData* data = (AppWindowData*)window->api_data;
    AllocateMemory(1, sizeof(AppWindowData), (void**)&data, TRUE);
    window->api_data = data;
    data->dirtyRectangles.count = 0;
    data->dirtyRectangles.capacity = 0;
    data->dirtyRectangles.growth = 32;
    data->dirtyRectangles.recordSize = sizeof(PIXRECT);
    data->dirtyRectangles.iterationDepth = 0;
    data->dirtyRectangles.hasPendingRemovals = FALSE;
    data->dirtyRectangles.records = NULL;
    data->mouseRectangles.count = 0;
    data->mouseRectangles.capacity = 0;
    data->mouseRectangles.growth = 32;
    data->mouseRectangles.recordSize = 20;
    data->mouseRectangles.iterationDepth = 0;
    data->mouseRectangles.hasPendingRemovals = FALSE;
    data->mouseRectangles.records = NULL;
    data->child = (HWND)dialog;
    SendMessageA(data->child, WM_USER + 103, 0, (LPARAM)window);
    return 0;
}

// Original: COMBATFS.EXE 0x004133b0
// FUNCTION: COMBATFS 0x004133b0
void CloseAppWindowDialog(AWIND* window)
{
    if (window) {
        AppWindowData* data = (AppWindowData*)window->api_data;
        if (window->offscreen.image) {
            DeleteObject(data->bitmap);
            DeleteDC(data->dc);
            window->offscreen.image = NULL;
        }
        if (window->offscreen.rowtbl) {
            FreeMemory((void**)&window->offscreen.rowtbl);
            window->offscreen.rowtbl = NULL;
        }
        if (window->api_data) {
            ReleaseRecordArray(&data->dirtyRectangles);
            ReleaseRecordArray(&data->mouseRectangles);
            FreeMemory(&window->api_data);
        }
    }
}

// Original: COMBATFS.EXE 0x00413430
// FUNCTION: COMBATFS 0x00413430
void SetAppWindow(AWIND* window)
{
    if (window) {
        SendMessageA(((AppWindowData*)window->api_data)->child, WM_USER + 103, 0, 0);
        SetWindowTextA(((AppWindowData*)window->api_data)->child, window->window_title);
    }
}

// Original: COMBATFS.EXE 0x00413470
// FUNCTION: COMBATFS 0x00413470
void SetAppWindowText(AWIND* window)
{
    SetWindowTextA(((AppWindowData*)window->api_data)->child, window->window_title);
    SetWindowTextA(((AppWindowData*)window->api_data)->floating, window->window_title);
}

// Original: COMBATFS.EXE 0x004134a0
// FUNCTION: COMBATFS 0x004134a0
void UpdateAppWindow(AWIND* window)
{
    if (window && (window->window_flags & 0x80000000)) {
        AppWindowData* data = (AppWindowData*)window->api_data;
        SendMessageA(data->child, WM_USER + 102, 0, 0);
    }
}

// RecordArray visitor: grows a pending rectangle to cover the added one when
// both lie within 16 pixels of each other and stops the visit.
// Original: COMBATFS.EXE 0x00413520
// FUNCTION: COMBATFS 0x00413520
void* MergeDirtyRectangle(void* record, void* context)
{
    PIXRECT* pending = (PIXRECT*)record;
    PIXRECT* added = (PIXRECT*)context;

    const int rightLimit = pending->right + 16;
    if (added->left > rightLimit ||
        added->left < pending->left - (added->right - added->left) - 16)
        return NULL;
    const int bottomLimit = pending->bottom + 16;
    if (added->top > bottomLimit ||
        added->top < pending->top - (added->bottom - added->top) - 16)
        return NULL;

    pending->left = pending->left < added->left ? pending->left : added->left;
    pending->top = pending->top < added->top ? pending->top : added->top;
    pending->right = pending->right > added->right ? pending->right : added->right;
    pending->bottom = pending->bottom > added->bottom ? pending->bottom : added->bottom;
    return pending;
}

// Original: COMBATFS.EXE 0x004134d0
// FUNCTION: COMBATFS 0x004134d0
void AddAppWindowRectangle(AWIND* window, PIXRECT* rectangle)
{
    if (window && (window->window_flags & 0x80000000)) {
        AppWindowData* data = (AppWindowData*)window->api_data;
        if (!VisitRecords(&data->dirtyRectangles, rectangle, MergeDirtyRectangle)) {
            void* record = AppendRecord(&data->dirtyRectangles);
            MoveMemoryBlock(record, rectangle, sizeof(PIXRECT));
        }
    }
}

// Original: COMBATFS.EXE 0x00413d50
// FUNCTION: COMBATFS 0x00413d50
ULONG BringAppWindowToFront(AWIND* window)
{
    AppWindowNode* previous;
    AppWindowNode* node;

    if (!window) return (ULONG)-1;
    for (AppWindowLayer* layer = g_appWindowLayers; layer; layer = layer->next) {
        if (layer->layer == window->layer) {
            previous = NULL;
            for (node = layer->windows; node; node = node->next) {
                if (node->window == window) {
                    if (previous) {
                        previous->next = node->next;
                        node->next = layer->windows;
                        layer->windows = node;
                        ApplyAppWindowZOrder();
                    }
                    return 0;
                }
                previous = node;
            }
        }
    }
    return (ULONG)-1;
}

// Returns the index-th visible window of a layer, counted front to back.
// Original: COMBATFS.EXE 0x00413dc0
// FUNCTION: COMBATFS 0x00413dc0
ULONG GetAppWindowOrder(AWIND** result, ULONG layerId, ULONG index)
{
    for (AppWindowLayer* layer = g_appWindowLayers; layer; layer = layer->next) {
        if (layer->layer == layerId) {
            ULONG position = 0;
            for (AppWindowNode* node = layer->windows; node; node = node->next) {
                if (node->window->window_flags & 0x80000000) {
                    if (position == index) {
                        *result = node->window;
                        return 0;
                    }
                    ++position;
                }
            }
        }
    }
    *result = NULL;
    return (ULONG)-1;
}

// Original: COMBATFS.EXE 0x00413e40
// FUNCTION: COMBATFS 0x00413e40
ULONG SetAppWindowColorTable(AWIND* window, RGB32* colors, ULONG count)
{
    if (!window) return (ULONG)-1;
    AppWindowData* data = (AppWindowData*)window->api_data;
    data->generation = (unsigned)-1;
    ++g_displayGeneration;
    if (!colors) {
        data->paletteFlags &= ~2;
    } else {
        data->paletteFlags |= 2;
        HDC dc;
        GetAppWindowDC(window, &dc);
        SetDIBColorTable(dc, 0, count, (RGBQUAD*)colors);
        ReleaseAppWindowDC(window, dc);
    }
    return 0;
}

// Restacks the visible child windows of the main window in layer order.
// Original: COMBATFS.EXE 0x00413ec0
// FUNCTION: COMBATFS 0x00413ec0
void ApplyAppWindowZOrder()
{
    HWND insertAfter = HWND_BOTTOM;
    if (g_appWindowZOrderUpdating) return;
    g_appWindowZOrderUpdating = TRUE;
    HDWP positions = BeginDeferWindowPos(1);
    for (AppWindowLayer* layer = g_appWindowLayers; layer; layer = layer->next) {
        for (AppWindowNode* node = layer->windows; node; node = node->next) {
            if ((node->window->window_flags & 0x80000000) &&
                GetParent(((AppWindowData*)node->window->api_data)->child) == g_mainWindow) {
                positions = DeferWindowPos(positions,
                    ((AppWindowData*)node->window->api_data)->child, insertAfter, 0, 0, 0, 0,
                    SWP_NOSIZE | SWP_NOMOVE | SWP_NOACTIVATE);
                insertAfter = ((AppWindowData*)node->window->api_data)->child;
            }
        }
    }
    EndDeferWindowPos(positions);
    g_appWindowZOrderUpdating = FALSE;
}

// Adds a window at the front of its layer, creating the layer node in
// descending layer order when it does not exist yet.
// Original: COMBATFS.EXE 0x00413f80
// FUNCTION: COMBATFS 0x00413f80
void InsertAppWindowLayer(AWIND* window)
{
    AppWindowLayer* previous;
    AppWindowNode* node;

    if (!g_appWindowLayers) {
        AllocateMemory(1, sizeof(AppWindowLayer), (void**)&g_appWindowLayers, FALSE);
        g_appWindowLayers->layer = window->layer;
        g_appWindowLayers->next = NULL;
        AllocateMemory(1, sizeof(AppWindowNode), (void**)&g_appWindowLayers->windows, FALSE);
        g_appWindowLayers->windows->window = window;
        g_appWindowLayers->windows->next = NULL;
        return;
    }

    previous = NULL;
    AppWindowLayer* layer;
    for (layer = g_appWindowLayers; layer; layer = layer->next) {
        if (layer->layer == window->layer) {
            for (node = layer->windows; node; node = node->next) {
                if (node->window == window) return;
            }
            AllocateMemory(1, sizeof(AppWindowNode), (void**)&node, FALSE);
            node->window = window;
            node->next = layer->windows;
            layer->windows = node;
            return;
        }
        if (layer->layer < window->layer) {
            if (previous) {
                AllocateMemory(1, sizeof(AppWindowLayer), (void**)&previous->next, FALSE);
                previous->next->layer = window->layer;
                previous->next->next = layer;
                AllocateMemory(1, sizeof(AppWindowNode), (void**)&previous->next->windows, FALSE);
                previous->next->windows->window = window;
                previous->next->windows->next = NULL;
                return;
            }
            AllocateMemory(1, sizeof(AppWindowLayer), (void**)&previous, FALSE);
            g_appWindowLayers = previous;
            previous->layer = window->layer;
            previous->next = layer;
            AllocateMemory(1, sizeof(AppWindowNode), (void**)&previous->windows, FALSE);
            previous->windows->window = window;
            previous->windows->next = NULL;
            return;
        }
        previous = layer;
    }

    AllocateMemory(1, sizeof(AppWindowLayer), (void**)&previous->next, FALSE);
    previous->next->layer = window->layer;
    previous->next->next = layer;
    AllocateMemory(1, sizeof(AppWindowNode), (void**)&previous->next->windows, FALSE);
    previous->next->windows->window = window;
    previous->next->windows->next = NULL;
}

// Original: COMBATFS.EXE 0x00414170
// FUNCTION: COMBATFS 0x00414170
void RemoveAppWindowLayer(AWIND* window)
{
    AppWindowLayer* previousLayer = NULL;
    for (AppWindowLayer* layer = g_appWindowLayers; layer; layer = layer->next) {
        if (layer->layer == window->layer) {
            AppWindowNode* previous = NULL;
            for (AppWindowNode* node = layer->windows; node; node = node->next) {
                if (node->window == window) {
                    if (previous) {
                        previous->next = node->next;
                    } else if (node->next) {
                        layer->windows = node->next;
                    } else {
                        AppWindowLayer* nextLayer = layer->next;
                        if (previousLayer) previousLayer->next = nextLayer;
                        else g_appWindowLayers = nextLayer;
                        FreeMemory((void**)&layer);
                    }
                    FreeMemory((void**)&node);
                    return;
                }
                previous = node;
            }
        }
        previousLayer = layer;
    }
}
