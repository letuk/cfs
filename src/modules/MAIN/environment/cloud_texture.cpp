#include "daylight.h"
#include "sky_data.h"

struct CloudVertex {
    XYZ32 position;
    unsigned long unknown0C;
};

struct CloudCell {
    unsigned char column;
    unsigned char row;
};

struct TextureCell {
    CloudCell cell;
    short latitude;
    short longitude;
    unsigned char xOffset;
    unsigned char x;
    unsigned short unknown08;
    unsigned char zOffset;
    unsigned char z;
    unsigned short unknown0C;
};

struct CellFaces {
    unsigned short leadingRow;
    unsigned short trailingRow;
    unsigned short leadingColumn;
    unsigned short trailingColumn;
    unsigned short south;
    unsigned short north;
    unsigned short east;
    unsigned short west;
    unsigned short base;
};

#pragma pack(push, 2)
struct CloudTransform {
    unsigned short call;
    ANGL48* longitude;
    unsigned short place;
    unsigned short length;
    unsigned short unknown0A[3];
    unsigned long scale;
    unsigned short setup;
    unsigned short vertices;
    unsigned short first;
    unsigned short count;
    unsigned short coordinates[5][3];
    unsigned short end;
    SceneryCallback callback;
    unsigned short close;
};

struct CloudFace {
    unsigned short branch;
    unsigned short skip;
    unsigned short flag;
    unsigned short mask;
    unsigned short polygon;
    unsigned short edges;
    unsigned short points[4][2];
};

struct CloudWall {
    unsigned short branch;
    unsigned short skip;
    unsigned short flag;
    unsigned short mask;
    CloudFace face;
};

struct CloudCellScenery {
    unsigned short color;
    unsigned char palette;
    unsigned char mode;
    CloudWall walls[4];
    CloudFace base;
    unsigned short end;
    CloudFace top;
    unsigned short close;
};

struct TextureScenery {
    CloudTransform transform;
    CloudCellScenery cell;
};
#pragma pack(pop)

// GLOBAL: MAIN 0x2094e580
ANGL48 g_cellLongitude;
// GLOBAL: MAIN 0x2094e588
unsigned char g_cloudThreshold[2];
// GLOBAL: MAIN 0x2094e58a
XYZ32 g_columnStep;
// GLOBAL: MAIN 0x2094e596
XYZ32 g_cellHeight;
// GLOBAL: MAIN 0x2094e5a2
XYZ32 g_rowStep;
// GLOBAL: MAIN 0x2094e5ae
XYZ32 g_cloudHeights[3];
// GLOBAL: MAIN 0x2094e5d2
XYZ32* g_heightVectors[4] = {
    &g_cellHeight, &g_cloudHeights[0], &g_cloudHeights[1], &g_cloudHeights[2]
};
// GLOBAL: MAIN 0x2094e5e2
XYZ32 g_columnSpan;
// GLOBAL: MAIN 0x2094e5ee
XYZ32 g_rowSpan;
// GLOBAL: MAIN 0x2094e5fa
XYZ32 g_layerOrigin;
// GLOBAL: MAIN 0x2094e606
TextureCell g_textureCell;
// GLOBAL: MAIN 0x2094e614
CellFaces g_cellFaces;
// GLOBAL: MAIN 0x2094e626
unsigned short g_viewHeight;
// GLOBAL: MAIN 0x2094e628
long g_heightLimits[4];
// GLOBAL: MAIN 0x2094e638
long g_heightDivisor = 3;
// GLOBAL: MAIN 0x2094e63c
long g_heightFraction = 0x55555555;
// GLOBAL: MAIN 0x2094e640
LATLONALT* g_textureOrigin;
// GLOBAL: MAIN 0x2094e644
unsigned short g_textureCloud;
// GLOBAL: MAIN 0x2094e646
LATLONALT g_texturePosition;
// GLOBAL: MAIN 0x2094e660
unsigned char* g_textureMap;
// GLOBAL: MAIN 0x2094e664
SIF48 g_cellLatitude;
// GLOBAL: MAIN 0x2094e66c
unsigned char g_cloudPalette[2][4][4] = {
    { { 0xa2, 0xa2, 0xa2, 0xa2 }, { 0xa3, 0xa3, 0xa3, 0xa3 },
      { 0xa4, 0xa4, 0xa4, 0xa4 }, { 0xa5, 0xa5, 0xa5, 0xa5 } },
    { { 0xa3, 0xa4, 0xa4, 0xa3 }, { 0xa4, 0xa5, 0xa5, 0xa4 },
      { 0xa5, 0xa6, 0xa6, 0xa5 }, { 0xa6, 0xa7, 0xa7, 0xa6 } }
};

