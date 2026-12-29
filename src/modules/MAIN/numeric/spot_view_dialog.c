#include "display/view_dialog.h"

// Variant of the dialog in display/view_dialog.c with a single preview window.

static int ReadSpotViewFields(ViewDialog* dialog);
static int UpdateSpotViewPreview(int message, ViewDialog* dialog, HWND parent);
static int SetSpotViewHeading(PIXPOINT* position, unsigned long event);

// GLOBAL: MAIN 0x20950a80
NumericRange g_spotViewDistanceRange = { 0, 0x004e0c00, "Foo", "Bar" };

// GLOBAL: MAIN 0x20950aa8
NumericRange g_spotViewAltitudeRange = { 0xffb1f400, 0x004e0c00, "Foo", "Bar" };

// Not referenced in the retail image. The values fit the zoom fields.
// GLOBAL: MAIN 0x20950ad0
NumericRange g_spotViewZoomRange = { 0x10, 0x7fff, "Foo", "Bar" };

// GLOBAL: MAIN 0x20950af8
ViewDialog g_spotViewDialog = { 0, ReadSpotViewFields, (int (*)(int, ViewDialog*, HWND*))UpdateSpotViewPreview };

// The rectangles are relative to the 1024 x 1024 image of the preview.
// GLOBAL: MAIN 0x20950b20
MOUSERECT g_spotRectangles[9] = {
    { MOUSE_RECT_PARENT, { 0, 0, 0x400, 0x7fff }, CURSOR_NONE },
    { MOUSE_RECT_PARENT, { 0, 0, 0x400, 0x400 }, CURSOR_NONE },
    { MOUSE_RECT_CHILD, { 0, 0, 0x400, 0x400 }, CURSOR_CROSSHAIR, 0, 0x20800000, 0, SetSpotViewHeading },
    { MOUSE_RECT_END_PARENT, { 0 }, CURSOR_NONE },
    { MOUSE_RECT_PARENT, { 0, 0x7ffe, 0xff, 0x7fff }, CURSOR_NONE },
    { MOUSE_RECT_CHILD, { 0, 0, 0x400, 1 }, CURSOR_NONE, 0, KEYBOARD_EVENT, 0, SetSpotViewHeading },
    { MOUSE_RECT_END_PARENT, { 0 }, CURSOR_NONE },
    { MOUSE_RECT_END_PARENT, { 0 }, CURSOR_NONE },
    { MOUSE_RECT_EOL, { 0 }, CURSOR_NONE }
};

// GLOBAL.time_of_day_master before the preview forced daylight.
// GLOBAL: MAIN 0x20956488
static volatile unsigned short g_spotSavedTimeOfDay = 0;

// GLOBAL: MAIN 0x20956490
static AWIND g_spotWindow = { 0 };

// Heading of the selected view, changed by the mouse and keyboard.
// GLOBAL: MAIN 0x20956550
static unsigned short* g_spotHeading = 0;

// GLOBAL: MAIN 0x20956558
static int g_spotMouseRegistered = 0;

// GLOBAL: MAIN 0x2095655c
static int g_spotSelection = 0;

// Checks the text of the zoom, distance and altitude fields that belong to the
// mode of the selected view.
// Original: MAIN.DLL 0x209433c0
// FUNCTION: MAIN 0x209433c0
static int ReadSpotViewFields(ViewDialog* dialog)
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
        ReadNumericField(&dialog->views[dialog->selected].spotAltitude, NUMERIC_LENGTH | NUMERIC_TRIMMED, &g_spotViewAltitudeRange);
        ReadNumericField(&dialog->views[dialog->selected].spotDistance, NUMERIC_LENGTH | NUMERIC_TRIMMED, &g_spotViewDistanceRange);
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

// Converts the text of a dialog field to check it against the limits. The value
// itself is not kept. Returns -1 if the field is invalid.
// Original: MAIN.DLL 0x20943510
// FUNCTION: MAIN 0x20943510
int ReadNumericField(DialogEdit* field, int format, const NumericRange* range)
{
    int value;
    int result = 0;
    int error = ImportTable.numeric.link->parseValueInRange(field->text, format, &value, range);
    field->status = error;
    if (error)
        result = -1;
    return result;
}

