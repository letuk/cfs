#include "module/functions.h"
#include <fs6/view_block.h>

// Draws the axis indicator in the center of the forward cockpit view.
// Original: MAIN.DLL 0x20931310
// Retail is hand-written assembly: every G2D call is wrapped in a stack
// alignment macro that VC5 cannot generate.
// FUNCTION: MAIN 0x20931310
void DrawAxisIndicator(AWIND* window)
{
    VIEWBLOCK* view = window->viewblock;
    IMAGE* image = &window->offscreen;
    unsigned size = view->size_x;

    if (view->view_type == VIEW_TYPE_MAP || view->view_mode != VIEW_MODE_COCKPIT ||
        view->view_dir != VIEW_DIR_FORWARD)
        return;
    ImportTable.global.state->color_var = 0xf00f;
    switch (ImportTable.global.state->axis_cycl) {
    case 1:
        // Four dots around the center.
        size >>= 6;
        ImportTable.graphics2d.link->pixel(image, view->bias_x - size, view->bias_y);
        ImportTable.graphics2d.link->pixel(image, view->bias_x + size, view->bias_y);
        ImportTable.graphics2d.link->pixel(image, view->bias_x, view->bias_y - size);
        ImportTable.graphics2d.link->pixel(image, view->bias_x, view->bias_y + size);
        break;
    case 2:
        size >>= 1;
        // The small and large variants share the drawing code.
    case 3:
        // Wings on both sides of a V below the center.
        size >>= 4;
        ImportTable.graphics2d.link->line(image, view->bias_x - size * 2, view->bias_y,
                                          view->bias_x - size, view->bias_y);
        ImportTable.graphics2d.link->line(image, view->bias_x - size, view->bias_y,
                                          view->bias_x, view->bias_y + size);
        ImportTable.graphics2d.link->line(image, view->bias_x, view->bias_y + size,
                                          view->bias_x + size, view->bias_y);
        ImportTable.graphics2d.link->line(image, view->bias_x + size, view->bias_y,
                                          view->bias_x + size * 2, view->bias_y);
        break;
    }
}
