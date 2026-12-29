#include "database/surface.h"

enum {
    // Neighbors with the same seed. A blended surface softens its other borders.
    SAME_WEST = 0x01,
    SAME_EAST = 0x02,
    SAME_SOUTH = 0x04,
    SAME_NORTH = 0x08,
    SAME_SOUTH_WEST = 0x10,
    SAME_SOUTH_EAST = 0x20,
    SAME_NORTH_WEST = 0x40,
    SAME_NORTH_EAST = 0x80,
    SAME_SIDES = 0x0f
};

enum {
    MAXIMUM_BLOCK = 46,
    SCALE_LEVELS = 6,
    FULL_GRID_BITS = 13
};

// Height of the 256 cells between equator and pole at 8 grid bits, in meters: the
// differences of g_latitudeBands / 128.
// GLOBAL: FE 0x20741340
unsigned long g_latitudeBandHeights[257] = {
    156542, 156495, 156353, 156117, 155788, 155365, 154852, 154248, 153556, 152777, 151915, 150970,
    149946, 148846, 147672, 146428, 145116, 143740, 142304, 140811, 139264, 137667, 136024, 134338,
    132612, 130851, 129058, 127236, 125388, 123518, 121630, 119725, 117808, 115880, 113946, 112007,
    110066, 108125, 106187, 104254, 102328, 100411, 98505, 96611, 94731, 92867, 91019, 89189,
    87378, 85588, 83818, 82070, 80345, 78644, 76966, 75313, 73684, 72081, 70503, 68951,
    67425, 65926, 64452, 63005, 61584, 60189, 58820, 57477, 56161, 54870, 53604, 52364,
    51149, 49959, 48793, 47652, 46535, 45441, 44371, 43324, 42299, 41297, 40317, 39358,
    38421, 37505, 36609, 35733, 34877, 34041, 33223, 32425, 31644, 30882, 30137, 29410,
    28699, 28005, 27328, 26666, 26020, 25389, 24773, 24171, 23584, 23010, 22451, 21904,
    21371, 20850, 20342, 19846, 19362, 18889, 18428, 17978, 17539, 17111, 16692, 16284,
    15886, 15497, 15118, 14748, 14387, 14035, 13691, 13356, 13029, 12709, 12398, 12094,
    11798, 11508, 11226, 10951, 10682, 10420, 10164, 9915, 9672, 9434, 9203, 8977,
    8757, 8542, 8332, 8127, 7928, 7733, 7543, 7358, 7177, 7001, 6829, 6661,
    6498, 6338, 6182, 6030, 5882, 5738, 5597, 5459, 5325, 5194, 5067, 4942,
    4821, 4702, 4587, 4474, 4364, 4257, 4152, 4050, 3950, 3853, 3759, 3666,
    3576, 3488, 3402, 3319, 3237, 3158, 3080, 3004, 2930, 2858, 2788, 2719,
    2653, 2587, 2524, 2462, 2401, 2342, 2285, 2228, 2174, 2120, 2068, 2017,
    1968, 1919, 1872, 1826, 1781, 1737, 1695, 1653, 1612, 1573, 1534, 1496,
    1459, 1424, 1389, 1354, 1321, 1289, 1257, 1226, 1196, 1166, 1138, 1110,
    1082, 1056, 1030, 1005, 980, 956, 932, 909, 887, 865, 844, 823,
    803, 783, 764, 745, 727, 709, 691, 674, 658, 642, 626, 610,
    595, 581, 566, 552, 539
};
// First of the 256 latitude cells that takes twice as many columns per texture.
// GLOBAL: FE 0x20741744
short g_scaleLimits[SCALE_LEVELS] = { 54, 84, 112, 144, 160, 0x7fff };

// Seed of the block that is being emitted.
// GLOBAL: FE 0x20740a9a
SurfaceSeed g_blockSeed;
// Cells whose numbers differ in these bits belong to different texture tiles.
// GLOBAL: FE 0x20740aa1
unsigned short g_tileMask;
// GLOBAL: FE 0x20740aa3
unsigned short g_scaleBits;
// GLOBAL: FE 0x20740aa5
unsigned char g_rowVerticalBorders;
// GLOBAL: FE 0x20740aa6
unsigned char g_rowSideBorders;
// GLOBAL: FE 0x20740aa7
unsigned char g_blockCorners;
// GLOBAL: FE 0x20740aa8
unsigned char g_blockBorders;
// GLOBAL: FE 0x20740aa9
unsigned char g_rowWestBorder;
// GLOBAL: FE 0x20740aaa
int g_columnLimit;
// GLOBAL: FE 0x20740aae
int g_rowLimit;
// GLOBAL: FE 0x20740ab2
short g_blockTileRow;
// GLOBAL: FE 0x20740ab4
short g_blockTileColumn;
// GLOBAL: FE 0x20740ab6
int g_blockColumns;
// GLOBAL: FE 0x20740aba
int g_blockRows;
// Retail keeps the first cell of the block in the variables of the seed bounds
// g_seedSouth (0x20740ae2) and g_seedWest (0x20740aea).
static int g_blockRow;
static int g_blockColumn;

