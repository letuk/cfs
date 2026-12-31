#include "map/symbolic_map.h"
#include "facilities/map_facilities.h"
#include <fs6/mouse_rectangles.h>
#include <math.h>
#include <stdlib.h>

#define API ImportTable.api.link
#define STATE ImportTable.global.state
#define G2D ImportTable.graphics2D.link
#define UTIL ImportTable.utility.link

#define ARCSECONDS_PER_DEGREE 3600
#define DEFAULT_SPACING 30
#define METERS_PER_DEGREE 111130.555555
#define LONGITUDE_UNITS_PER_DEGREE 11930464.711111
#define RADIANS_PER_METER 1.5705214859013757e-7
#define METERS_PER_LONGITUDE_UNIT 0.009314855560613882
#define FRACTION_SCALE 65536.0
#define MAP_MOUSE_EVENTS 0x20800000
#define LEFT_CLICK 0x20000000
#define RECT_EXTENT 32767

#define BLUE 0xf007
#define YELLOW 0xf009
#define BRIGHT_RED 0xf00f
#define BRIGHT_GREEN 0xf010
#define BRIGHT_BLUE 0xf011
#define BRIGHT_ORANGE 0xf013
#define BRIGHT_YELLOW 0xf014
#define SYMBOL_RADIUS 10
#define MARKER_RADIUS 5
#define SYMBOL_DEPTH 0x10000
#define AIRPORT_GLYPH 1
#define CENTER_MARGIN 10
#define AIRCRAFT_RADIUS 10
#define AIRCRAFT_MARGIN 15
#define FALLBACK_SIZE 40
#define OUTLINE_SPACING_1 60
#define OUTLINE_SPACING_2 120
#define OUTLINE_SPACING_3 300

extern int g_mapSearchArea[];

void UpdateSearchBound(AWIND* window);
void SelectGridSpacing(double* height, unsigned* latitude, unsigned* longitude);
void FindLatitudeLine(unsigned spacing, const SIF48* center, SIF48* line);
void FindLongitudeLine(unsigned spacing, const ANGL48* center, ANGL48* line);
void GetMapPoint(const LATLONALT* center, const SIF48* latitude,
                 const ANGL48* longitude, MapPoint* point);
double GetMetersPerPixel(AWIND* window, const SIF48* altitude);
void CopyMapCenter(LATLONALT* center, LATLONALT* position);
void GetGridOffset(AWIND* window, double* latitude, double* longitude);
int HandleMapMouse(PIXPOINT* position, unsigned long event);

// Grid intervals are in arcseconds. The last zero disables the grid.
// GLOBAL: SYM_MAPPER 0x20a95090
unsigned g_latitudeSpacing = DEFAULT_SPACING;
// GLOBAL: SYM_MAPPER 0x20a95094
unsigned g_longitudeSpacing = DEFAULT_SPACING;
// GLOBAL: SYM_MAPPER 0x20a95098
double g_gridHeights[17] = {
    0, 64, 256, 512, 1024, 2048, 4096, 8192, 16384,
    32768, 65536, 131072, 262144, 524288, 1048576, 2097152, 4194304
};
// GLOBAL: SYM_MAPPER 0x20a95120
unsigned g_latitudeIntervals[18] = {
    0, 0, 2, 5, 15, 30, 60, 120, 300, 600, 900, 1800, 3600, 7200, 18000, 36000, 54000, 0
};
// GLOBAL: SYM_MAPPER 0x20a95168
unsigned g_longitudeIntervals[18] = {
    0, 0, 2, 5, 15, 30, 60, 120, 300, 600, 900, 1800, 3600, 7200, 18000, 36000, 54000, 0
};
// GLOBAL: SYM_MAPPER 0x20a951b0
MOUSERECT g_mapMouse[] = {
    { MOUSE_RECT_PARENT, { 0, 0, RECT_EXTENT, RECT_EXTENT }, CURSOR_NONE },
    { MOUSE_RECT_CHILD, { 0, 0, RECT_EXTENT, RECT_EXTENT }, CURSOR_UPARROW,
      0, MAP_MOUSE_EVENTS, 0, HandleMapMouse },
    { MOUSE_RECT_END_PARENT, { 0 }, CURSOR_NONE },
    { MOUSE_RECT_EOL, { 0 }, CURSOR_NONE }
};
// GLOBAL: SYM_MAPPER 0x20a95260
double g_pixelsPerLatitudeSecond = -1;
// GLOBAL: SYM_MAPPER 0x20a95268
double g_pixelsPerLongitudeSecond = -1;
// GLOBAL: SYM_MAPPER 0x20a95270
SIF48 g_mapAltitude = { 0, 0x54bd, 10 };
// GLOBAL: SYM_MAPPER 0x20a95278
int g_firstUpdate = 1;

