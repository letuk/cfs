#include "dialogs/crash_dialog.h"
#include <fs6/view_block.h>

#define IDD_CRASH 0x14050001
#define FIRST_TIME (-22)
#define LAST_TIME 2
#define TIME_SPAN (LAST_TIME - FIRST_TIME)
#define TIME_LABELS 13
#define HEIGHT_LABELS 11
#define LABEL_SIZE 8

// Seconds between two labels
#define LABEL_INTERVAL (TIME_SPAN / (TIME_LABELS - 1))

// The graph is laid out on a grid that does not depend on the size of the window.
#define GRID_WIDTH 8192
#define GRID_HEIGHT 6144
#define GRID_X(value) (g_graphWindow.offscreen.dim.x * (value) / GRID_WIDTH)
#define GRID_Y(value) ((value) * g_graphWindow.offscreen.dim.y / GRID_HEIGHT)
#define GRAPH_LEFT 41
#define GRAPH_RIGHT 8151
#define GRAPH_TOP 31
#define GRAPH_BOTTOM 6113
#define COLUMN_WIDTH 675
#define ROW_HEIGHT 608

#define COLOR_GRID 0xf000
#define COLOR_TRACK 0xf00f
#define BACKGROUND 0xff

#define METERS_PER_FOOT 0.30480017489753664

// Five steps of the scale fill the graph.
#define SCALE_STEPS 5.0
#define SCALE_STEPS_IN_FEET 1.524000874365736 // Meters

// Retail advances six entries instead of one in g_meterScale. It only finds the limits 10 and 1000
// and then reads the constants behind the table.
#define METER_SCALE_STRIDE 6

// GLOBAL::units_of_measure
typedef enum MeasureUnits {
    UNITS_US = 0,
    UNITS_METRIC_FEET = 1, // Metric, altitudes in feet
    UNITS_METRIC = 2
} MeasureUnits;

// Formats of NUMERIC.DLL without leading zeros
typedef enum NumberFormat {
    FORMAT_UNSIGNED = 0x10000, // 16 bits
    FORMAT_TIME = 0x1000f, // Signed, 16 bits
    FORMAT_HEIGHT = 0x1001b // Up to seven digits
} NumberFormat;

// Steps of the height scale. The limits are in meters.
// GLOBAL: REALITY 0x20a63000
const Scale g_feetScale[] = {
    { 3, 2 }, { 7, 5 }, { 15, 10 }, { 30, 20 }, { 75, 50 }, { 150, 100 },
    { 300, 200 }, { 750, 500 }, { 1500, 1000 }, { 3000, 2000 }, { 7500, 5000 }, { 65535, 10000 }
};

// The last limit is 65335 in retail, probably a typing error.
// GLOBAL: REALITY 0x20a63060
const Scale g_meterScale[] = {
    { 10, 2 }, { 25, 5 }, { 50, 10 }, { 100, 20 }, { 250, 50 }, { 500, 100 },
    { 1000, 200 }, { 2500, 500 }, { 5000, 1000 }, { 10000, 2000 }, { 25000, 5000 }, { 65335, 10000 }
};

// GLOBAL: REALITY 0x20a64300
static char* g_timeLabels[TIME_LABELS] = { 0 };
// GLOBAL::crash_vertical_speed converted to meters per minute
// GLOBAL: REALITY 0x20a64334
static short g_metricSpeed = 0;
// GLOBAL: REALITY 0x20a64338
static char g_heightText[HEIGHT_LABELS][LABEL_SIZE] = { 0 };
// GLOBAL: REALITY 0x20a64390
static char g_timeText[TIME_LABELS][LABEL_SIZE] = { 0 };
// GLOBAL: REALITY 0x20a643f8
static char* g_heightLabels[HEIGHT_LABELS] = { 0 };
// GLOBAL: REALITY 0x20a64428
static char g_airspeed[12] = { 0 };
// GLOBAL: REALITY 0x20a64434
static char g_blankLabel[4] = { 0 };
// GLOBAL: REALITY 0x20a64438
static double g_minimum = 0;
// GLOBAL: REALITY 0x20a64440
static AWIND g_graphWindow = { 0 };
// GLOBAL: REALITY 0x20a64500
static double g_maximum = 0;
// Height of the graph in meters
// GLOBAL: REALITY 0x20a64508
static double g_range = 0;
// GLOBAL: REALITY 0x20a64510
static SIF48 g_highAltitude = { 0 };
// Height between two labels in feet or meters
// GLOBAL: REALITY 0x20a64518
static unsigned g_step = 0;
// GLOBAL: REALITY 0x20a64520
static SIF48 g_lowAltitude = { 0 };

