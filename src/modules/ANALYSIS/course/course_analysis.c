#include "course/course_analysis.h"
#include "course/course_state.h"
#include "dialogs/analysis_window.h"
#include "module/imports.h"
#include "recorder/recorder.h"
#include <fs6/view_block.h>

#define IDD_COURSE_ANALYSIS 0x14050003

// Format of NUMERIC.DLL
#define FORMAT_SCALE 0x1003a

// The graph uses a grid of 8192 by 6144 units, independent of the size of the window.
#define GRID_WIDTH 8192
#define GRID_HEIGHT 6144
#define GRID_X(value) ((value) * g_graphWindow.offscreen.dim.x / GRID_WIDTH)
#define GRID_Y(value) ((value) * g_graphWindow.offscreen.dim.y / GRID_HEIGHT)
#define GRAPH_LEFT 546
#define GRAPH_RIGHT 7646
#define GRAPH_TOP 232
#define GRAPH_BOTTOM 5912
#define HORIZONTAL_DIVISIONS 10
#define VERTICAL_DIVISIONS 8
#define HORIZONTAL_MARKS 9 // Between the divisions
#define VERTICAL_MARKS 7
#define DIVISION_SIZE 710.0 // Grid units, for both axes

#define COLOR_AXIS 0xf000
#define COLOR_COURSE 0xf00f

#define TEXT_SIZE 16

// Parameter block of the dialog.
typedef struct CourseDialog {
    int result;
    int (*accept)(void* dialog);
    int (*updateGraph)(GraphMessage message, unsigned index, void* dialog);
    int units; // GLOBAL::units_of_measure
    int hasScale;
    char* scale; // Without the sign
} CourseDialog;
typedef char CheckCourseDialog[sizeof(CourseDialog) == 0x18 ? 1 : -1];

int PrepareCourseAnalysis(void);
void FindCourseBounds(void);
void ExtendCourseBounds(const LATLONALT* position);
void MeasureCourse(void);
int UpdateCourseGraph(GraphMessage message, unsigned index, void* dialog);
int OpenCourseGraph(void* dialog);
int DrawCourseGraph(void);
int DrawCourseAxes(void);
int DrawCourse(void);
void ScaleCourse(void);
void ProjectCoursePosition(unsigned index, PIXPOINT* point);

// GLOBAL: ANALYSIS 0x20694170
int g_courseMeasured = 1;
// GLOBAL: ANALYSIS 0x20694178
char g_courseScaleText[TEXT_SIZE] = "Scale String";
// GLOBAL: ANALYSIS 0x20694188
CourseDialog g_courseDialog = { 0, AcceptDialog, UpdateCourseGraph, 0, 0, g_courseScaleText + 1 };

// The course is on the side of the 180th meridian, where longitudes change their sign.
// GLOBAL: ANALYSIS 0x20694220
int g_crossesDateLine = 0;

// Shows the recorded course from above.
// Original: ANALYSIS.DLL 0x206921e0
// FUNCTION: ANALYSIS 0x206921e0
int ShowCourseAnalysis(void)
{
    int error = PrepareCourseAnalysis();

    if (!error) {
        error = ImportTable.api.link->dialog_show(IDD_COURSE_ANALYSIS, &g_courseDialog);
        if (!error && g_courseDialog.result == 1)
            error = FinishAnalysis();
    }
    return error;
}

// Original: ANALYSIS.DLL 0x20692220
// FUNCTION: ANALYSIS 0x20692220
int PrepareCourseAnalysis(void)
{
    g_courseDialog.units = ImportTable.global.state->units_of_measure;
    g_courseDialog.hasScale = 0;
    FindCourseBounds();
    return 0;
}

// Original: ANALYSIS.DLL 0x20692250
// FUNCTION: ANALYSIS 0x20692250
int AcceptDialog(void* dialog)
{
    return 0;
}

