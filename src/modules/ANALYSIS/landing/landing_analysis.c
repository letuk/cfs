#include "landing/landing_analysis.h"
#include "landing/landing_state.h"
#include "dialogs/analysis_window.h"
#include "module/imports.h"
#include "recorder/recorder.h"
#include <fs6/view_block.h>
// No function needs this header. VC5 orders some operands by the number of declarations in
// front of a function, and DrawLandingPath only matches with more of them.
#include <stdio.h>

#define IDD_LANDING_ANALYSIS 0x14050002

// Formats of NUMERIC.DLL
#define FORMAT_VERTICAL_SPEED 0x1000a
#define FORMAT_DISTANCE 0x10000

// The graph uses a grid of 8192 by 6144 units, independent of the size of the window.
// The altitude axis is at the left, the axis of the distance at the bottom.
#define GRID_WIDTH 8192
#define GRID_HEIGHT 6144
#define GRID_X(value) ((value) * g_graphWindow.offscreen.dim.x / GRID_WIDTH)
#define GRID_Y(value) ((value) * g_graphWindow.offscreen.dim.y / GRID_HEIGHT)
#define GRAPH_LEFT 250
#define GRAPH_RIGHT 7942
#define GRAPH_TOP 500
#define GRAPH_BOTTOM 5644
#define ALTITUDE_RANGE 256 // Feet
#define DISTANCE_DIVISIONS 5
#define DISTANCE_MARKS 4 // Between the divisions
#define ALTITUDE_Y(feet) GRID_Y(GRAPH_BOTTOM - (GRAPH_BOTTOM - GRAPH_TOP) * (feet) / ALTITUDE_RANGE)

#define COLOR_AXIS 0xf000
#define COLOR_PATH 0xf00f

#define TEXT_SIZE 16

// Parameter block of the dialog, which displays the texts next to the graph.
typedef struct LandingDialog {
    int result;
    int (*accept)(void* dialog);
    int (*updateGraph)(GraphMessage message, unsigned index, void* dialog);
    int hasVerticalSpeed;
    char* verticalSpeed;
    char* lowAltitude;
    char* highAltitude;
    char* distanceScale;
} LandingDialog;
typedef char CheckLandingDialog[sizeof(LandingDialog) == 0x20 ? 1 : -1];

int PrepareLandingAnalysis(void);
int UpdateLandingGraph(GraphMessage message, unsigned index, void* dialog);
int OpenLandingGraph(void* dialog);
int DrawLandingGraph(void);
int DrawLandingAxes(void);
int DrawLandingPath(void);
void ProjectLandingPosition(const LATLONALT* position, const LATLONALT* end, PIXPOINT* point);

// GLOBAL: ANALYSIS 0x20694108
char g_verticalSpeedText[TEXT_SIZE] = "V_VELOCITY";
// GLOBAL: ANALYSIS 0x20694118
char g_lowAltitudeText[TEXT_SIZE] = "100";
// GLOBAL: ANALYSIS 0x20694128
char g_highAltitudeText[TEXT_SIZE] = "200";
// GLOBAL: ANALYSIS 0x20694138
char g_distanceScaleText[TEXT_SIZE] = "H_SCALE";

// GLOBAL: ANALYSIS 0x20694148
LandingDialog g_landingDialog = {
    0, AcceptDialog, UpdateLandingGraph, 0, g_verticalSpeedText, g_lowAltitudeText, g_highAltitudeText, g_distanceScaleText
};

// Shows the altitude over the distance for the recorded landing.
// Original: ANALYSIS.DLL 0x20691920
// FUNCTION: ANALYSIS 0x20691920
int ShowLandingAnalysis(void)
{
    int error = PrepareLandingAnalysis();

    if (!error) {
        error = ImportTable.api.link->dialog_show(IDD_LANDING_ANALYSIS, &g_landingDialog);
        if (!error && g_landingDialog.result == 1)
            error = FinishAnalysis();
    }
    return error;
}

// Original: ANALYSIS.DLL 0x20691960
// FUNCTION: ANALYSIS 0x20691960
int PrepareLandingAnalysis(void)
{
    g_landingDialog.hasVerticalSpeed = 0;
    ImportTable.api.link->string_copy(g_verticalSpeedText, "+0");
    return 0;
}

// Original: ANALYSIS.DLL 0x20691990
// FUNCTION: ANALYSIS 0x20691990
int FinishAnalysis(void)
{
    return 0;
}