// GLOBAL: REALITY 0x20a64218
char g_speedText[16] = "-";

// GLOBAL: REALITY 0x20a64228
CrashDialog g_crashDialog = {
    0, AcceptCrashDialog, UpdateGraph, 0, 0, g_speedText, g_airspeed,
    TIME_LABELS, g_timeLabels, HEIGHT_LABELS, g_heightLabels
};

// GLOBAL: REALITY 0x20a64280
DialogField g_crashFields[] = {
    { DIALOG_CHOICE, offsetof(CrashDialog, unitsStatus), DIALOG_CHOICE_SHORT, (void*)offsetof(GLOBAL, units_of_measure), 1 },
    { DIALOG_TEXT, offsetof(CrashDialog, verticalSpeed), DIALOG_CALLBACK, FormatSpeed, 0 },
    { DIALOG_TEXT, offsetof(CrashDialog, airspeed), DIALOG_NUMBER, (void*)offsetof(GLOBAL, crash_airspeed_true), 1 }
};

// GLOBAL: REALITY 0x20a642c0
RecordTable g_positions = { 0, 0, 32, sizeof(LATLONALT) };
// GLOBAL: REALITY 0x20a642e0
RecordTable g_points = { 0, 0, 32, sizeof(GraphPoint) };

// Shows the dialog with the last seconds before a crash.
// Original: REALITY.DLL 0x20a61a10
// FUNCTION: REALITY 0x20a61a10
int ShowCrashDialog(void)
{
    int error = PrepareCrashDialog();

    if (!error) {
        error = ImportTable.api.link->dialog_show(IDD_CRASH, &g_crashDialog);
        if (!error && g_crashDialog.result == 1)
            error = FinishCrashDialog();
    }
    ImportTable.api.link->table_delete_all(&g_points);
    return error;
}

// Collects the values of the dialog.
// Original: REALITY.DLL 0x20a61a60
// FUNCTION: REALITY 0x20a61a60
int PrepareCrashDialog(void)
{
    g_crashDialog.labelsReady = 0;
    g_metricSpeed = (short)(ImportTable.global.state->crash_vertical_speed * METERS_PER_FOOT);
    CollectPositions();
    ImportTable.utility.link->writeDialogFields(g_crashFields, 3, &g_crashDialog);
    SetGraphBounds();
    return 0;
}

// The dialog changes nothing.
// Original: REALITY.DLL 0x20a61ac0
// FUNCTION: REALITY 0x20a61ac0
int FinishCrashDialog(void)
{
    return 0;
}

// The dialog accepts every input.
// Original: REALITY.DLL 0x20a61ad0
// FUNCTION: REALITY 0x20a61ad0
int AcceptCrashDialog(void* dialog)
{
    return 0;
}

// Reads one position per second from the replay in DEMO.DLL and finds the lowest and the highest altitude.
// Original: REALITY.DLL 0x20a61ae0
// FUNCTION: REALITY 0x20a61ae0
void CollectPositions(void)
{
    unsigned i;
    LATLONALT* position;
    GraphPoint* point;
    int time;
    double fraction;
    double whole;

    ImportTable.api.link->table_delete_all(&g_positions);
    g_lowAltitude.i = 65536;
    g_lowAltitude.f = 0;
    g_highAltitude.i = 0;
    g_highAltitude.f = 0;

    for (i = 0; i <= TIME_SPAN; ++i) {
        position = ImportTable.api.link->table_create_entry(&g_positions);
        time = i + FIRST_TIME;
        ImportTable.demo.link->getReplayPosition(time, position);
        if (position->alt.i > g_highAltitude.i ||
            (position->alt.i == g_highAltitude.i && position->alt.f > g_highAltitude.f)) {
            g_highAltitude.i = position->alt.i;
            g_highAltitude.f = position->alt.f;
        }
        if (position->alt.i < g_lowAltitude.i ||
            (position->alt.i == g_lowAltitude.i && position->alt.f < g_lowAltitude.f)) {
            g_lowAltitude.i = position->alt.i;
            g_lowAltitude.f = position->alt.f;
        }
        point = ImportTable.api.link->table_create_entry(&g_points);
        point->time = i + FIRST_TIME;
        fraction = position->alt.f / 65536.0;
        whole = position->alt.i;
        point->height = fraction + whole;
    }
}