// Retail starts with the sample before the first one. GetSamplePosition ignores this index
// and the position of the first sample counts twice.
// Original: ANALYSIS.DLL 0x20692260
// FUNCTION: ANALYSIS 0x20692260
void FindCourseBounds(void)
{
    unsigned i = 0;
    LATLONALT position;

    g_courseSampleCount = GetSampleCount();
    if (g_courseSampleCount > 0) {
        GetSamplePosition(i, &position);
        g_south.i = position.lat.i;
        g_south.f = position.lat.f;
        g_north.i = position.lat.i;
        g_north.f = position.lat.f;
        g_west.hi = position.lon.hi;
        g_west.lo = position.lon.lo;
        g_east.hi = position.lon.hi;
        g_east.lo = position.lon.lo;
    }
    for (; i <= g_courseSampleCount; ++i) {
        GetSamplePosition(i - 1, &position);
        ExtendCourseBounds(&position);
    }
    MeasureCourse();
}

// Longitudes near the 180th meridian are compared without a sign. The comparison with the
// northern border uses the integer part of the latitude against the fraction, as in retail.
// Original: ANALYSIS.DLL 0x206922f0
// FUNCTION: ANALYSIS 0x206922f0
void ExtendCourseBounds(const LATLONALT* position)
{
    if (position->lat.i < g_south.i
        || (position->lat.i == g_south.i && position->lat.f < g_south.f)) {
        g_south.i = position->lat.i;
        g_south.f = position->lat.f;
    }
    if (position->lat.i > g_north.i
        || (position->lat.i == g_north.i && position->lat.i > g_north.f)) {
        g_north.i = position->lat.i;
        g_north.f = position->lat.f;
    }

    if (position->lon.hi > 0x4000 && position->lon.hi < 0xc000) {
        if (position->lon.hi > g_east.hi
            || (position->lon.hi == g_east.hi && position->lon.lo > g_east.lo)) {
            g_crossesDateLine = 1;
            g_east.hi = position->lon.hi;
            g_east.lo = position->lon.lo;
        }
    } else {
        if ((long)position->lon.hi > (long)g_east.hi
            || (position->lon.hi == g_east.hi && position->lon.lo > g_east.lo)) {
            g_crossesDateLine = 0;
            g_east.hi = position->lon.hi;
            g_east.lo = position->lon.lo;
        }
    }

    if (position->lon.hi > 0x4000 && position->lon.hi < 0xc000) {
        if (position->lon.hi < g_west.hi
            || (position->lon.hi == g_west.hi && position->lon.lo < g_west.lo)) {
            g_crossesDateLine = 1;
            g_west.hi = position->lon.hi;
            g_west.lo = position->lon.lo;
        }
    } else {
        if ((long)position->lon.hi < (long)g_west.hi
            || (position->lon.hi == g_west.hi && position->lon.lo < g_west.lo)) {
            g_crossesDateLine = 0;
            g_west.hi = position->lon.hi;
            g_west.lo = position->lon.lo;
        }
    }
}

// Calculates the center and the size of the course. Longitudes are converted without a sign
// near the 180th meridian, otherwise with the function for latitudes, which keeps the sign.
// Original: ANALYSIS.DLL 0x20692460
// FUNCTION: ANALYSIS 0x20692460
void MeasureCourse(void)
{
    double west;
    double south;
    SIF48 latitude;
    ANGL48 longitude;
    SIF48 width;

    g_courseMeasured = 1;
    ImportTable.utility.link->latitudeToDouble(&g_courseHeight, &g_north);
    ImportTable.utility.link->latitudeToDouble(&south, &g_south);
    g_courseHeight -= south;
    g_centerLatitude = g_courseHeight * 0.5;
    g_centerLatitude += south;

    if (g_crossesDateLine == 1) {
        ImportTable.utility.link->longitudeToDouble(&g_longitudeRange, &g_east);
        ImportTable.utility.link->longitudeToDouble(&west, &g_west);
    } else {
        ImportTable.utility.link->latitudeToDouble(&g_longitudeRange, (SIF48*)&g_east);
        ImportTable.utility.link->latitudeToDouble(&west, (SIF48*)&g_west);
    }
    g_longitudeRange -= west;
    g_centerLongitude = g_longitudeRange * 0.5;
    g_centerLongitude += west;

    ImportTable.utility.link->doubleToLongitude(&g_longitudeRange, &longitude);
    ImportTable.utility.link->doubleToLatitude(&g_centerLatitude, &latitude);
    ImportTable.utility.link->longitudeToMeters(&longitude, &latitude, &width);
    ImportTable.utility.link->longitudeToDouble(&g_courseWidth, (ANGL48*)&width);
}