// GLOBAL: SYM_MAPPER 0x20a981f0
int g_symbolHalfWidth = 0;
// GLOBAL: SYM_MAPPER 0x20a981f4
int g_symbolHalfHeight = 0;
// GLOBAL: SYM_MAPPER 0x20a981f8
double g_latitudeSeconds = 0;
// GLOBAL: SYM_MAPPER 0x20a98200
int g_left = 0;
// GLOBAL: SYM_MAPPER 0x20a98208
double g_pixelsPerMeter = 0;
// Unreferenced span between the scale and the height, purpose unknown.
// GLOBAL: SYM_MAPPER 0x20a98210
unsigned char g_unusedMapStorage[1024] = { 0 };
// GLOBAL: SYM_MAPPER 0x20a98610
double g_height = 0;
// GLOBAL: SYM_MAPPER 0x20a98618
int g_bottom = 0;
// GLOBAL: SYM_MAPPER 0x20a98620
double g_latitude = 0;
// Retail reloads the stored double for the longitude pixel scale.
// GLOBAL: SYM_MAPPER 0x20a98628
volatile double g_cosLatitude = 0;
// GLOBAL: SYM_MAPPER 0x20a98630
int g_right = 0;
// GLOBAL: SYM_MAPPER 0x20a98638
double g_longitudeOffset = 0;
// GLOBAL: SYM_MAPPER 0x20a98640
double g_longitude = 0;
// GLOBAL: SYM_MAPPER 0x20a98648
int g_top = 0;
// Retail reloads the rounded grid longitude for the offset calculation.
// GLOBAL: SYM_MAPPER 0x20a98650
volatile double g_lineLongitude = 0;
// GLOBAL: SYM_MAPPER 0x20a98658
double g_latitudeOffset = 0;
// GLOBAL: SYM_MAPPER 0x20a98660
int g_width = 0;
// GLOBAL: SYM_MAPPER 0x20a98664
int g_heightPixels = 0;
// GLOBAL: SYM_MAPPER 0x20a98668
double g_longitudeSeconds = 0;
// GLOBAL: SYM_MAPPER 0x20a98670
double g_lineLatitude = 0;
// GLOBAL: SYM_MAPPER 0x20a98678
int g_shortSide = 0;
// GLOBAL: SYM_MAPPER 0x20a98680
double g_longitudeScale = 0;
// GLOBAL: SYM_MAPPER 0x20a98688
double g_metersPerPixel = 0;
// GLOBAL: SYM_MAPPER 0x20a98690
AWIND* g_mapWindow = NULL;
// GLOBAL: SYM_MAPPER 0x20a98698
MapPoint g_windowCenter = { 0 };
// GLOBAL: SYM_MAPPER 0x20a986a0
MapPoint g_gridOrigin = { 0 };
// GLOBAL: SYM_MAPPER 0x20a986a8
MapPoint g_referenceOrigin = { 0 };
// GLOBAL: SYM_MAPPER 0x20a986b0
LATLONALT g_gridLine = { 0 };
// GLOBAL: SYM_MAPPER 0x20a986c8
LATLONALT g_referenceLine = { 0 };
// GLOBAL: SYM_MAPPER 0x20a986e0
int g_initialized = 0;

// Refresh the search area's position when MAIN requests an update.
// Original: SYM_MAPPER.DLL 0x20a91030
// FUNCTION: SYM_MAPPER 0x20a91030
void UpdateSearchArea(void)
{
    GetAircraftPosition(g_mapSearchArea);
}


// Original: SYM_MAPPER.DLL 0x20a91040
// FUNCTION: SYM_MAPPER 0x20a91040
void GetAircraftPosition(int* position)
{
    position[0] = STATE->plane0time.lla.lat.i;
    position[1] = STATE->plane0time.lla.lon.hi;
    position[2] = STATE->plane0time.lla.alt.i;
}


// Limit facility searches to the shorter dimension of the map in meters.
// Original: SYM_MAPPER.DLL 0x20a91080
// FUNCTION: SYM_MAPPER 0x20a91080
void UpdateSearchBound(AWIND* window)
{
    if (g_latitudeSpacing >= 1 && g_longitudeSpacing >= 1) {
        if (g_latitudeSpacing <= ARCSECONDS_PER_DEGREE &&
            g_longitudeSpacing <= ARCSECONDS_PER_DEGREE)
            window->viewblock->map_data.search_bound = (long)(g_shortSide * g_metersPerPixel);
        else
            window->viewblock->map_data.search_bound = 0;
    } else {
        window->viewblock->map_data.search_bound = 0;
    }
}