// Gives the dialog the limits and the points of the graph in meters and seconds.
// Original: REALITY.DLL 0x20a61be0
// FUNCTION: REALITY 0x20a61be0
void SetGraphBounds(void)
{
    ImportTable.utility.link->latitudeToDouble(&g_minimum, &g_lowAltitude);
    ImportTable.utility.link->latitudeToDouble(&g_maximum, &g_highAltitude);
    g_crashDialog.minimum = g_minimum;
    g_crashDialog.startTime = FIRST_TIME;
    g_crashDialog.endTime = LAST_TIME;
    g_crashDialog.maximum = g_maximum;
    g_crashDialog.points = g_points.records;
    g_crashDialog.pointCount = g_points.count;
}

// Dialog field that shows the vertical speed behind the minus sign of g_speedText.
// Original: REALITY.DLL 0x20a61c80
// FUNCTION: REALITY 0x20a61c80
int FormatSpeed(void* control, CrashDialog* dialog, DialogFieldAction action)
{
    if (action == DIALOG_FIELD_SHOW) {
        switch (ImportTable.global.state->units_of_measure) {
        case UNITS_US:
            ImportTable.numeric.link->formatValue(&ImportTable.global.state->crash_vertical_speed,
                                                   FORMAT_UNSIGNED, g_speedText + 1);
            break;
        case UNITS_METRIC_FEET:
        case UNITS_METRIC:
            ImportTable.numeric.link->formatValue(&g_metricSpeed, FORMAT_UNSIGNED, g_speedText + 1);
            break;
        }
    }
    return 0;
}

// Callback of the dialog for its graph window.
// Original: REALITY.DLL 0x20a61ce0
// FUNCTION: REALITY 0x20a61ce0
int UpdateGraph(GraphMessage message, unsigned index, void* dialog)
{
    int error = 0;

    switch (message) {
    case GRAPH_CLOSE:
        CloseGraph(dialog);
        break;
    case GRAPH_DRAW:
        DrawGraph();
        break;
    case GRAPH_OPEN:
        error = OpenGraph(dialog);
        break;
    default:
        error = -1;
    }
    return error;
}

// Opens the graph window with a view that covers all of it.
// Original: REALITY.DLL 0x20a61d30
// FUNCTION: REALITY 0x20a61d30
int OpenGraph(void* dialog)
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
    DrawGraph();
    return 0;
}

// Original: REALITY.DLL 0x20a61de0
// FUNCTION: REALITY 0x20a61de0
int DrawGraph(void)
{
    if (ImportTable.api.link->memory_set(g_graphWindow.offscreen.image, BACKGROUND, g_graphWindow.offscreen.len))
        return -1;
    SelectScale();
    DrawGrid();
    DrawTrack();
    ImportTable.api.link->app_window_update(&g_graphWindow);
    return 0;
}

// Original: REALITY.DLL 0x20a61e30
// FUNCTION: REALITY 0x20a61e30
int CloseGraph(void* dialog)
{
    ImportTable.api.link->app_window_dialog_close(&g_graphWindow);
    return ImportTable.api.link->memory_free((void**)&g_graphWindow.viewblock) ? -1 : 0;
}

// Draws a vertical line for every time label and a horizontal line for every height label.
// Original: REALITY.DLL 0x20a61e60
// FUNCTION: REALITY 0x20a61e60
int DrawGrid(void)
{
    unsigned i;

    ImportTable.global.state->color_var = COLOR_GRID;
    for (i = 0; i < TIME_LABELS; ++i)
        ImportTable.graphics2D.link->drawVerticalLine(&g_graphWindow.offscreen,
            GRID_X(GRAPH_LEFT + COLUMN_WIDTH * i), GRID_Y(GRAPH_TOP), GRID_Y(GRAPH_BOTTOM));

    for (i = 0; i < HEIGHT_LABELS; ++i)
        ImportTable.graphics2D.link->drawHorizontalLine(&g_graphWindow.offscreen,
            GRID_X(GRAPH_LEFT), GRID_X(GRAPH_RIGHT), GRID_Y(GRAPH_BOTTOM - ROW_HEIGHT * i));
    return 0;
}

