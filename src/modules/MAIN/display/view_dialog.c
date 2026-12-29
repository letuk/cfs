#include "display/view_dialog.h"

// View settings dialog with a preview of the view and of its map.

static int ReadViewFields(ViewDialog* dialog);
static int UpdateViewPreviews(int message, ViewDialog* dialog, HWND* parents);
static int SetPreviewSpotHeading(PIXPOINT* position, unsigned long event);

// GLOBAL: MAIN 0x2094f1f8
NumericRange g_spotDistanceRange = { 0, 0x004e0c00, "Foo", "Bar" };

// GLOBAL: MAIN 0x2094f220
NumericRange g_spotAltitudeRange = { 0xffb1f400, 0x004e0c00, "Foo", "Bar" };

// Not referenced in the retail image. The values fit the zoom fields.
// GLOBAL: MAIN 0x2094f248
NumericRange g_zoomRange = { 0x10, 0x7fff, "Foo", "Bar" };

// GLOBAL: MAIN 0x2094f270
ViewDialog g_viewDialog = { 0, ReadViewFields, UpdateViewPreviews };

// The rectangles are relative to the 1024 x 1024 image of the preview.
// GLOBAL: MAIN 0x2094f290
MOUSERECT g_previewRectangles[9] = {
    { MOUSE_RECT_PARENT, { 0, 0, 0x400, 0x7fff }, CURSOR_NONE },
    { MOUSE_RECT_PARENT, { 0, 0, 0x400, 0x400 }, CURSOR_NONE },
    { MOUSE_RECT_CHILD, { 0, 0, 0x400, 0x400 }, CURSOR_CROSSHAIR, 0, 0x20800000, 0, SetPreviewSpotHeading },
    { MOUSE_RECT_END_PARENT, { 0 }, CURSOR_NONE },
    { MOUSE_RECT_PARENT, { 0, 0x7ffe, 0xff, 0x7fff }, CURSOR_NONE },
    { MOUSE_RECT_CHILD, { 0, 0, 0x400, 1 }, CURSOR_NONE, 0, KEYBOARD_EVENT, 0, SetPreviewSpotHeading },
    { MOUSE_RECT_END_PARENT, { 0 }, CURSOR_NONE },
    { MOUSE_RECT_END_PARENT, { 0 }, CURSOR_NONE },
    { MOUSE_RECT_EOL, { 0 }, CURSOR_NONE }
};

// GLOBAL.time_of_day_master before the preview forced daylight.
// GLOBAL: MAIN 0x209524f0
static volatile unsigned short g_previewSavedTimeOfDay = 0;

// GLOBAL: MAIN 0x209524f8
static AWIND g_previewWindow = { 0 };

// GLOBAL: MAIN 0x209525b8
static AWIND g_previewMapWindow = { 0 };

// Heading of the selected view, changed by the mouse and keyboard.
// GLOBAL: MAIN 0x20952678
static unsigned short* g_previewSpotHeading = 0;

// GLOBAL: MAIN 0x2095267c
static int g_previewMouseRegistered = 0;

// GLOBAL: MAIN 0x20952680
static int g_previewSelection = 0;