// Refresh the grid and facility buffers when the zoom changes.
// Original: SYM_MAPPER.DLL 0x20a910f0
// FUNCTION: SYM_MAPPER 0x20a910f0
void UpdateMap(AWIND* window)
{
    LATLONALT* center = &window->viewblock->map_data.center_location;
    double pixelsPerSecond, cosine;

    g_mapWindow = window;
    if (window->viewblock->map_data.old_zoom_level != window->viewblock->map_data.zoom_level) {
        API->mouse_sense_register(window, g_mapMouse, 0, 0);
        GetMapAltitude(window, &g_mapAltitude, &STATE->visual_time.lla.alt);
        g_metersPerPixel = GetMetersPerPixel(window, &g_mapAltitude);
        g_pixelsPerMeter = 1.0 / g_metersPerPixel;

        if (g_firstUpdate == 1) {
            CopyMapCenter(center, &STATE->plane0time.lla);
            g_firstUpdate = 0;
        }

        AngleToDouble(&center->lat, &g_latitude);
        pixelsPerSecond = g_pixelsPerLatitudeSecond = (METERS_PER_DEGREE / ARCSECONDS_PER_DEGREE) / g_metersPerPixel;
        cosine = g_cosLatitude = cos(g_latitude * RADIANS_PER_METER);
        g_longitudeScale = cosine * METERS_PER_LONGITUDE_UNIT;
        g_pixelsPerLongitudeSecond = g_cosLatitude * pixelsPerSecond;
        SelectGridSpacing(&g_height, &g_latitudeSpacing, &g_longitudeSpacing);
        GetGridOffset(window, &g_latitudeOffset, &g_longitudeOffset);

        FindLatitudeLine(g_latitudeSpacing, &center->lat, &g_gridLine.lat);
        FindLongitudeLine(g_longitudeSpacing, &center->lon, &g_gridLine.lon);
        GetMapPoint(center, &g_gridLine.lat, &g_gridLine.lon, &g_gridOrigin);
        FindLatitudeLine(DEFAULT_SPACING, &center->lat, &g_referenceLine.lat);
        FindLongitudeLine(DEFAULT_SPACING, &center->lon, &g_referenceLine.lon);
        GetMapPoint(center, &g_referenceLine.lat, &g_referenceLine.lon, &g_referenceOrigin);

        UpdateSearchBound(window);
        if (window->viewblock->map_data.airports_buffer) {
            API->memory_free((void**)&window->viewblock->map_data.airports_buffer);
            window->viewblock->map_data.airports_buffer_size = 0;
        }
        if (window->viewblock->map_data.vors_buffer) {
            API->memory_free((void**)&window->viewblock->map_data.vors_buffer);
            window->viewblock->map_data.vors_buffer_size = 0;
        }
        SelectAirports(&window->viewblock->map_data, g_longitudeScale,
                       &window->viewblock->map_data.airports_buffer_size);
        SelectStations(&window->viewblock->map_data, g_longitudeScale,
                       &window->viewblock->map_data.vors_buffer_size);
        window->viewblock->map_data.old_zoom_level = window->viewblock->map_data.zoom_level;
    }
}

// Initialize the projection and center the first map on the aircraft.
// Original: SYM_MAPPER.DLL 0x20a91320
// FUNCTION: SYM_MAPPER 0x20a91320
void InitMap(AWIND* window)
{
    LATLONALT* center = &window->viewblock->map_data.center_location;
    double pixelsPerSecond, cosine;

    GetMapAltitude(window, &g_mapAltitude, &STATE->visual_time.lla.alt);
    g_metersPerPixel = GetMetersPerPixel(window, &g_mapAltitude);
    g_pixelsPerMeter = 1.0 / g_metersPerPixel;

    if (!g_initialized) {
        CopyMapCenter(center, &STATE->plane0time.lla);
        g_initialized = 1;
    }

    AngleToDouble(&center->lat, &g_latitude);
    pixelsPerSecond = g_pixelsPerLatitudeSecond = (METERS_PER_DEGREE / ARCSECONDS_PER_DEGREE) / g_metersPerPixel;
    cosine = g_cosLatitude = cos(g_latitude * RADIANS_PER_METER);
    g_longitudeScale = cosine * METERS_PER_LONGITUDE_UNIT;
    g_pixelsPerLongitudeSecond = g_cosLatitude * pixelsPerSecond;
    SelectGridSpacing(&g_height, &g_latitudeSpacing, &g_longitudeSpacing);
    GetGridOffset(window, &g_latitudeOffset, &g_longitudeOffset);

    FindLatitudeLine(g_latitudeSpacing, &center->lat, &g_gridLine.lat);
    FindLongitudeLine(g_longitudeSpacing, &center->lon, &g_gridLine.lon);
    GetMapPoint(center, &g_gridLine.lat, &g_gridLine.lon, &g_gridOrigin);
    FindLatitudeLine(DEFAULT_SPACING, &center->lat, &g_referenceLine.lat);
    FindLongitudeLine(DEFAULT_SPACING, &center->lon, &g_referenceLine.lon);
    GetMapPoint(center, &g_referenceLine.lat, &g_referenceLine.lon, &g_referenceOrigin);
}

// Use the first height threshold that covers the distance above ground.
// Original: SYM_MAPPER.DLL 0x20a91470
// FUNCTION: SYM_MAPPER 0x20a91470
void SelectGridSpacing(double* height, unsigned* latitude, unsigned* longitude)
{
    unsigned char index = 0;

    if (*height < 0)
        *height *= -1;
    while (*height > g_gridHeights[index]) {
        if (++index >= 17)
            break;
    }
    // Retail uses a one-based interval index. At height zero it reads
    // the preceding words (the high half of 4194304.0 and the final zero).
    *latitude = g_latitudeIntervals[index - 1];
    *longitude = g_longitudeIntervals[index - 1];
}