// GLOBAL: FE 0x20740a43
SIF48 g_commandLatitude;
// GLOBAL: FE 0x20740a4b
ANGL48 g_commandLongitude;

static void MeasureBlock();
static bool InOtherTileRow(int row);
static void ComputeBlockCorners();
static int MeasureRow(int row, int column, unsigned char* borders);
static unsigned char GetVerticalBorders(int row, int column);
static unsigned char GetEastBorder(int row, int column);
static unsigned char GetWestBorder(int row, int column);
static bool MatchesBlock(int row, int column);
static bool MatchesRowBorders(const GridCell* cell, int row, int column);
static unsigned long ComputeGridScale();

// Selects the rectangle that starts at a cell and marks its cells as emitted. The
// graphics settings limit its size: blended surfaces and the detailed settings use
// 2 by 2 cells or the largest square, low image quality uses the whole grid.
// EBX: cell, ESI: row, EDI: column.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20732755
// FUNCTION: FE 0x20732755
void EmitBlock(GridCell* cell, int row, int column)
{
    const GLOBAL* state = ImportTable.global.state;
    int limit;

    g_blockSeed = cell->seed;
    g_blockRow = row;
    g_blockColumn = column;

    if (g_blockSeed.kind == SURFACE_BLENDED) {
        limit = 2;
    } else if (state->g2d_flags & 0x80) {
        limit = 1;
    } else if ((short)state->image_quality < 2) {
        limit = MAXIMUM_BLOCK;
    } else {
        limit = 1;
        do {
            ++limit;
            g_columnLimit = limit;
            g_rowLimit = limit;
            MeasureBlock();
        } while (g_blockColumns == limit && g_blockRows == limit);
        --limit;
    }
    g_columnLimit = limit;
    g_rowLimit = limit;
    MeasureBlock();
    ComputeBlockCorners();

    row = g_blockRow;
    int rows = g_blockRows;
    do {
        GridCell* p = GetGridCell(row, g_blockColumn);
        unsigned short columns = (unsigned short)g_blockColumns;
        do {
            p->shift = (signed char)SURFACE_EMITTED;
            ++p;
        } while (--columns != 0);
        ++row;
    } while (--rows != 0);
}

// Finds the largest rectangle of equal seeds within the limits. It starts at the
// first cell and stays within one texture tile.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20732828
// FUNCTION: FE 0x20732828
static void MeasureBlock()
{
    const int shift = (g_gridBits - 8) & 0x1f;
    int row = g_blockRow;

    g_blockRows = 1;
    g_blockColumns = MAXIMUM_BLOCK - 1;
    g_blockTileRow = (short)((row + g_gridSouth) >> shift);
    g_blockTileColumn = (short)((g_blockColumn + g_gridWest) >> shift);

    short band = g_blockTileRow;
    if (band < 0)
        band = ~band;
    unsigned mask = 1;
    for (const short* scaleLimit = g_scaleLimits; band >= *scaleLimit; ++scaleLimit)
        mask += mask;
    g_tileMask = (unsigned short)mask;

    unsigned char borders;
    g_rowVerticalBorders = GetVerticalBorders(row, g_blockColumn);
    g_blockBorders = g_rowVerticalBorders;
    int columns = MeasureRow(row, g_blockColumn, &borders);
    g_rowSideBorders = borders;
    g_blockBorders |= borders;
    g_blockColumns = columns;

    while (++row != g_gridRows && !InOtherTileRow(row)) {
        g_rowVerticalBorders = GetVerticalBorders(row, g_blockColumn);
        if (MeasureRow(row, g_blockColumn, &borders) != g_blockColumns ||
            borders != g_rowSideBorders || g_blockRows == g_rowLimit)
            break;
        ++g_blockRows;
        g_blockBorders = g_blockBorders & ~SAME_NORTH | g_rowVerticalBorders & SAME_NORTH;
    }
}