// Checks the text of the zoom, distance and altitude fields that belong to the
// mode of the selected view.
// Original: MAIN.DLL 0x209403e0
// FUNCTION: MAIN 0x209403e0
static int ReadViewFields(ViewDialog* dialog)
{
    int error = 0;
    unsigned short zoom;

    switch (dialog->views[dialog->selected].mode) {
    case VIEW_MODE_COCKPIT:
        error = ImportTable.numeric.link->parseValue(dialog->views[dialog->selected].zoom[VIEW_MODE_COCKPIT].text, NUMERIC_ZOOM, &zoom);
        dialog->views[dialog->selected].zoom[VIEW_MODE_COCKPIT].status = error;
        break;
    case VIEW_MODE_VIRTUAL_COCKPIT:
        error = ImportTable.numeric.link->parseValue(dialog->views[dialog->selected].zoom[VIEW_MODE_VIRTUAL_COCKPIT].text, NUMERIC_ZOOM, &zoom);
        dialog->views[dialog->selected].zoom[VIEW_MODE_VIRTUAL_COCKPIT].status = error;
        break;
    case VIEW_MODE_TOWER:
        error = ImportTable.numeric.link->parseValue(dialog->views[dialog->selected].zoom[VIEW_MODE_TOWER].text, NUMERIC_ZOOM, &zoom);
        dialog->views[dialog->selected].zoom[VIEW_MODE_TOWER].status = error;
        break;
    case VIEW_MODE_SPOT:
        ReadNumericField(&dialog->views[dialog->selected].spotAltitude, NUMERIC_LENGTH | NUMERIC_TRIMMED, &g_spotAltitudeRange);
        ReadNumericField(&dialog->views[dialog->selected].spotDistance, NUMERIC_LENGTH | NUMERIC_TRIMMED, &g_spotDistanceRange);
        error = ImportTable.numeric.link->parseValue(dialog->views[dialog->selected].zoom[VIEW_MODE_SPOT].text, NUMERIC_ZOOM, &zoom);
        dialog->views[dialog->selected].zoom[VIEW_MODE_SPOT].status = error;
        break;
    case VIEW_MODE_TRACK:
        error = ImportTable.numeric.link->parseValue(dialog->views[dialog->selected].zoom[VIEW_MODE_TRACK].text, NUMERIC_ZOOM, &zoom);
        dialog->views[dialog->selected].zoom[VIEW_MODE_TRACK].status = error;
        break;
    }
    return error;
}

