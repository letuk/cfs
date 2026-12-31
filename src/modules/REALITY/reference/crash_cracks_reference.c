// Readable C version of crash/crash_cracks.asm. The register arguments of the assembler are
// explicit parameters.
#include "module/linkage.h"
#include <fs6/view_block.h>

#define START 0x8000 // First point of a crack
#define UNITS 256 // Units of the table for the width and the height of the view
#define COLOR_EDGE 0
#define COLOR_CENTER 15

typedef struct CrackPoint {
    unsigned short x;
    unsigned short y;
} CrackPoint;

// Each row is one crack.
static const CrackPoint g_cracks[] = {
    { 8, START + 2 }, { 19, 57 }, { 9, 96 }, { 27, 147 },
    { 20, START + 229 }, { 16, 173 }, { 46, 96 }, { 40, 28 }, { 32, 2 },
    { 48, START + 2 }, { 40, 28 },
    { 40, START + 256 }, { 49, 205 }, { 64, 256 },
    { 238, START + 169 }, { 240, 256 },
    { 83, START + 72 }, { 88, 120 }, { 105, 89 }, { 108, 26 }, { 129, 2 },
    { 99, START + 173 }, { 121, 120 },
    { 12, START + 256 }, { 49, 161 },
    { 105, START + 89 }, { 121, 120 }, { 144, 67 }, { 160, 147 }, { 188, 164 },
    { 153, START + 106 }, { 182, 99 },
    { 163, START + 147 }, { 150, 188 }, { 158, 205 }, { 158, 256 },
    { 150, START + 188 }, { 131, 217 }, { 134, 253 },
    { 121, START + 120 }, { 99, 173 }, { 107, 217 }, { 104, 256 },
    { 68, START + 57 }, { 83, 72 }, { 91, 48 },
    { 99, START + 173 }, { 84, 217 }, { 88, 256 },
    { 99, START + 173 }, { 80, 144 },
    { 182, START + 99 }, { 185, 45 }, { 232, 2 },
    { 185, START + 45 }, { 177, 2 },
    { 187, START + 144 }, { 227, 101 },
    { 187, START + 144 }, { 185, 217 }, { 176, 256 },
    { 185, START + 217 }, { 195, 256 },
    { 248, START + 2 }, { 232, 53 }, { 200, 108 },
    { 232, START + 53 }, { 248, 96 }, { 233, 144 }, { 238, 169 }, { 200, 256 },
    { 49, START + 205 }, { 49, 161 }, { 73, 24 }, { 54, 28 }, { 56, 2 },
    { 233, START + 144 }, { 256, 164 }
};
#define CRACK_POINTS (sizeof(g_cracks) / sizeof(g_cracks[0]))

static int g_maxX;
static int g_maxY;

// Original: REALITY.DLL 0x20a619b4 for x and 0x20a619cb for y
static int Clip(int value, int maximum)
{
    if (value < 0)
        return 0;
    return value < maximum ? value : maximum;
}

// Original: REALITY.DLL 0x20a61948
static void DrawStroke(PIXPOINT from, PIXPOINT to, int offsetX, int offsetY)
{
    ImportTable.graphics2D.link->drawLine(&ImportTable.global.state->pcurrent_awind->offscreen,
        Clip(from.x + offsetX, g_maxX), Clip(from.y + offsetY, g_maxY),
        Clip(to.x + offsetX, g_maxX), Clip(to.y + offsetY, g_maxY));
}

// The view stores half of its size, the height as a negative number.
// Original: REALITY.DLL 0x20a619e2
static PIXPOINT ScalePoint(const VIEWBLOCK* view, unsigned x, unsigned y)
{
    PIXPOINT point;

    point.x = (unsigned)(2 * view->size_x) * x / UNITS + view->bias_x - view->size_x;
    point.y = (unsigned)(-2 * view->size_y) * y / UNITS + view->bias_y + view->size_y;
    return point;
}

// Draws cracks over the view from the cockpit. Each line has a dark edge of one pixel.
// Original: REALITY.DLL 0x20a61870
void DrawCracks(void)
{
    GLOBAL* state = ImportTable.global.state;
    const VIEWBLOCK* view = state->pcurrent_viewblock;
    PIXPOINT from = { 0, 0 };
    PIXPOINT to;
    unsigned i;

    state->lcolor_intensity = 0xffff;
    if (view->view_mode != VIEW_MODE_COCKPIT || view->view_type == VIEW_TYPE_MAP)
        return;

    g_maxX = 2 * view->size_x - 1;
    g_maxY = -2 * view->size_y - 1;
    for (i = 0; i < CRACK_POINTS; ++i) {
        to = ScalePoint(view, g_cracks[i].x, g_cracks[i].y & ~START);
        if (!(g_cracks[i].y & START)) {
            state->color_var = COLOR_EDGE;
            DrawStroke(from, to, -1, 0);
            DrawStroke(from, to, 1, 0);
            DrawStroke(from, to, 0, -1);
            DrawStroke(from, to, 0, 1);
            state->color_var = COLOR_CENTER;
            DrawStroke(from, to, 0, 0);
        }
        from = to;
    }
}