// Round the absolute latitude to the nearest grid interval.
// Original: SYM_MAPPER.DLL 0x20a91500
// FUNCTION: SYM_MAPPER 0x20a91500
void FindLatitudeLine(unsigned spacing, const SIF48* center, SIF48* line)
{
    int south = 0;
    double degrees, seconds, lineSeconds, meters;
    long whole;

    AngleToDouble(center, &g_latitude);
    degrees = g_latitude * (1.0 / METERS_PER_DEGREE);
    if (degrees < 0) {
        degrees *= -1;
        south = 1;
    }
    seconds = g_latitudeSeconds = degrees * ARCSECONDS_PER_DEGREE;
    if (spacing) {
        lineSeconds = (unsigned)(seconds / spacing - (-0.5)) * (double)spacing;
        meters = (lineSeconds * (1.0 / ARCSECONDS_PER_DEGREE)) * METERS_PER_DEGREE;
        g_lineLatitude = lineSeconds;
        whole = (long)meters;
        line->i = whole;
        line->f = (unsigned short)((meters - whole) * FRACTION_SCALE);
        // Retail negates only the whole part in the southern hemisphere.
        if (south == 1) {
            line->i = -whole;
            return;
        }
    } else {
        line->i = center->i;
        line->f = center->f;
    }
}

// Round the longitude to the nearest grid interval, measuring west from 360 degrees.
// Original: SYM_MAPPER.DLL 0x20a91600
// FUNCTION: SYM_MAPPER 0x20a91600
void FindLongitudeLine(unsigned spacing, const ANGL48* center, ANGL48* line)
{
    int west = 0;
    double degrees, seconds, lineSeconds, units, fraction;
    unsigned long whole;

    g_longitude = center->hi + (fraction = center->lo / FRACTION_SCALE);
    degrees = g_longitude * (1.0 / LONGITUDE_UNITS_PER_DEGREE);
    if (degrees > 180) {
        degrees -= 360;
        west = 1;
        degrees *= -1;
    }
    seconds = g_longitudeSeconds = degrees * ARCSECONDS_PER_DEGREE;
    if (west == 1)
        g_longitudeSeconds = seconds * -1;
    if (spacing) {
        lineSeconds = (unsigned)(seconds / spacing - (-0.5)) * (double)spacing;
        units = (lineSeconds * (1.0 / ARCSECONDS_PER_DEGREE)) * LONGITUDE_UNITS_PER_DEGREE;
        g_lineLongitude = lineSeconds;
        whole = (unsigned long)units;
        line->hi = whole;
        line->lo = (unsigned short)((units - whole) * FRACTION_SCALE);
        // As for latitude, the fractional word keeps its original sign.
        if (west == 1) {
            line->hi = 0 - whole;
            return;
        }
    } else {
        line->hi = center->hi;
        line->lo = center->lo;
    }
}