// ESI holds the row, the zero flag the result.
// Retail is hand-written assembly.
// Original: FE.DLL 0x2073291b
// FUNCTION: FE 0x2073291b
static bool InOtherTileRow(int row)
{
    int tile = (row + g_gridSouth) >> ((g_gridBits - 8) & 0x1f);
    return (g_tileMask & (tile ^ g_blockTileRow)) != 0;
}

// Adds the diagonal neighbors to the borders of a blended block. Cells outside the
// grid count as equal.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20732942
// FUNCTION: FE 0x20732942
static void ComputeBlockCorners()
{
    if (g_blockSeed.kind != SURFACE_BLENDED)
        return;

    const int north = g_blockRow + g_blockRows;
    const int south = g_blockRow - 1;
    const int east = g_blockColumn + g_blockColumns;
    const int west = g_blockColumn - 1;
    unsigned char borders = g_blockBorders & SAME_SIDES;

    if (borders & SAME_NORTH && borders & SAME_EAST &&
        (north == g_gridRows || east == g_gridColumns || MatchesBlock(north, east)))
        borders |= SAME_NORTH_EAST;
    if (borders & SAME_NORTH && borders & SAME_WEST &&
        (north == g_gridRows || west < 0 || MatchesBlock(north, west)))
        borders |= SAME_NORTH_WEST;
    if (borders & SAME_SOUTH && borders & SAME_EAST &&
        (south < 0 || east == g_gridColumns || MatchesBlock(south, east)))
        borders |= SAME_SOUTH_EAST;
    if (borders & SAME_SOUTH && borders & SAME_WEST && (south < 0 || west < 0 || MatchesBlock(south, west)))
        borders |= SAME_SOUTH_WEST;
    g_blockCorners = borders;
}

// Counts the cells of a row that can join the block. ESI: row, EDI: column, the
// count is returned in ECX and the west and east borders in AL.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20732a2b
// FUNCTION: FE 0x20732a2b
static int MeasureRow(int row, int column, unsigned char* borders)
{
    const int shift = (g_gridBits - 8) & 0x1f;
    int count = 0;

    g_rowWestBorder = GetWestBorder(row, column);
    for (;;) {
        short tile = (short)((short)(column + g_gridWest) >> shift);
        if (g_tileMask & (tile ^ g_blockTileColumn) || count == g_columnLimit || count == g_blockColumns ||
            column == g_gridColumns || !MatchesBlock(row, column))
            break;
        GridCell* cell = GetGridCell(row, column);
        if (cell->shift == SURFACE_EMITTED || !MatchesRowBorders(cell, row, column))
            break;
        ++count;
        ++column;
    }
    // Without cells retail returns a leftover value, which has no effect.
    *borders = count ? GetEastBorder(row, column - 1) | g_rowWestBorder : 0;
    return count;
}

// ESI: row, EDI: column, the result is returned in CL.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20732aa8
// FUNCTION: FE 0x20732aa8
static unsigned char GetVerticalBorders(int row, int column)
{
    unsigned char borders = 0;

    if (g_blockSeed.kind == SURFACE_BLENDED) {
        if (row > 0 && !InOtherTileRow(row - 1) && MatchesBlock(row - 1, column))
            borders |= SAME_SOUTH;
        if (row + 1 != g_gridRows && !InOtherTileRow(row + 1) && MatchesBlock(row + 1, column))
            borders |= SAME_NORTH;
    }
    return borders;
}

// ESI: row, EDI: column, the result is returned in CL.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20732ae7
// FUNCTION: FE 0x20732ae7
static unsigned char GetEastBorder(int row, int column)
{
    if (g_blockSeed.kind == SURFACE_BLENDED &&
        (column + 1 == g_gridColumns || MatchesBlock(row, column + 1)))
        return SAME_EAST;
    return 0;
}

// ESI: row, EDI: column, the result is returned in CL.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20732b09
// FUNCTION: FE 0x20732b09
static unsigned char GetWestBorder(int row, int column)
{
    if (g_blockSeed.kind == SURFACE_BLENDED && (column - 1 < 0 || MatchesBlock(row, column - 1)))
        return SAME_WEST;
    return 0;
}

// Compares a cell with g_blockSeed except for the flags. ESI: row, EDI: column, the
// carry flag is set if it differs and EBX returns the cell.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20732b25
// FUNCTION: FE 0x20732b25
static bool MatchesBlock(int row, int column)
{
    const SurfaceSeed& seed = GetGridCell(row, column)->seed;

    return seed.texture == g_blockSeed.texture && seed.kind == g_blockSeed.kind &&
        seed.elevation == g_blockSeed.elevation && seed.elevationHigh == g_blockSeed.elevationHigh;
}