static void FinishCloudTransform();

// GLOBAL: MAIN 0x2094e68c
TextureScenery g_textureScenery = {
  {
    0x89, &g_cellLongitude, 0x4c, 0x36, { 0, 0, 0 }, 0, 0xc6, 0x1a, 0, 5,
    { { 0, 0, 0 }, { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 }, { 0, 0, 0 } },
    0x22, { 0x8c, FinishCloudTransform }, 0x22
  },
  {
    0x52, 0, 0x69,
    {
        { 0x39, 36, 0x94, 1, { 0x39, 28, 0x9c, 1, 5, 15,
            { { 4, 16 }, { 5, 16 }, { 11, 16 }, { 10, 8 } } } },
        { 0x39, 36, 0x9a, 1, { 0x39, 28, 0xa2, 1, 5, 15,
            { { 6, 16 }, { 7, 16 }, { 8, 16 }, { 11, 8 } } } },
        { 0x39, 36, 0x96, 1, { 0x39, 28, 0x9e, 1, 5, 15,
            { { 0, 16 }, { 1, 16 }, { 9, 16 }, { 8, 8 } } } },
        { 0x39, 36, 0x98, 1, { 0x39, 28, 0xa0, 1, 5, 15,
            { { 2, 16 }, { 3, 16 }, { 10, 16 }, { 9, 8 } } } }
    },
    { 0x39, 30, 0xa6, 0x8000, 5, 15,
        { { 12, 16 }, { 13, 16 }, { 14, 16 }, { 15, 8 } } },
    0x22,
    { 0x39, 28, 0xa4, 1, 5, 15,
        { { 8, 16 }, { 9, 16 }, { 10, 16 }, { 11, 8 } } },
    0x22
  }
};

// GLOBAL: MAIN 0x2094e7a0
unsigned short g_cloudAltitudes[5];
// GLOBAL: MAIN 0x2094e65e
unsigned short g_textureHeight;
// GLOBAL: MAIN 0x2094e7aa
CloudTextureCommands* g_textureCommand;
// GLOBAL: MAIN 0x2094e7ae
unsigned short g_paletteEntry;

static bool SampleCloud(unsigned short layer, CloudCell& origin, CloudCell& cell,
                        unsigned char& value);
static void SetCloudThreshold();

// Reconstruction helpers for the G3D vertex buffer and fixed-point steps.
static CloudVertex* CloudVertices()
{
    return (CloudVertex*)ImportTable.graphics3d.link->getVertices();
}

static XYZ32 Add(const XYZ32& a, const XYZ32& b)
{
    XYZ32 result = { a.x + b.x, a.y + b.y, a.z + b.z };
    return result;
}

static XYZ32 Subtract(const XYZ32& a, const XYZ32& b)
{
    XYZ32 result = { a.x - b.x, a.y - b.y, a.z - b.z };
    return result;
}

static XYZ32 Span(const XYZ32& step)
{
    XYZ32 result = { step.x * 16, step.y * 16, step.z * 16 };
    return result;
}

static unsigned CellIndex(CloudCell cell)
{
    return cell.column | (cell.row << 8);
}

static unsigned CloudLevel(unsigned value, unsigned threshold)
{
    unsigned level = value - threshold;
    return level < 3 ? level : 3;
}

// Original: MAIN.DLL 0x20939d8e
// Retail is hand-written assembly. G3D calls this return instruction from 0x2094e6ca.
// FUNCTION: MAIN 0x20939d8e
static void FinishCloudTransform()
{
}