// The return value only means something after VIEW_DIALOG_OPEN. Retail leaves it
// undefined on the other paths.
// Original: MAIN.DLL 0x20940530
// FUNCTION: MAIN 0x20940530
static int UpdateViewPreviews(int message, ViewDialog* dialog, HWND* parents)
{
    ViewSettings* view = &dialog->views[dialog->selected];
    int active;
    short sine;
    short cosine;
    int centerX;
    int centerY;
    int radius;
    int x;
    int y;

    g_previewSpotHeading = &view->spotHeading;
    active = dialog->selected != -1 && dialog->count;

    switch (message) {
    case VIEW_DIALOG_UPDATE:
        if (!active)
            break;
        if (!g_previewMouseRegistered && view->type == VIEW_TYPE_NORMAL && view->mode == VIEW_MODE_SPOT) {
            ImportTable.api.link->mouse_sense_register(&g_previewWindow, g_previewRectangles, 0, 0);
            g_previewMouseRegistered = 1;
        }
        if (g_previewMouseRegistered && (view->type != VIEW_TYPE_NORMAL || view->mode != VIEW_MODE_SPOT)) {
            ImportTable.api.link->mouse_sense_unregister(&g_previewWindow, g_previewRectangles);
            g_previewMouseRegistered = 0;
        }
        if (g_previewSelection != dialog->selected) {
            g_previewSelection = dialog->selected;
            ImportTable.api.link->memory_copy(g_previewWindow.viewblock, view->window->viewblock, sizeof(VIEWBLOCK));
            ImportTable.api.link->memory_copy(g_previewMapWindow.viewblock, view->window->viewblock, sizeof(VIEWBLOCK));
        }
        g_previewWindow.viewblock->view_transition = (unsigned short)g_previewWindow.viewblock->view_mode;
        g_previewWindow.viewblock->view_dir = view->direction;
        g_previewWindow.viewblock->spot_dir = view->spotHeading;
        g_previewWindow.viewblock->spot_pref = view->spotPreference;
        g_previewWindow.viewblock->spot_trans = view->spotTransitionOff == 0;
        g_previewWindow.viewblock->zoom_map = view->mapZoom << 5;
        g_previewMapWindow.viewblock->view_transition = (unsigned short)g_previewWindow.viewblock->view_mode;
        g_previewMapWindow.viewblock->view_dir = view->direction;
        g_previewMapWindow.viewblock->spot_dir = view->spotHeading;
        g_previewMapWindow.viewblock->spot_pref = view->spotPreference;
        g_previewMapWindow.viewblock->spot_trans = view->spotTransitionOff == 0;
        g_previewMapWindow.viewblock->zoom_map = view->mapZoom << 5;
        ImportTable.numeric.link->parseValue(view->zoom[VIEW_MODE_COCKPIT].text, NUMERIC_ZOOM, &g_previewWindow.viewblock->zoom_cockpit);
        ImportTable.numeric.link->parseValue(view->zoom[VIEW_MODE_VIRTUAL_COCKPIT].text, NUMERIC_ZOOM, &g_previewWindow.viewblock->zoom_virtual);
        ImportTable.numeric.link->parseValue(view->zoom[VIEW_MODE_TOWER].text, NUMERIC_ZOOM, &g_previewWindow.viewblock->zoom_tower);
        ImportTable.numeric.link->parseValue(view->zoom[VIEW_MODE_SPOT].text, NUMERIC_ZOOM, &g_previewWindow.viewblock->zoom_spot);
        ImportTable.numeric.link->parseValue(view->zoom[VIEW_MODE_TRACK].text, NUMERIC_ZOOM, &g_previewWindow.viewblock->zoom_track);
        ImportTable.numeric.link->parseValue(view->spotDistance.text, NUMERIC_LENGTH, &g_previewWindow.viewblock->spot_dist);
        ImportTable.numeric.link->parseValue(view->spotAltitude.text, NUMERIC_LENGTH, &g_previewWindow.viewblock->spot_alt);
        ImportTable.global.state->frame_fract = 0;
        ImportTable.windows.link->setViewType(&g_previewWindow, view->type);
        ImportTable.windows.link->setViewMode(&g_previewWindow, view->mode);
        ImportTable.windows.link->setViewDirection(g_previewWindow.viewblock, view->direction);
        g_previewWindow.service_function(SERVICE_UPDATE, &g_previewWindow, 0, 0);
        if (view->type == VIEW_TYPE_NORMAL && view->mode == VIEW_MODE_SPOT) {
            // Mark the spot heading with a line from the center of the picture.
            centerY = g_previewWindow.blit_size.y >> 1;
            centerX = g_previewWindow.blit_size.x >> 1;
            radius = centerX < centerY ? centerX - 10 : centerY - 10;
            ImportTable.utilities.link->sinCos(*g_previewSpotHeading, &sine, &cosine);
            x = centerX + (radius * sine >> 15);
            y = centerY - (radius * cosine >> 15);
            ImportTable.global.state->color_var = 0x6974;
            ImportTable.graphics2d.link->line(&g_previewWindow.offscreen, (unsigned short)x, (unsigned short)y, centerX, centerY);
        }
        ImportTable.api.link->app_window_update(&g_previewWindow);
        ImportTable.windows.link->setViewType(&g_previewMapWindow, VIEW_TYPE_MAP);
        ImportTable.windows.link->setViewDirection(g_previewMapWindow.viewblock, view->direction);
        g_previewMapWindow.service_function(SERVICE_UPDATE, &g_previewMapWindow, 0, 0);
        ImportTable.api.link->app_window_update(&g_previewMapWindow);
        break;
    case VIEW_DIALOG_CLOSE:
        if (active) {
            if (g_previewMouseRegistered) {
                ImportTable.api.link->mouse_sense_unregister(&g_previewWindow, g_previewRectangles);
                g_previewMouseRegistered = 0;
            }
            ImportTable.global.state->time_of_day_master = g_previewSavedTimeOfDay;
        }
        ImportTable.api.link->app_window_dialog_close(&g_previewWindow);
        ImportTable.api.link->memory_free((void**)&g_previewWindow.viewblock);
        ImportTable.api.link->app_window_dialog_close(&g_previewMapWindow);
        ImportTable.api.link->memory_free((void**)&g_previewMapWindow.viewblock);
        break;
    case VIEW_DIALOG_OPEN:
        if (active) {
            g_previewSavedTimeOfDay = ImportTable.global.state->time_of_day_master;
            ImportTable.global.state->time_of_day_master = 1;
            ImportTable.api.link->memory_set(&g_previewWindow, 0, sizeof(g_previewWindow));
            ImportTable.api.link->memory_alloc(1, sizeof(VIEWBLOCK), (void**)&g_previewWindow.viewblock, 1);
            if (ImportTable.api.link->app_window_dialog_open(parents[0], &g_previewWindow)) {
                ImportTable.api.link->memory_free((void**)&g_previewWindow.viewblock);
                return -1;
            }
            ImportTable.api.link->memory_set(&g_previewMapWindow, 0, sizeof(g_previewMapWindow));
            ImportTable.api.link->memory_alloc(1, sizeof(VIEWBLOCK), (void**)&g_previewMapWindow.viewblock, 1);
            if (ImportTable.api.link->app_window_dialog_open(parents[1], &g_previewMapWindow)) {
                ImportTable.api.link->memory_free((void**)&g_previewWindow.viewblock);
                ImportTable.api.link->memory_free((void**)&g_previewMapWindow.viewblock);
                return -1;
            }
            g_previewWindow.service_function = view->window->service_function;
            ImportTable.api.link->memory_copy(g_previewWindow.viewblock, view->window->viewblock, sizeof(VIEWBLOCK));
            g_previewMapWindow.service_function = view->window->service_function;
            ImportTable.api.link->memory_copy(g_previewMapWindow.viewblock, view->window->viewblock, sizeof(VIEWBLOCK));
            ImportTable.global.state->pcurrent_awind = &g_previewWindow;
            ImportTable.global.state->pcurrent_viewblock = g_previewWindow.viewblock;
            g_previewMouseRegistered = 0;
        } else {
            ImportTable.api.link->memory_set(&g_previewWindow, 0, sizeof(g_previewWindow));
            ImportTable.api.link->memory_alloc(1, sizeof(VIEWBLOCK), (void**)&g_previewWindow.viewblock, 1);
            if (ImportTable.api.link->app_window_dialog_open(parents[0], &g_previewWindow))
                return -1;
            ImportTable.api.link->memory_set(&g_previewMapWindow, 0, sizeof(g_previewMapWindow));
            ImportTable.api.link->memory_alloc(1, sizeof(VIEWBLOCK), (void**)&g_previewMapWindow.viewblock, 1);
            if (ImportTable.api.link->app_window_dialog_open(parents[1], &g_previewMapWindow))
                return -1;
        }
        break;
    }
}