// Original: SYM_MAPPER.DLL 0x20a91730
// FUNCTION: SYM_MAPPER 0x20a91730
void DrawMapGrid(AWIND* window)
{
    MapPoint point;
    IMAGE* image;
    int left, right, y;
    int top, bottom, x;
    int dx, dy;
    int halfWidth, halfHeight;

    if (g_latitudeSpacing > ARCSECONDS_PER_DEGREE || g_latitudeSpacing < 1 ||
        g_longitudeSpacing > ARCSECONDS_PER_DEGREE || g_longitudeSpacing < 1)
        return;

    halfHeight = window->viewblock->size_y > 0 ? window->viewblock->size_y : -window->viewblock->size_y;
    halfWidth = window->viewblock->size_x > 0 ? window->viewblock->size_x : -window->viewblock->size_x;
    image = &window->offscreen;

    // Mark the center, aircraft and the two grid intersections. The fallback
    // rectangles retain the retail offsets and fixed 40-pixel dimensions.
    STATE->color_var = BRIGHT_BLUE;
    GetMapPoint(&window->viewblock->map_data.center_location,
                &window->viewblock->map_data.center_location.lat,
                &window->viewblock->map_data.center_location.lon, &point);
    if (point.x > 0 && point.x + CENTER_MARGIN < 2 * halfWidth &&
        point.y > 0 && point.y + CENTER_MARGIN < 2 * halfHeight) {
        G2D->drawHorizontalLine(image, point.x - MARKER_RADIUS, point.x + MARKER_RADIUS, point.y);
        G2D->drawVerticalLine(image, point.x, point.y - MARKER_RADIUS, point.y + MARKER_RADIUS);
    } else {
        G2D->drawRectangle(image, window->viewblock->bias_x - FALLBACK_SIZE / 2,
                           window->viewblock->bias_y - FALLBACK_SIZE / 2, FALLBACK_SIZE, FALLBACK_SIZE);
    }

    STATE->color_var = BRIGHT_GREEN;
    GetMapPoint(&window->viewblock->map_data.center_location,
                &STATE->plane0time.lla.lat, &STATE->plane0time.lla.lon, &point);
    if (point.x - AIRCRAFT_MARGIN > 0 && point.x + AIRCRAFT_MARGIN < 2 * halfWidth &&
        point.y - AIRCRAFT_MARGIN > 0 && point.y + AIRCRAFT_MARGIN < 2 * halfHeight) {
        G2D->drawHorizontalLine(image, point.x - AIRCRAFT_RADIUS, point.x + AIRCRAFT_RADIUS, point.y);
        G2D->drawVerticalLine(image, point.x, point.y - AIRCRAFT_RADIUS, point.y + AIRCRAFT_RADIUS);
    } else {
        GetMapPoint(&window->viewblock->map_data.center_location,
                    &window->viewblock->map_data.center_location.lat,
                    &window->viewblock->map_data.center_location.lon, &point);
        G2D->drawRectangle(image, window->viewblock->bias_x - AIRCRAFT_MARGIN,
                           window->viewblock->bias_y - AIRCRAFT_MARGIN, FALLBACK_SIZE, FALLBACK_SIZE);
    }

    STATE->color_var = BRIGHT_GREEN;
    GetMapPoint(&window->viewblock->map_data.center_location, &g_gridLine.lat, &g_gridLine.lon, &point);
    if (point.x - MARKER_RADIUS > 0 && point.x + MARKER_RADIUS < 2 * halfWidth &&
        point.y - MARKER_RADIUS > 0 && point.y + MARKER_RADIUS < 2 * halfHeight) {
        G2D->drawHorizontalLine(image, window->viewblock->bias_x - window->viewblock->size_x,
                                window->viewblock->bias_x + window->viewblock->size_x, point.y);
        G2D->drawVerticalLine(image, point.x, window->viewblock->bias_y - window->viewblock->size_y,
                              window->viewblock->bias_y + window->viewblock->size_y);
    } else {
        GetMapPoint(&window->viewblock->map_data.center_location,
                    &window->viewblock->map_data.center_location.lat,
                    &window->viewblock->map_data.center_location.lon, &point);
        G2D->drawRectangle(image, window->viewblock->bias_x - AIRCRAFT_RADIUS,
                           window->viewblock->bias_y - AIRCRAFT_RADIUS, FALLBACK_SIZE, FALLBACK_SIZE);
    }

    STATE->color_var = BRIGHT_YELLOW;
    GetMapPoint(&window->viewblock->map_data.center_location, &g_referenceLine.lat, &g_referenceLine.lon, &point);
    if (point.x - MARKER_RADIUS > 0 && point.x + MARKER_RADIUS < 2 * halfWidth &&
        point.y - MARKER_RADIUS > 0 && point.y + MARKER_RADIUS < 2 * halfHeight) {
        G2D->drawHorizontalLine(image, window->viewblock->bias_x - window->viewblock->size_x,
                                window->viewblock->bias_x + window->viewblock->size_x, point.y);
        G2D->drawVerticalLine(image, point.x, window->viewblock->bias_y - window->viewblock->size_y,
                              window->viewblock->bias_y + window->viewblock->size_y);
    } else {
        GetMapPoint(&window->viewblock->map_data.center_location,
                    &window->viewblock->map_data.center_location.lat,
                    &window->viewblock->map_data.center_location.lon, &point);
        G2D->drawRectangle(image, window->viewblock->bias_x - MARKER_RADIUS,
                           window->viewblock->bias_y - MARKER_RADIUS, FALLBACK_SIZE, FALLBACK_SIZE);
    }

    if (g_latitudeSpacing < DEFAULT_SPACING || g_longitudeSpacing < DEFAULT_SPACING)
        return;

    // Retail draws both sweeps from the same origin. A step truncated to
    // zero leaves the corresponding loop unable to advance.
    dy = (int)(g_latitudeSpacing * g_pixelsPerLatitudeSecond);
    dx = (int)(g_longitudeSpacing * g_pixelsPerLongitudeSecond);
    left = window->viewblock->bias_x - window->viewblock->size_x;
    right = window->viewblock->bias_x + window->viewblock->size_x;
    for (y = g_referenceOrigin.y; y < g_bottom; y += dy)
        G2D->drawHorizontalLine(image, left, right, y);
    for (y = g_referenceOrigin.y; y > 0; y -= dy)
        G2D->drawHorizontalLine(image, left, right, y);

    top = window->viewblock->bias_y - window->viewblock->size_y;
    bottom = window->viewblock->bias_y + window->viewblock->size_y;
    for (x = g_referenceOrigin.x; x < g_right; x += dx)
        G2D->drawVerticalLine(image, x, top, bottom);
    for (x = g_referenceOrigin.x; x > 0; x -= dx)
        G2D->drawVerticalLine(image, x, top, bottom);
}

// Clip the airport square in pixels, then express its corners in view coordinates.
// Original: SYM_MAPPER.DLL 0x20a91bc0
// FUNCTION: SYM_MAPPER 0x20a91bc0
int GetSymbolCorners(int x, int y, int depth, int* xs, int* ys, const MapPoint* point,
                     const double* scaleX, const double* scaleY)
{
    int left, right, top, bottom;

    if (point->x + SYMBOL_RADIUS < g_left || point->x - SYMBOL_RADIUS > g_right ||
        point->y + SYMBOL_RADIUS < g_top || point->y - SYMBOL_RADIUS > g_bottom)
        return 1;

    left = (int)((point->x - (point->x - SYMBOL_RADIUS >= g_left ? point->x - SYMBOL_RADIUS : g_left)) * *scaleX);
    right = (int)(((point->x + SYMBOL_RADIUS <= g_right ? point->x + SYMBOL_RADIUS : g_right) - point->x) * *scaleX);
    top = (int)((point->y - (point->y - SYMBOL_RADIUS >= g_top ? point->y - SYMBOL_RADIUS : g_top)) * *scaleY);
    bottom = (int)(((point->y + SYMBOL_RADIUS <= g_bottom ? point->y + SYMBOL_RADIUS : g_bottom) - point->y) * *scaleY);

    xs[0] = x - left;
    ys[0] = y + top;
    xs[1] = x + right;
    ys[1] = y + top;
    xs[2] = x + right;
    ys[2] = y - bottom;
    xs[3] = x - left;
    ys[3] = y - bottom;
    return 0;
}