// Original: MAIN.DLL 0x20938f80
// Retail is hand-written assembly. EAX, ECX, EDX give the origin and BX the cell.
// FUNCTION: MAIN 0x20938f80
static void DrawCloudCell(XYZ32 origin, CloudCell cell)
{
    unsigned char value = g_textureMap[CellIndex(cell)];
    if (value < g_cloudThreshold[0])
        return;
    unsigned level = CloudLevel(value, g_cloudThreshold[0]);
    unsigned parity = (cell.column & 1) * 2 + (cell.row & 1);
    GLOBAL* state = ImportTable.global.state;
    unsigned inside = state->inside_clouds != 0;
    g_textureScenery.cell.palette = g_cloudPalette[inside][level][parity];

    g_cellFaces.south = g_cellFaces.north = g_cellFaces.east = g_cellFaces.west = 1;
    g_cellFaces.base = 1;
    CloudVertex* vertices = CloudVertices();
    XYZ32 corners[4];
    corners[0] = origin;
    corners[1] = Add(corners[0], g_columnStep);
    corners[2] = Add(corners[1], g_rowStep);
    corners[3] = Subtract(corners[2], g_columnStep);
    for (unsigned i = 0; i < 4; ++i) {
        vertices[i * 2].position = corners[i];
        vertices[i * 2 + 1].position = corners[(i + 1) % 4];
        vertices[i + 8].position = Add(corners[i], *g_heightVectors[level]);
        vertices[i + 12].position = corners[i];
    }
    for (unsigned j = 100; j <= 108; ++j)
        vertices[j].position = Add(corners[j < 105 ? 0 : 3], *g_heightVectors[level]);

    if ((long)((unsigned long)g_heightLimits[level] - state->visual_position.y) >= 0)
        g_cellFaces.base = 0;

    // Neighbor coordinates wrap separately at the edges of the 256 by 256 map.
    CloudCell neighbors[4] = {
        { cell.column, (unsigned char)(cell.row - 1) },
        { (unsigned char)(cell.column + 1), cell.row },
        { cell.column, (unsigned char)(cell.row + 1) },
        { (unsigned char)(cell.column - 1), cell.row }
    };
    unsigned short* faces[4] = {
        &g_cellFaces.north, &g_cellFaces.east, &g_cellFaces.south, &g_cellFaces.west
    };
    for (unsigned edge = 0; edge < 4; ++edge) {
        unsigned char adjacent = g_textureMap[CellIndex(neighbors[edge])];
        if (adjacent < g_cloudThreshold[0])
            continue;
        unsigned other = CloudLevel(adjacent, g_cloudThreshold[0]);
        if (other >= level) {
            *faces[edge] = 0;
        } else {
            CloudVertex* wall = &vertices[2 * edge];
            wall[0].position = Add(wall[0].position, *g_heightVectors[other]);
            wall[1].position = Add(wall[1].position, *g_heightVectors[other]);
        }
    }
    ImportTable.graphics3d.link->runScenery(&g_textureScenery.cell);
}

// Original: MAIN.DLL 0x209394c0
// Retail is hand-written assembly. EAX, ECX, EDX give the origin and BX the cell.
// FUNCTION: MAIN 0x209394c0
static void DrawForwardRows(XYZ32 origin, CloudCell cell)
{
    g_cellFaces.leadingRow = 1;
    g_cellFaces.trailingRow = 0;
    origin = Subtract(origin, g_rowSpan);
    cell.row -= 16;
    for (int i = 0; i < 16; ++i) {
        DrawCloudCell(origin, cell);
        origin = Add(origin, g_rowStep);
        ++cell.row;
    }
}

// Original: MAIN.DLL 0x20939511
// Retail is hand-written assembly. EAX, ECX, EDX give the origin and BX the cell.
// FUNCTION: MAIN 0x20939511
static void DrawReverseRows(XYZ32 origin, CloudCell cell)
{
    g_cellFaces.leadingRow = 0;
    g_cellFaces.trailingRow = 1;
    origin = Add(origin, g_rowSpan);
    cell.row += 16;
    for (int i = 0; i <= 16; ++i) {
        DrawCloudCell(origin, cell);
        origin = Subtract(origin, g_rowStep);
        --cell.row;
    }
}

// Reconstruction helper for the four height cuts of a cell.
static void SetHeightCuts(long value, long& bottom, long& first, long& second, long& top)
{
    top = value;
    bottom = (long)(((__int64)value * g_heightFraction) >> 31);
    long step = (value - bottom) / g_heightDivisor;
    second = value - step;
    first = value - 2 * step;
}