// A click in the preview turns the spot plane to that side of the aircraft. The
// number pad selects one of eight headings and the arrow keys turn it in small
// steps towards their side.
// Original: MAIN.DLL 0x20940b90
// FUNCTION: MAIN 0x20940b90
static int SetPreviewSpotHeading(PIXPOINT* position, unsigned long event)
{
    if (event != KEYBOARD_EVENT) {
        *g_previewSpotHeading = ImportTable.utilities.link->angle(
            position->x - (g_previewWindow.blit_size.x >> 1), (g_previewWindow.blit_size.y >> 1) - position->y);
        return 1;
    }
    switch (position->x) {
    case VK_NUMPAD8:
        *g_previewSpotHeading = 0;
        break;
    case VK_NUMPAD9:
        *g_previewSpotHeading = 0x2000;
        break;
    case VK_NUMPAD6:
        *g_previewSpotHeading = 0x4000;
        break;
    case VK_NUMPAD3:
        *g_previewSpotHeading = 0x6000;
        break;
    case VK_NUMPAD2:
        *g_previewSpotHeading = 0x8000;
        break;
    case VK_NUMPAD1:
        *g_previewSpotHeading = 0xa000;
        break;
    case VK_NUMPAD4:
        *g_previewSpotHeading = 0xc000;
        break;
    case VK_NUMPAD7:
        *g_previewSpotHeading = 0xe000;
        break;
    case VK_LEFT:
        if (*g_previewSpotHeading < 0x4000 || *g_previewSpotHeading >= 0xc000)
            *g_previewSpotHeading -= 0x200;
        else
            *g_previewSpotHeading += 0x200;
        break;
    case VK_RIGHT:
        if (*g_previewSpotHeading >= 0x4000 && *g_previewSpotHeading < 0xc000)
            *g_previewSpotHeading -= 0x200;
        else
            *g_previewSpotHeading += 0x200;
        break;
    case VK_DOWN:
        if (*g_previewSpotHeading >= 0x8000)
            *g_previewSpotHeading -= 0x200;
        else
            *g_previewSpotHeading += 0x200;
        break;
    case VK_UP:
        if (*g_previewSpotHeading < 0x8000)
            *g_previewSpotHeading -= 0x200;
        else
            *g_previewSpotHeading += 0x200;
        break;
    }
    return 1;
}