// Draw the filled blue airport square using G2D's convex polygon renderer.
// Original: SYM_MAPPER.DLL 0x20a91cf0
// FUNCTION: SYM_MAPPER 0x20a91cf0
void DrawAirportSymbol(AWIND* window, const MapAirport* airport)
{
    MapPoint point;
    double inverseX, inverseY, scaleX, scaleY;
    int x, y, xs[4], ys[4];
    VIEWBLOCK* view;

    GetMapPoint(&window->viewblock->map_data.center_location,
                &airport->latitude, &airport->longitude, &point);
    view = window->viewblock;
    inverseX = 1.0 / view->size_x;
    inverseY = 1.0 / view->size_y;
    scaleX = inverseX * FRACTION_SCALE;
    scaleY = inverseY * FRACTION_SCALE;
    x = (int)(((point.x - view->bias_x) << 16) * inverseX);
    y = (int)(((point.y - view->bias_y) << 16) * inverseY);

    STATE->convex_surface = 1;
    STATE->scolor_var = BLUE;
    STATE->polygon_edge_list_ptr = STATE->polygon_edge_list_base;
    STATE->vcount = -1;
    g_symbolHalfWidth = (int)(scaleX * MARKER_RADIUS);
    g_symbolHalfHeight = (int)(scaleY * MARKER_RADIUS);
    if (!GetSymbolCorners(x, y, SYMBOL_DEPTH, xs, ys, &point, &scaleX, &scaleY)) {
        G2D->addPolygonPoint(window, xs[0], ys[0], SYMBOL_DEPTH);
        G2D->addPolygonPoint(window, xs[1], ys[1], SYMBOL_DEPTH);
        G2D->addPolygonPoint(window, xs[2], ys[2], SYMBOL_DEPTH);
        G2D->addPolygonPoint(window, xs[3], ys[3], SYMBOL_DEPTH);
        G2D->fillPolygon(&window->offscreen);
    }
}

// Draw glyph 1 from the G2D symbol table.
// Original: SYM_MAPPER.DLL 0x20a91ea0
// FUNCTION: SYM_MAPPER 0x20a91ea0
void DrawAirportMarker(AWIND* window, const MapPoint* point)
{
    STATE->scolor_var = YELLOW;
    G2D->drawSymbol(window, AIRPORT_GLYPH, (short)point->x, (short)point->y);
}

// Original: SYM_MAPPER.DLL 0x20a91ed0
// FUNCTION: SYM_MAPPER 0x20a91ed0
void DrawAirport(AWIND* window, MapAirport* airport, int mode)
{
    IMAGE* image = &window->offscreen;
    MapPoint from, to;
    unsigned i;

    switch (mode) {
    case 0:
        if (g_latitudeSpacing != OUTLINE_SPACING_1 && g_latitudeSpacing != OUTLINE_SPACING_2 &&
            g_latitudeSpacing != OUTLINE_SPACING_3) {
            GetMapPoint(&window->viewblock->map_data.center_location,
                        &airport->latitude, &airport->longitude, &from);
            if (from.y - MARKER_RADIUS > g_top && from.y + MARKER_RADIUS < g_bottom &&
                from.x - MARKER_RADIUS > g_left && from.x + MARKER_RADIUS < g_right) {
                STATE->color_var = BRIGHT_RED;
                G2D->drawRectangle(image, from.x - MARKER_RADIUS, from.y - MARKER_RADIUS,
                                   2 * MARKER_RADIUS, 2 * MARKER_RADIUS);
            }
        } else if (!API->string_compare(airport->name,
                                        // STRING: SYM_MAPPER 0x20a9527c
                                        "UNIV OF ILLINOIS WILLARD              ")) {
            STATE->color_var = BRIGHT_ORANGE;
            for (i = 0; i < g_airportOutline.count - 1; ++i) {
                GetMapPoint(&window->viewblock->map_data.center_location,
                            &g_airportOutline.points[i].latitude,
                            &g_airportOutline.points[i].longitude, &from);
                GetMapPoint(&window->viewblock->map_data.center_location,
                            &g_airportOutline.points[i + 1].latitude,
                            &g_airportOutline.points[i + 1].longitude, &to);
                if (!ClipLine(&from.x, &from.y, &to.x, &to.y, g_left, g_top, g_right, g_bottom))
                    G2D->drawLine(image, from.x, from.y, to.x, to.y);
            }
            // Close the outline with the last-to-first segment.
            GetMapPoint(&window->viewblock->map_data.center_location,
                        &g_airportOutline.points[g_airportOutline.count - 1].latitude,
                        &g_airportOutline.points[g_airportOutline.count - 1].longitude, &from);
            GetMapPoint(&window->viewblock->map_data.center_location,
                        &g_airportOutline.points[0].latitude,
                        &g_airportOutline.points[0].longitude, &to);
            if (!ClipLine(&from.x, &from.y, &to.x, &to.y, g_left, g_top, g_right, g_bottom))
                G2D->drawLine(image, from.x, from.y, to.x, to.y);
        }
        DrawAirportSymbol(window, airport);
        break;

    case 1:
        // Retail reads an uninitialized position here. DrawAirports only passes mode 0.
        if (from.y - MARKER_RADIUS > g_top && from.y + MARKER_RADIUS < g_bottom &&
            from.x - MARKER_RADIUS > g_left && from.x + MARKER_RADIUS < g_right) {
            DrawAirportMarker(window, &from);
            return;
        }
        break;
    }
}