// Original: MAIN.DLL 0x20939562
// Retail is hand-written assembly. AX selects the layer.
// FUNCTION: MAIN 0x20939562
void DrawCloudTexture(unsigned short layer)
{
    GLOBAL* state = ImportTable.global.state;
    if (state->map_view)
        return;

    SetCloudThreshold();
    unsigned char value;
    CloudCell originCell, cell;
    if (!SampleCloud(layer, originCell, cell, value))
        return;

    g_textureCell.x = originCell.column;
    g_textureCell.z = originCell.row;
    g_textureCell.cell = cell;
    g_textureMap = (unsigned char*)ImportTable.graphics2d.link->lockTexture(state->txtr_seg, 0, 0);
    unsigned index = g_textureCloud == 2 ? 1 : 0;
    const VISUALCLOUD& cloud = index ? state->visual_cloud_2 : state->visual_cloud_1;
    g_textureCell.xOffset = (unsigned char)(g_layerOffsets[index].x >> 8);
    g_textureCell.zOffset = (unsigned char)(g_layerOffsets[index].z >> 8);
    g_textureHeight = cloud.height;
    g_texturePosition.alt.i = (g_texturePosition.alt.i & 0xffff0000) |
                              (unsigned short)(cloud.altitude - (cloud.height >> 1));
    g_textureScenery.transform.scale = index ? 800 : 600;

    g_texturePosition.lat.i = g_textureOrigin->lat.i + g_textureCell.latitude * g_cellLatitude.i;
    g_texturePosition.lon.lo = g_textureOrigin->lon.lo;
    g_texturePosition.lon.hi = g_textureOrigin->lon.hi;
    ImportTable.utilities.link->metersToLongitude(&g_cellLatitude, &state->visual_time.lat,
                                       &g_cellLongitude);
    __int64 longitude = ((__int64)g_texturePosition.lon.hi << 16) | g_texturePosition.lon.lo;
    __int64 step = ((__int64)g_cellLongitude.hi << 16) | g_cellLongitude.lo;
    longitude += step * g_textureCell.longitude;
    g_texturePosition.lon.lo = (unsigned short)longitude;
    g_texturePosition.lon.hi = (unsigned long)(longitude >> 16);

    g_textureScenery.transform.coordinates[4][0] = g_textureCell.x;
    g_textureScenery.transform.coordinates[4][2] = g_textureCell.z;
    ImportTable.graphics3d.link->runScenery(&g_textureScenery.transform);
    g_viewHeight = (unsigned short)(state->visual_position.y >> 16);
    CloudVertex* vertices = CloudVertices();
    const XYZ32& origin = vertices[0].position;
    g_columnStep = Subtract(vertices[1].position, origin);
    g_columnSpan = Span(g_columnStep);
    g_rowStep = Subtract(vertices[3].position, origin);
    g_rowSpan = Span(g_rowStep);
    g_cellHeight = Subtract(vertices[2].position, origin);

    long thickness = (unsigned short)g_textureScenery.transform.scale * (unsigned long)g_textureHeight;
    long heightX = (long)(((__int64)g_cellHeight.x * thickness) >> 16);
    long heightY = (long)(((__int64)g_cellHeight.y * thickness) >> 16);
    long heightZ = (long)(((__int64)g_cellHeight.z * thickness) >> 16);
    SetHeightCuts(heightX, g_cellHeight.x, g_cloudHeights[0].x, g_cloudHeights[1].x, g_cloudHeights[2].x);
    SetHeightCuts(heightY, g_cellHeight.y, g_cloudHeights[0].y, g_cloudHeights[1].y, g_cloudHeights[2].y);
    SetHeightCuts(heightZ, g_cellHeight.z, g_cloudHeights[0].z, g_cloudHeights[1].z, g_cloudHeights[2].z);
    SetHeightCuts(thickness, g_heightLimits[0], g_heightLimits[1], g_heightLimits[2], g_heightLimits[3]);

    g_layerOrigin = vertices[4].position;
    g_cellFaces.trailingColumn = 0;
    g_cellFaces.leadingColumn = 1;
    XYZ32 position = Subtract(g_layerOrigin, g_columnSpan);
    cell = g_textureCell.cell;
    cell.column -= 16;
    for (int i = 0; i < 16; ++i) {
        DrawForwardRows(position, cell);
        DrawReverseRows(position, cell);
        position = Add(position, g_columnStep);
        ++cell.column;
    }

    g_cellFaces.trailingColumn = 1;
    g_cellFaces.leadingColumn = 0;
    position = Add(g_layerOrigin, g_columnSpan);
    cell = g_textureCell.cell;
    cell.column += 16;
    for (int j = 0; j <= 16; ++j) {
        DrawForwardRows(position, cell);
        DrawReverseRows(position, cell);
        position = Subtract(position, g_columnStep);
        --cell.column;
    }

    if (g_textureMap) {
        ImportTable.graphics2d.link->unlockTexture(state->txtr_seg, 0);
        g_textureMap = NULL;
    }
}