// Original: ANALYSIS.DLL 0x20692590
// FUNCTION: ANALYSIS 0x20692590
int UpdateCourseGraph(GraphMessage message, unsigned index, void* dialog)
{
    int error = 0;

    switch (message) {
    case GRAPH_CLOSE:
        CloseGraph(dialog);
        break;
    case GRAPH_DRAW:
        DrawCourseGraph();
        break;
    case GRAPH_OPEN:
        error = OpenCourseGraph(dialog);
        break;
    }
    return error;
}

// Original: ANALYSIS.DLL 0x206925d0
// FUNCTION: ANALYSIS 0x206925d0
int OpenCourseGraph(void* dialog)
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
    DrawCourseGraph();
    return 0;
}

// Original: ANALYSIS.DLL 0x20692680
// FUNCTION: ANALYSIS 0x20692680
int DrawCourseGraph(void)
{
    if (ImportTable.api.link->memory_set(g_graphWindow.offscreen.image, 0xff, g_graphWindow.offscreen.len))
        return -1;
    ScaleCourse();
    DrawCourseAxes();
    DrawCourse();
    ImportTable.api.link->app_window_update(&g_graphWindow);
    return 0;
}

// Draws two axes through the center with marks and the scale at the lower left.
// Original: ANALYSIS.DLL 0x206926d0
// FUNCTION: ANALYSIS 0x206926d0
int DrawCourseAxes(void)
{
    unsigned i;
    double left;
    double right;
    double top;
    double bottom;
    double position;

    ImportTable.global.state->color_var = COLOR_AXIS;
    ImportTable.graphics2D.link->drawVerticalLine(&g_graphWindow.offscreen, g_graphWindow.offscreen.dim.x / 2, GRID_Y(GRAPH_TOP), GRID_Y(GRAPH_BOTTOM));
    ImportTable.graphics2D.link->drawHorizontalLine(&g_graphWindow.offscreen, GRID_X(GRAPH_LEFT), GRID_X(GRAPH_RIGHT), g_graphWindow.offscreen.dim.y / 2);

    left = GRID_X(4046);
    right = GRID_X(4146);
    for (i = 1; i <= VERTICAL_MARKS; ++i) {
        position = GRID_Y((GRAPH_BOTTOM - GRAPH_TOP) * i / VERTICAL_DIVISIONS + GRAPH_TOP);
        ImportTable.graphics2D.link->drawHorizontalLine(&g_graphWindow.offscreen, (int)left, (int)right, (int)position);
    }

    top = GRID_Y(3022);
    bottom = GRID_Y(3122);
    for (i = 1; i <= HORIZONTAL_MARKS; ++i) {
        position = GRID_X((GRAPH_RIGHT - GRAPH_LEFT) * i / HORIZONTAL_DIVISIONS + GRAPH_LEFT);
        ImportTable.graphics2D.link->drawVerticalLine(&g_graphWindow.offscreen, (int)position, (int)top, (int)bottom);
    }

    // Scale with the length of two divisions
    left = GRID_X(546);
    right = GRID_X(1966);
    ImportTable.graphics2D.link->drawHorizontalLine(&g_graphWindow.offscreen, (int)left, (int)right, GRID_Y(5912));
    top = GRID_Y(5862);
    bottom = GRID_Y(5962);
    ImportTable.graphics2D.link->drawVerticalLine(&g_graphWindow.offscreen, (int)left, (int)top, (int)bottom);
    ImportTable.graphics2D.link->drawVerticalLine(&g_graphWindow.offscreen, (int)right, (int)top, (int)bottom);
    return 0;
}