// Draw selected airports within the current latitude search bound.
// Original: SYM_MAPPER.DLL 0x20a921b0
// FUNCTION: SYM_MAPPER 0x20a921b0
void DrawAirports(AWIND* window)
{
    MAP_DATA* map = &window->viewblock->map_data;
    MapAirport* airport = (MapAirport*)map->airports_buffer;
    unsigned i;

    if (airport) {
        for (i = 0; i < map->airports_buffer_size; ++airport, ++i) {
            long delta = airport->latitude.i - map->center_location.lat.i;
            if (delta < map->search_bound && delta > -map->search_bound)
                DrawAirport(window, airport, 0);
        }
    }
}

// Original: SYM_MAPPER.DLL 0x20a92210
// FUNCTION: SYM_MAPPER 0x20a92210
void GetMapY(const SIF48* center, const SIF48* latitude, int* y)
{
    SIF48 delta;
    double meters;

    // Retail subtracts the two words independently, without a fractional borrow.
    delta.i = latitude->i - center->i;
    delta.f = latitude->f - center->f;
    AngleToDouble(&delta, &meters);
    *y = (int)(g_windowCenter.y - meters / g_metersPerPixel);
}

// Original: SYM_MAPPER.DLL 0x20a92270
// FUNCTION: SYM_MAPPER 0x20a92270
void GetMapX(const LATLONALT* center, const ANGL48* longitude,
             const LATLONALT* unused, int* x)
{
    ANGL48 delta;
    SIF48 distance;
    double pixels, meters;

    // Retail ignores the third argument and uses the center latitude.
    // As in GetMapY, a fractional underflow wraps in the low word.
    delta.hi = longitude->hi - center->lon.hi;
    delta.lo = longitude->lo - center->lon.lo;
    UTIL->longitudeToMeters(&delta, &center->lat, &distance);
    meters = distance.i + distance.f / FRACTION_SCALE;
    pixels = meters / g_metersPerPixel;
    *x = (int)(g_windowCenter.x + pixels);
}

// Original: SYM_MAPPER.DLL 0x20a922f0
// FUNCTION: SYM_MAPPER 0x20a922f0
void GetMapPoint(const LATLONALT* center, const SIF48* latitude,
                 const ANGL48* longitude, MapPoint* point)
{
    GetMapY(&center->lat, latitude, &point->y);
    GetMapX(center, longitude, center, &point->x);
}

// Set the pixel bounds and scale the height above ground to the shorter side.
// Original: SYM_MAPPER.DLL 0x20a92320
// FUNCTION: SYM_MAPPER 0x20a92320
double GetMetersPerPixel(AWIND* window, const SIF48* altitude)
{
    double height;

    g_top = 0;
    g_left = 0;
    g_bottom = window->blit_size.y;
    g_right = window->blit_size.x;
    g_windowCenter.x = window->blit_size.x >> 1;
    g_windowCenter.y = window->blit_size.y >> 1;

    height = g_height = ((altitude->i * FRACTION_SCALE) + altitude->f) / 256.0
                        - STATE->ground_alt / 256.0;
    g_width = window->blit_size.x < 0 ? -window->blit_size.x : window->blit_size.x;
    g_heightPixels = window->blit_size.y < 0 ? -window->blit_size.y : window->blit_size.y;
    g_shortSide = g_width;
    if (g_width > g_heightPixels)
        g_shortSide = g_heightPixels;
    return height / g_shortSide;
}

// Copy just the latitude and longitude.
// Original: SYM_MAPPER.DLL 0x20a923d0
// FUNCTION: SYM_MAPPER 0x20a923d0
void CopyMapCenter(LATLONALT* center, LATLONALT* position)
{
    API->memory_copy(center, position, sizeof(SIF48) + sizeof(ANGL48));
}