// Unlike the variant with two windows, this one receives the window handle itself.
// The return value only means something after VIEW_DIALOG_OPEN. Retail leaves it
// undefined on the other paths.
// Original: MAIN.DLL 0x20943550
// FUNCTION: MAIN 0x20943550
static int UpdateSpotViewPreview(int message, ViewDialog* dialog, HWND parent)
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

    g_spotHeading = &view->spotHeading;
    active = dialog->selected != -1 && dialog->count;

    switch (message) {
    case VIEW_DIALOG_UPDATE:
        if (!active)
            break;
        if (!g_spotMouseRegistered && view->type == VIEW_TYPE_NORMAL && view->mode == VIEW_MODE_SPOT) {
            ImportTable.api.link->mouse_sense_register(&g_spotWindow, g_spotRectangles, 0, 0);
            g_spotMouseRegistered = 1;
        }
        if (g_spotMouseRegistered && (view->type != VIEW_TYPE_NORMAL || view->mode != VIEW_MODE_SPOT)) {
            ImportTable.api.link->mouse_sense_unregister(&g_spotWindow, g_spotRectangles);
            g_spotMouseRegistered = 0;
        }
        if (g_spotSelection != dialog->selected) {
            g_spotSelection = dialog->selected;
            ImportTable.api.link->memory_copy(g_spotWindow.viewblock, view->window->viewblock, sizeof(VIEWBLOCK));
        }
        g_spotWindow.viewblock->view_transition = (unsigned short)g_spotWindow.viewblock->view_mode;
        g_spotWindow.viewblock->view_dir = view->direction;
        g_spotWindow.viewblock->spot_dir = view->spotHeading;
        g_spotWindow.viewblock->spot_pref = view->spotPreference;
        g_spotWindow.viewblock->spot_trans = view->spotTransitionOff == 0;
        g_spotWindow.viewblock->zoom_map = view->mapZoom << 5;
        ImportTable.numeric.link->parseValue(view->zoom[VIEW_MODE_COCKPIT].text, NUMERIC_ZOOM, &g_spotWindow.viewblock->zoom_cockpit);
        ImportTable.numeric.link->parseValue(view->zoom[VIEW_MODE_VIRTUAL_COCKPIT].text, NUMERIC_ZOOM, &g_spotWindow.viewblock->zoom_virtual);
        ImportTable.numeric.link->parseValue(view->zoom[VIEW_MODE_TOWER].text, NUMERIC_ZOOM, &g_spotWindow.viewblock->zoom_tower);
        ImportTable.numeric.link->parseValue(view->zoom[VIEW_MODE_SPOT].text, NUMERIC_ZOOM, &g_spotWindow.viewblock->zoom_spot);
        ImportTable.numeric.link->parseValue(view->zoom[VIEW_MODE_TRACK].text, NUMERIC_ZOOM, &g_spotWindow.viewblock->zoom_track);
        ImportTable.numeric.link->parseValue(view->spotDistance.text, NUMERIC_LENGTH, &g_spotWindow.viewblock->spot_dist);
        ImportTable.numeric.link->parseValue(view->spotAltitude.text, NUMERIC_LENGTH, &g_spotWindow.viewblock->spot_alt);
        ImportTable.global.state->frame_fract = 0;
        ImportTable.windows.link->setViewType(&g_spotWindow, view->type);
        ImportTable.windows.link->setViewMode(&g_spotWindow, view->mode);
        ImportTable.windows.link->setViewDirection(g_spotWindow.viewblock, view->direction);
        g_spotWindow.service_function(SERVICE_UPDATE, &g_spotWindow, 0, 0);
        if (view->type == VIEW_TYPE_NORMAL && view->mode == VIEW_MODE_SPOT) {
            // Mark the spot heading with a line from the center of the picture.
            centerX = g_spotWindow.blit_size.x >> 1;
            centerY = g_spotWindow.blit_size.y >> 1;
            radius = centerX < centerY ? centerX - 10 : centerY - 10;
            ImportTable.utilities.link->sinCos(*g_spotHeading, &sine, &cosine);
            x = centerX + (radius * sine >> 15);
            y = centerY - (radius * cosine >> 15);
            ImportTable.global.state->color_var = 0x6974;
            ImportTable.graphics2d.link->line(&g_spotWindow.offscreen, (unsigned short)x, (unsigned short)y, centerX, centerY);
        }
        ImportTable.api.link->app_window_update(&g_spotWindow);
        break;
    case VIEW_DIALOG_CLOSE:
        if (active) {
            if (g_spotMouseRegistered) {
                ImportTable.api.link->mouse_sense_unregister(&g_spotWindow, g_spotRectangles);
                g_spotMouseRegistered = 0;
            }
            ImportTable.api.link->app_window_dialog_close(&g_spotWindow);
            ImportTable.api.link->memory_free((void**)&g_spotWindow.viewblock);
            ImportTable.global.state->time_of_day_master = g_spotSavedTimeOfDay;
        } else {
            ImportTable.api.link->app_window_dialog_close(&g_spotWindow);
            ImportTable.api.link->memory_free((void**)&g_spotWindow.viewblock);
        }
        break;
    case VIEW_DIALOG_OPEN:
        if (active) {
            g_spotSavedTimeOfDay = ImportTable.global.state->time_of_day_master;
            ImportTable.global.state->time_of_day_master = 1;
            ImportTable.api.link->memory_set(&g_spotWindow, 0, sizeof(g_spotWindow));
            ImportTable.api.link->memory_alloc(1, sizeof(VIEWBLOCK), (void**)&g_spotWindow.viewblock, 1);
            if (ImportTable.api.link->app_window_dialog_open(parent, &g_spotWindow))
                return -1;
            g_spotWindow.service_function = view->window->service_function;
            ImportTable.api.link->memory_copy(g_spotWindow.viewblock, view->window->viewblock, sizeof(VIEWBLOCK));
            ImportTable.global.state->pcurrent_awind = &g_spotWindow;
            ImportTable.global.state->pcurrent_viewblock = g_spotWindow.viewblock;
            g_spotMouseRegistered = 0;
        } else {
            ImportTable.api.link->memory_set(&g_spotWindow, 0, sizeof(g_spotWindow));
            ImportTable.api.link->memory_alloc(1, sizeof(VIEWBLOCK), (void**)&g_spotWindow.viewblock, 1);
            if (ImportTable.api.link->app_window_dialog_open(parent, &g_spotWindow))
                return -1;
        }
        break;
    }
}