// Original: ANALYSIS.DLL 0x20692a30
// FUNCTION: ANALYSIS 0x20692a30
int DrawCourse(void)
{
    unsigned i = 0;
    PIXPOINT from;
    PIXPOINT to;

    if (g_courseMeasured == 1 && g_courseSampleCount) {
        ImportTable.global.state->color_var = COLOR_COURSE;
        ProjectCoursePosition(i, &from);
        for (; i < g_courseSampleCount; ++i) {
            ProjectCoursePosition(i, &to);
            ImportTable.graphics2D.link->drawLine(&g_graphWindow.offscreen, from.x, from.y, to.x, to.y);
            from.x = to.x;
            from.y = to.y;
        }
    }
    return 0;
}

// Selects the scale so that the course fits into the graph. The dialog shows the length of
// two divisions.
// Original: ANALYSIS.DLL 0x20692ac0
// FUNCTION: ANALYSIS 0x20692ac0
void ScaleCourse(void)
{
    double horizontal = g_courseWidth * (1.0 / HORIZONTAL_DIVISIONS);
    double vertical = g_courseHeight * (1.0 / VERTICAL_DIVISIONS);
    int length;

    if (horizontal > vertical) {
        length = (int)(horizontal * 512.0);
        g_courseScale = horizontal / DIVISION_SIZE;
    } else {
        length = (int)(vertical * 512.0);
        g_courseScale = vertical / DIVISION_SIZE;
    }
    ImportTable.numeric.link->formatValue(&length, FORMAT_SCALE, g_courseScaleText);
    g_courseDialog.hasScale = 1;
}

// Converts the position of a sample to pixels.
// Original: ANALYSIS.DLL 0x20692b50
// FUNCTION: ANALYSIS 0x20692b50
void ProjectCoursePosition(unsigned index, PIXPOINT* point)
{
    double x;
    ANGL48 longitude;
    SIF48 meters;
    double y;
    double widthScale;
    double heightScale;
    LATLONALT position;

    widthScale = g_graphWindow.offscreen.dim.x / (double)GRID_WIDTH;
    heightScale = g_graphWindow.offscreen.dim.y / (double)GRID_HEIGHT;
    GetSamplePosition(index, &position);
    ImportTable.utility.link->latitudeToDouble(&y, &position.lat);
    y -= g_centerLatitude;

    if (g_crossesDateLine == 1) {
        ImportTable.utility.link->longitudeToDouble(&x, &position.lon);
        x -= g_centerLongitude;
        ImportTable.utility.link->doubleToLatitude(&x, (SIF48*)&longitude);
        ImportTable.utility.link->longitudeToMeters(&longitude, &position.lat, &meters);
        ImportTable.utility.link->latitudeToDouble(&x, &meters);
    } else {
        ImportTable.utility.link->latitudeToDouble(&x, (SIF48*)&position.lon);
        x -= g_centerLongitude;
        ImportTable.utility.link->doubleToLatitude(&x, (SIF48*)&longitude);
        ImportTable.utility.link->longitudeToMeters(&longitude, &position.lat, &meters);
        ImportTable.utility.link->latitudeToDouble(&x, &meters);
    }
    x /= g_courseScale;
    y /= g_courseScale;
    x += GRID_WIDTH / 2.0;
    y = GRID_HEIGHT / 2.0 - y;
    point->x = (int)(x * widthScale);
    point->y = (int)(y * heightScale);
}