// Original: MAIN.DLL 0x20939a9f
// Retail is hand-written assembly. AX supplies the layer and returns validity
// in AH and the sampled value in AL. CX and BX give the original and shifted cells.
// FUNCTION: MAIN 0x20939a9f
static bool SampleCloud(unsigned short layer, CloudCell& origin, CloudCell& cell,
                        unsigned char& value)
{
    g_textureCloud = layer;
    unsigned index = layer == 2 ? 1 : 0;
    g_textureCommand = &g_skyScenery.textureCommands[index];
    g_cellLatitude.i = index ? 800 : 600;
    g_textureOrigin = index ? &g_upperCloud : &g_lowerCloud;
    ImportTable.graphics3d.link->drawScenery(g_textureCommand);

    GLOBAL* state = ImportTable.global.state;
    if (!state->texture_avail)
        return false;

    g_cellLatitude.i = 0x1000000 / g_cellLatitude.i;
    long latitude = state->visual_time.lat.i - g_textureOrigin->lat.i;
    long latCell = (long)(((__int64)latitude * 65536) / g_cellLatitude.i);
    origin.row = (unsigned char)(latCell >> 8);
    g_textureCell.latitude = (short)(latCell >> 16);

    unsigned short fraction = state->visual_time.lon.lo - g_textureOrigin->lon.lo;
    g_cloudLatitudeStep.f = fraction;
    g_cloudLatitudeStep.i = state->visual_time.lon.hi - g_textureOrigin->lon.hi -
                            (state->visual_time.lon.lo < g_textureOrigin->lon.lo);
    ImportTable.utilities.link->longitudeToMeters(&g_cloudLatitudeStep, &state->visual_time.lat,
                                       &g_cloudLongitudeStep);
    __int64 longitude = ((__int64)(long)g_cloudLongitudeStep.hi * 65536) + g_cloudLongitudeStep.lo;
    long lonCell = (long)(longitude / g_cellLatitude.i);
    origin.column = (unsigned char)(lonCell >> 8);
    g_textureCell.longitude = (short)(lonCell >> 16);

    const CloudTextureOffset& offset = g_layerOffsets[layer == 1 ? 0 : 1];
    cell.column = origin.column - (unsigned char)(offset.x >> 16);
    cell.row = origin.row - (unsigned char)(offset.z >> 16);
    unsigned char* map = (unsigned char*)ImportTable.graphics2d.link->lockTexture(state->txtr_seg, 0, 0);
    value = map[CellIndex(cell)];
    ImportTable.graphics2d.link->unlockTexture(state->txtr_seg, 0);
    return true;
}

// Original: MAIN.DLL 0x20939c83
// Retail is hand-written assembly. AX supplies the layer and returns contact.
// BX returns the signed distance to the nearest boundary on a miss and the
// offset of the reached height in g_cloudAltitudes on a contact. CX returns the
// sampled cell, which UpdateCloudVisibility uses by accident after a contact.
// FUNCTION: MAIN 0x20939c83
bool TestCloudContact(unsigned short layer, short& distance, unsigned short& sampledCell)
{
    SetCloudThreshold();
    GLOBAL* state = ImportTable.global.state;
    const VISUALCLOUD& cloud = layer == 2 ? state->visual_cloud_2 : state->visual_cloud_1;
    unsigned short halfHeight = cloud.height >> 1;
    unsigned short base = cloud.altitude - halfHeight;
    unsigned short height = halfHeight * 2;
    g_cloudAltitudes[0] = base;
    g_cloudAltitudes[4] = base + height;

    // The high half of the signed product rotates left by one bit.
    unsigned short high = (unsigned short)(((long)(short)height * (short)(g_heightFraction >> 16)) >> 16);
    short bottom = (short)((high << 1) | (high >> 15));
    short step = (short)(height - bottom) / (short)g_heightDivisor;
    g_cloudAltitudes[1] = base + bottom;
    g_cloudAltitudes[2] = base + bottom + step;
    g_cloudAltitudes[3] = base + bottom + 2 * step;

    CloudCell origin, cell;
    unsigned char value;
    if (!SampleCloud(layer, origin, cell, value) || value < g_cloudThreshold[1]) {
        distance = 0;
        return false;
    }

    unsigned short altitude = (unsigned short)state->visual_time.alt.i;
    unsigned level = CloudLevel(value, g_cloudThreshold[1]) + 1;
    unsigned short top = g_cloudAltitudes[level];
    if (altitude < base)
        distance = base - altitude;
    else if (altitude > top)
        distance = top - altitude;
    else {
        distance = level * sizeof(unsigned short);
        sampledCell = (unsigned short)CellIndex(origin);
        return true;
    }
    return false;
}

// Original: MAIN.DLL 0x20939d8f
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20939d8f
static void SetCloudThreshold()
{
    ImportTable.graphics2d.link->getColorEntry(0xa200, &g_paletteEntry);
    g_cloudThreshold[0] = g_cloudThreshold[1] = (unsigned char)(g_paletteEntry >> 8);
}