// A click in the preview turns the spot plane to that side of the aircraft. The
// number pad selects one of eight headings and the arrow keys turn it in small
// steps towards their side.
// Original: MAIN.DLL 0x209439f0
// FUNCTION: MAIN 0x209439f0
static int SetSpotViewHeading(PIXPOINT* position, unsigned long event)
{
    if (event != KEYBOARD_EVENT) {
        *g_spotHeading = ImportTable.utilities.link->angle(
            position->x - (g_spotWindow.blit_size.x >> 1), (g_spotWindow.blit_size.y >> 1) - position->y);
        return 1;
    }
    switch (position->x) {
    case VK_NUMPAD8:
        *g_spotHeading = 0;
        break;
    case VK_NUMPAD9:
        *g_spotHeading = 0x2000;
        break;
    case VK_NUMPAD6:
        *g_spotHeading = 0x4000;
        break;
    case VK_NUMPAD3:
        *g_spotHeading = 0x6000;
        break;
    case VK_NUMPAD2:
        *g_spotHeading = 0x8000;
        break;
    case VK_NUMPAD1:
        *g_spotHeading = 0xa000;
        break;
    case VK_NUMPAD4:
        *g_spotHeading = 0xc000;
        break;
    case VK_NUMPAD7:
        *g_spotHeading = 0xe000;
        break;
    case VK_LEFT:
        if (*g_spotHeading < 0x4000 || *g_spotHeading >= 0xc000)
            *g_spotHeading -= 0x200;
        else
            *g_spotHeading += 0x200;
        break;
    case VK_RIGHT:
        if (*g_spotHeading >= 0x4000 && *g_spotHeading < 0xc000)
            *g_spotHeading -= 0x200;
        else
            *g_spotHeading += 0x200;
        break;
    case VK_DOWN:
        if (*g_spotHeading >= 0x8000)
            *g_spotHeading -= 0x200;
        else
            *g_spotHeading += 0x200;
        break;
    case VK_UP:
        if (*g_spotHeading < 0x8000)
            *g_spotHeading -= 0x200;
        else
            *g_spotHeading += 0x200;
        break;
    }
    return 1;
}