// Original: ANALYSIS.DLL 0x206919a0
// FUNCTION: ANALYSIS 0x206919a0
int UpdateLandingGraph(GraphMessage message, unsigned index, void* dialog)
{
    int error = 0;

    switch (message) {
    case GRAPH_CLOSE:
        CloseGraph(dialog);
        break;
    case GRAPH_DRAW:
        DrawLandingGraph();
        break;
    case GRAPH_OPEN:
        error = OpenLandingGraph(dialog);
        break;
    }
    return error;
}

// Original: ANALYSIS.DLL 0x206919e0
// FUNCTION: ANALYSIS 0x206919e0
int OpenLandingGraph(void* dialog)
{
    ImportTable.api.link->memory_set(&g_graphWindow, 0, sizeof(g_graphWindow));
    if (ImportTable.api.link->memory_alloc(1, sizeof(VIEWBLOCK), (void**)&g_graphWindow.viewblock, 1))
        return -1;
    if (ImportTable.api.link->app_window_dialog_open(dialog, &g_graphWindow))
        return -1;
    g_graphWindow.viewblock->size_x = g_graphWindow.offscreen.dim.x / 2;
    g_graphWindow.viewblock->size_y = -(g_graphWindow.offscreen.dim.y / 2);
    g_graphWindow.viewblock->bias_x = g_graphWindow.offscreen.dim.x / 2;
    g_graphWindow.viewblock->bias_y = g_graphWindow.offscreen.dim.y / 2;
    DrawLandingGraph();
    return 0;
}

// Original: ANALYSIS.DLL 0x20691a90
// FUNCTION: ANALYSIS 0x20691a90
int DrawLandingGraph(void)
{
    if (ImportTable.api.link->memory_set(g_graphWindow.offscreen.image, 0xff, g_graphWindow.offscreen.len))
        return -1;
    DrawLandingAxes();
    DrawLandingPath();
    ImportTable.api.link->app_window_update(&g_graphWindow);
    return 0;
}

// Original: ANALYSIS.DLL 0x20691ae0
// FUNCTION: ANALYSIS 0x20691ae0
int CloseGraph(void* dialog)
{
    ImportTable.api.link->app_window_dialog_close(&g_graphWindow);
    return ImportTable.api.link->memory_free((void**)&g_graphWindow.viewblock) ? -1 : 0;
}

// Original: ANALYSIS.DLL 0x20691b10
// FUNCTION: ANALYSIS 0x20691b10
int DrawLandingAxes(void)
{
    unsigned i;
    unsigned left;
    unsigned right;
    int top;
    int bottom;

    ImportTable.global.state->color_var = COLOR_AXIS;
    ImportTable.graphics2D.link->drawVerticalLine(&g_graphWindow.offscreen, GRID_X(GRAPH_LEFT), GRID_Y(GRAPH_TOP), GRID_Y(GRAPH_BOTTOM));
    ImportTable.graphics2D.link->drawHorizontalLine(&g_graphWindow.offscreen, GRID_X(GRAPH_LEFT), GRID_X(GRAPH_RIGHT), GRID_Y(GRAPH_BOTTOM));

    // Marks for the two altitudes
    ImportTable.graphics2D.link->drawHorizontalLine(&g_graphWindow.offscreen, GRID_X(200u), GRID_X(300u), ALTITUDE_Y(100u));
    ImportTable.graphics2D.link->drawHorizontalLine(&g_graphWindow.offscreen, GRID_X(200u), GRID_X(300u), ALTITUDE_Y(200u));

    // Marks for the distance
    for (i = 1; i <= DISTANCE_MARKS; ++i)
        ImportTable.graphics2D.link->drawVerticalLine(&g_graphWindow.offscreen,
            GRID_X((GRAPH_RIGHT - GRAPH_LEFT) * i / DISTANCE_DIVISIONS + GRAPH_LEFT), GRID_Y(5594u), GRID_Y(5694u));

    // Scale with the length of one division
    left = GRID_X(250u);
    right = GRID_X(1788u);
    ImportTable.graphics2D.link->drawHorizontalLine(&g_graphWindow.offscreen, left, right, GRID_Y(6000));
    top = GRID_Y(5950);
    bottom = GRID_Y(6050);
    ImportTable.graphics2D.link->drawVerticalLine(&g_graphWindow.offscreen, left, top, bottom);
    ImportTable.graphics2D.link->drawVerticalLine(&g_graphWindow.offscreen, right, top, bottom);
    return 0;
}