// Connects the samples.
// Original: REALITY.DLL 0x20a61f50
// FUNCTION: REALITY 0x20a61f50
int DrawTrack(void)
{
    unsigned count = g_positions.count;
    unsigned i = 0;
    PIXPOINT from;
    PIXPOINT to;

    if (count > 0) {
        ImportTable.global.state->color_var = COLOR_TRACK;
        ProjectPosition(i, FIRST_TIME, &from);
        while (i < count) {
            ProjectPosition(i, i + FIRST_TIME, &to);
            ImportTable.global.state->color_var = COLOR_TRACK;
            ImportTable.graphics2D.link->drawLine(&g_graphWindow.offscreen, from.x, from.y, to.x, to.y);
            from = to;
            ++i;
        }
    }
    return 0;
}

// Selects the first scale that covers the difference in altitude.
// Original: REALITY.DLL 0x20a61fe0
// FUNCTION: REALITY 0x20a61fe0
void SelectScale(void)
{
    double difference = g_maximum - g_minimum;
    int units = ImportTable.global.state->units_of_measure;
    unsigned i = 0;

    switch (units) {
    case UNITS_METRIC:
        while (difference > g_meterScale[i * METER_SCALE_STRIDE].limit)
            ++i;
        g_step = g_meterScale[i * METER_SCALE_STRIDE].step;
        g_range = g_step * SCALE_STEPS;
        break;
    case UNITS_US:
    case UNITS_METRIC_FEET:
        while (difference > g_feetScale[i].limit)
            ++i;
        g_step = g_feetScale[i].step;
        g_range = g_step * SCALE_STEPS_IN_FEET;
        break;
    }
    if (difference == 0.0)
        g_range = 1.0;
    SetLabels();
}

// Writes the labels of both axes. Only every second horizontal line has a height.
// Original: REALITY.DLL 0x20a62110
// FUNCTION: REALITY 0x20a62110
void SetLabels(void)
{
    int time = FIRST_TIME;
    unsigned height = 0;
    unsigned i;
    char* text;

    for (i = 0; i < TIME_LABELS; ++i) {
        text = g_timeText[i];
        ImportTable.numeric.link->formatValue(&time, FORMAT_TIME, text);
        g_crashDialog.timeLabels[i] = text;
        time += LABEL_INTERVAL;
    }
    for (i = 0; i < HEIGHT_LABELS; ++i) {
        text = g_heightText[i];
        if ((i & 1) == 1)
            ImportTable.api.link->string_copy(text, g_blankLabel);
        else {
            ImportTable.numeric.link->formatValue(&height, FORMAT_HEIGHT, text);
            height += g_step;
        }
        g_crashDialog.heightLabels[i] = text;
    }
    g_crashDialog.labelsReady = 1;
}

// Converts the altitude of a sample and its time to a pixel of the graph.
// Original: REALITY.DLL 0x20a621d0
// FUNCTION: REALITY 0x20a621d0
void ProjectPosition(unsigned index, int time, PIXPOINT* point)
{
    double altitude;
    double x;
    double y;
    LATLONALT* samples = g_positions.records;

    ImportTable.utility.link->latitudeToDouble(&altitude, &samples[index].alt);
    x = time - (double)FIRST_TIME;
    x /= TIME_SPAN;
    y = (altitude - g_minimum) / g_range;
    y = GRAPH_BOTTOM - y * (GRAPH_BOTTOM - GRAPH_TOP);
    point->x = (long)(g_graphWindow.offscreen.dim.x * (GRAPH_LEFT - x * (GRAPH_LEFT - GRAPH_RIGHT)) / GRID_WIDTH);
    point->y = (long)(g_graphWindow.offscreen.dim.y * y / GRID_HEIGHT);
}