// Double the zoom height and add the ground altitude.
// Original: SYM_MAPPER.DLL 0x20a923f0
// FUNCTION: SYM_MAPPER 0x20a923f0
void GetMapAltitude(AWIND* window, SIF48* altitude, SIF48* eyeAltitude)
{
    SIF48 height;
    unsigned short fraction;
    long ground;

    GetZoomAltitude(&window->viewblock->map_data.zoom_level, &height);
    fraction = height.f;
    height.f = fraction + fraction;
    height.i += height.i;
    if (fraction > height.f)
        ++height.i;

    ground = STATE->ground_alt;
    fraction = height.f;
    height.f += (unsigned short)ground;
    height.i += ground / 65536;
    if (fraction > height.f)
        ++height.i;
    API->memory_copy(altitude, &height, sizeof(height));

    // The eye height uses the upper byte of the fraction in the whole
    // part. Retail then doubles the lower byte and appends 0xff.
    height.i <<= 8;
    height.i += height.f >> 8;
    height.f = (unsigned short)((unsigned char)height.f << 8);
    height.f += height.f | 0xff;
    API->memory_copy(eyeAltitude, &height, sizeof(height));
}

// Calculate the grid offsets in arcseconds, initializing the scale on first use.
// Original: SYM_MAPPER.DLL 0x20a924e0
// FUNCTION: SYM_MAPPER 0x20a924e0
void GetGridOffset(AWIND* window, double* latitude, double* longitude)
{
    LATLONALT* center = &window->viewblock->map_data.center_location;
    SIF48 lat = { 0, 0, 0 };
    ANGL48 lon = { 0, 0, 0 };
    double pixelsPerSecond, seconds;

    if (g_pixelsPerLatitudeSecond < 0 || g_pixelsPerLongitudeSecond < 0) {
        GetMapAltitude(window, &g_mapAltitude, &STATE->visual_time.lla.alt);
        g_metersPerPixel = GetMetersPerPixel(window, &g_mapAltitude);
        pixelsPerSecond = (METERS_PER_DEGREE / ARCSECONDS_PER_DEGREE) / g_metersPerPixel;
        g_pixelsPerMeter = 1.0 / g_metersPerPixel;
        g_pixelsPerLongitudeSecond = cos(g_latitude * RADIANS_PER_METER) * pixelsPerSecond;
        g_pixelsPerLatitudeSecond = pixelsPerSecond;
        SelectGridSpacing(&g_height, &g_latitudeSpacing, &g_longitudeSpacing);
    }

    FindLatitudeLine(g_latitudeSpacing, &center->lat, &lat);
    FindLongitudeLine(g_longitudeSpacing, &center->lon, &lon);
    *latitude = g_lineLatitude - g_latitudeSeconds;
    seconds = g_longitudeSeconds;
    // Retail takes the subtraction path only at zero, even east of Greenwich.
    if (seconds == 0)
        *longitude = g_lineLongitude - g_longitudeSeconds;
    else
        *longitude = (g_lineLongitude + g_longitudeSeconds) * -1;
}

// Original: SYM_MAPPER.DLL 0x20a92650
// FUNCTION: SYM_MAPPER 0x20a92650
void MoveMapCenter(int east, int north, LATLONALT* center)
{
    SIF48 distance;
    ANGL48 longitude;

    distance.i = east;
    distance.f = 0;
    UTIL->metersToLongitude(&distance, &center->lat, &longitude);
    center->lat.i += north;
    center->lon.lo += longitude.lo;
    center->lon.hi += longitude.hi;
    if (center->lon.lo < longitude.lo)
        ++center->lon.hi;
}

// Activate the map on the first click and recenter an active map on the clicked position.
// Original: SYM_MAPPER.DLL 0x20a926c0
// FUNCTION: SYM_MAPPER 0x20a926c0
int HandleMapMouse(PIXPOINT* position, unsigned long event)
{
    if (event == LEFT_CLICK) {
        if (g_mapWindow == STATE->pactive_awind) {
            VIEWBLOCK* view = g_mapWindow->viewblock;
            double east = position->x - view->bias_x;
            double north = view->bias_y - position->y;
            east *= g_metersPerPixel;
            north *= g_metersPerPixel;
            MoveMapCenter((int)east, (int)north, &view->map_data.center_location);
            FindLatitudeLine(g_latitudeSpacing, &g_mapWindow->viewblock->map_data.center_location.lat,
                             &g_gridLine.lat);
            FindLongitudeLine(g_longitudeSpacing, &g_mapWindow->viewblock->map_data.center_location.lon,
                              &g_gridLine.lon);
            GetMapPoint(&g_mapWindow->viewblock->map_data.center_location,
                        &g_gridLine.lat, &g_gridLine.lon, &g_gridOrigin);
            FindLatitudeLine(DEFAULT_SPACING, &g_mapWindow->viewblock->map_data.center_location.lat,
                             &g_referenceLine.lat);
            FindLongitudeLine(DEFAULT_SPACING, &g_mapWindow->viewblock->map_data.center_location.lon,
                              &g_referenceLine.lon);
            GetMapPoint(&g_mapWindow->viewblock->map_data.center_location,
                        &g_referenceLine.lat, &g_referenceLine.lon, &g_referenceOrigin);
            return 1;
        }
        if (g_mapWindow)
            STATE->pactive_awind = g_mapWindow;
    }
    return 1;
}

// Original: SYM_MAPPER.DLL 0x20a92810
// FUNCTION: SYM_MAPPER 0x20a92810
void Unused28(int unused)
{
}