// EBX: cell, ESI: row, EDI: column, the carry flag is set if the borders differ.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20732b5b
// FUNCTION: FE 0x20732b5b
static bool MatchesRowBorders(const GridCell* cell, int row, int column)
{
    return cell->seed.kind != SURFACE_BLENDED || GetVerticalBorders(row, column) == g_rowVerticalBorders;
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x20732b7a
// FUNCTION: FE 0x20732b7a
int WriteSurfaceCommand(SurfaceCommand* command)
{
    command->origin = 0x5a;
    command->originSize = 8;
    command->scale = 0x0d;
    command->scaleEnd = 0x40;
    command->surface = 0x76;
    command->surfaceSize = 0x2f;
    command->position = 0x38;
    command->texture = 0x3d;
    command->end = 0x22;
    command->unknown0e = 0;
    command->unknown10 = 0;

    command->gridScale = ComputeGridScale();
    command->textureNumber = g_blockSeed.texture;
    if (g_blockSeed.kind == SURFACE_BLENDED)
        command->textureNumber = g_blockSeed.texture & 0xff | g_blockCorners << 8;
    command->kind = g_blockSeed.kind;
    command->flags = g_blockSeed.flags;

    const unsigned long size = 0x100ul >> ((g_gridBits - g_scaleBits) & 0x1f);
    command->width = size * g_blockColumns;
    command->height = size * g_blockRows;

    const int row = g_gridSouth + g_blockRow;
    const int column = g_gridWest + g_blockColumn;
    const int shift = (FULL_GRID_BITS - g_gridBits) & 0x1f;
    command->row = (unsigned short)(row << shift);
    command->column = (unsigned short)(column << shift);

    // The command is placed at the center of the block.
    CellToLatitude((short)row, g_gridBits, &g_commandLatitude);
    __int64 latitude = (__int64)g_commandLatitude.i << 16 | g_commandLatitude.f;
    CellToLatitude((short)(row + g_blockRows), g_gridBits, &g_commandLatitude);
    latitude += (__int64)g_commandLatitude.i << 16 | g_commandLatitude.f;
    // Retail adds with 48 bits, so that the integer part keeps its sign.
    command->latitudeFraction = (unsigned short)(latitude >> 1);
    command->latitude = (long)(latitude >> 16) >> 1;

    CellToLongitude((unsigned short)column, g_gridBits, &g_commandLongitude);
    const unsigned short west = (unsigned short)(g_commandLongitude.hi >> 16);
    CellToLongitude((unsigned short)(column + g_blockColumns), g_gridBits, &g_commandLongitude);
    const unsigned short width = (unsigned short)((g_commandLongitude.hi >> 16) - west);
    // Retail bug: the half unit of an odd width belongs into longitudeLow. It goes to
    // the fraction and longitudeLow keeps the previous contents of the buffer.
    command->longitudeFraction = width & 1 ? 0x8000 : 0;
    command->longitudeHigh = (unsigned short)(west + width / 2);

    const unsigned short fraction = (unsigned short)(g_blockSeed.elevation << 8);
    const unsigned short elevation =
        (unsigned short)((unsigned char)g_blockSeed.elevationHigh << 8 | g_blockSeed.elevation >> 8);
    command->elevationFraction = fraction;
    command->elevation = elevation;
    command->altitudeFraction = fraction;
    command->altitude = elevation;
    command->altitudeSign = (short)elevation < 0 ? -1 : 0;
    command->unknown40 = 0;
    return sizeof(SurfaceCommand);
}

// Texture scale for the latitude of the block. Also sets g_scaleBits.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20732d78
// FUNCTION: FE 0x20732d78
static unsigned long ComputeGridScale()
{
    int row = g_gridSouth + g_blockRow;
    if (row < 0)
        row = ~(row + g_blockRows - 1);
    const unsigned band = (unsigned)row >> ((g_gridBits - 8) & 0x1f);

    unsigned long scale = 0x1fffc000;
    g_scaleBits = FULL_GRID_BITS;
    for (int i = 0; i < SCALE_LEVELS && (short)band >= g_scaleLimits[i]; ++i) {
        scale >>= 1;
        --g_scaleBits;
    }
    return scale / g_latitudeBandHeights[band];
}