// Draws the path from sample to sample. The first sample on the ground gives the vertical
// speed at touchdown.
// Original: ANALYSIS.DLL 0x20691e00
// FUNCTION: ANALYSIS 0x20691e00
int DrawLandingPath(void)
{
    FlightSample sample;
    LATLONALT position;
    LATLONALT previous;
    LATLONALT older;
    LATLONALT end;
    PIXPOINT from;
    PIXPOINT to;
    unsigned i;
    unsigned count;
    unsigned division;
    int verticalSpeed;
    unsigned short bearing;
    unsigned char scale;
    unsigned char status;
    int touchedDown;

    if (ImportTable.api.link->memory_set(&previous, 0, sizeof(previous)))
        return -1;
    if (ImportTable.api.link->memory_set(&older, 0, sizeof(older)))
        return -1;
    ImportTable.global.state->color_var = COLOR_PATH;

    count = GetSampleCount();
    if (count == 1) {
        // One sample makes no line. Add a second one on the ground 2 units to the north.
        GetSample(0, &sample);
        sample.status = SAMPLE_ON_GROUND;
        sample.position.lat.i += 2;
        sample.position.alt.i = ImportTable.global.state->ground_alt >> 8;
        sample.position.alt.f = 0;
        SetSample(1, &sample);
        count = 2;
        SetSampleCount(count);
    }

    GetSamplePosition(count - 1, &end);
    g_groundAltitude = ((end.alt.i & 0xff) << 16) + end.alt.f;
    i = 0;
    GetSamplePosition(0, &position);
    ImportTable.utility.link->comparePositions(&position, &end, COMPARE_DISTANCE | COMPARE_LEVEL, &g_landingDistance, &bearing, &scale);
    ProjectLandingPosition(&position, &end, &from);
    division = (g_landingDistance << 8) / DISTANCE_DIVISIONS >> 8;
    ImportTable.numeric.link->formatValue(&division, FORMAT_DISTANCE, g_distanceScaleText);

    touchedDown = 0;
    verticalSpeed = 0;
    while (i < count) {
        ImportTable.api.link->memory_copy(&older, &previous, sizeof(older));
        ImportTable.api.link->memory_copy(&previous, &position, sizeof(previous));
        GetSamplePosition(i, &position);
        GetSampleStatus(i, &status);
        if (status == SAMPLE_ON_GROUND && !touchedDown) {
            touchedDown = 1;
            verticalSpeed = ((older.alt.i - previous.alt.i) * 256 - (previous.alt.f >> 8) + (older.alt.f >> 8)) * 120;
            if (verticalSpeed > 0)
                verticalSpeed = -verticalSpeed;
            ImportTable.numeric.link->formatValue(&verticalSpeed, FORMAT_VERTICAL_SPEED, g_verticalSpeedText);
            g_landingDialog.hasVerticalSpeed = 1;
        }
        if (status != SAMPLE_AIRBORNE && status != SAMPLE_ON_GROUND) {
            i = count + 1;
        } else {
            ProjectLandingPosition(&position, &end, &to);
            ImportTable.graphics2D.link->drawLine(&g_graphWindow.offscreen, from.x, from.y, to.x, to.y);
            ++i;
            from.x = to.x;
            from.y = to.y;
        }
    }
    return 0;
}

// Converts a position to pixels. Distances count back from the end of the landing,
// altitudes from the ground there. Altitudes from 256 m on are drawn at the upper limit.
// Original: ANALYSIS.DLL 0x206920a0
// FUNCTION: ANALYSIS 0x206920a0
void ProjectLandingPosition(const LATLONALT* position, const LATLONALT* end, PIXPOINT* point)
{
    unsigned distance;
    unsigned short bearing;
    unsigned char scale;
    int altitude;
    unsigned x;
    int y;

    ImportTable.utility.link->comparePositions(position, end, COMPARE_DISTANCE | COMPARE_LEVEL, &distance, &bearing, &scale);
    if (!(position->alt.i & 0x80000000)) {
        if (position->alt.i > 0x100)
            altitude = 0x1000000;
        else
            altitude = position->alt.f + ((position->alt.i & 0xff) << 16) - g_groundAltitude;
    } else {
        altitude = 0;
    }
    altitude = altitude / 256 * 839; // Feet with 16 fractional bits, 839 / 256 feet per metre
    if (altitude < 0)
        altitude = 0;
    else if (altitude > 0x1000000)
        altitude = 0x1000000;

    x = g_landingDistance - distance;
    if (x > g_landingDistance)
        x = g_landingDistance;
    point->x = ((GRAPH_RIGHT - GRAPH_LEFT) * x / g_landingDistance + GRAPH_LEFT) * g_graphWindow.offscreen.dim.x / GRID_WIDTH;
    y = GRAPH_BOTTOM - altitude / 256 * 20 / 256;
    point->y = GRID_Y(y);
    if (point->x > g_graphWindow.offscreen.dim.x)
        point->x = g_graphWindow.offscreen.dim.x - 1;
    if (point->y > g_graphWindow.offscreen.dim.y)
        point->y = g_graphWindow.offscreen.dim.y - 1;
}
