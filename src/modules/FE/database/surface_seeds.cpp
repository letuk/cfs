#include "database/surface.h"

#pragma pack(push, 1)
// Entry of the row index of a seed section, 7 bytes.
struct SeedRow {
    unsigned char type;
    short row;
    int offset;
};

// Record with one seed, 10 bytes.
struct SingleSeed {
    unsigned char type;
    unsigned short column;
    SurfaceSeed seed;
};

// Head of a record with seeds for a range of columns, followed by the seeds.
struct SeedRange {
    unsigned char type;
    unsigned short first;
    unsigned short last;
};

// Visible part of a range. It replaces the record in g_record.
struct SeedRun {
    unsigned short first;
    unsigned short last;
    SurfaceSeed seeds[1];
};
#pragma pack(pop)

enum { SEED_SINGLE = 4, SEED_RANGE = 5, SCAN_LIMIT = 15 };

// 1 while a range that crosses both edges of a wrapped grid has its western part
// left to read.
// GLOBAL: FE 0x20740a85
unsigned short g_rangeSplit;
// GLOBAL: FE 0x20740a93
SurfaceSeed g_seed;
// GLOBAL: FE 0x20740ace
int g_seedRow;
// Column of the current seed, -1 for a range.
// GLOBAL: FE 0x20740ad6
int g_seedColumn;
// Grid bounds in cells of the seed level.
// GLOBAL: FE 0x20740ade
int g_seedNorth;
// GLOBAL: FE 0x20740ae2
int g_seedSouth;
// GLOBAL: FE 0x20740ae6
int g_seedEast;
// GLOBAL: FE 0x20740aea
int g_seedWest;

static bool ClipSeedRange(int first, int last);
static void StoreSeed(int mask);
static void StoreCell(GridCell* cell);

// Retail is hand-written assembly.
// Original: FE.DLL 0x207322d2
// FUNCTION: FE 0x207322d2
void BeginSeedScan()
{
    g_objectPosition = -1;
    g_seedNorth = g_gridNorth >> g_seedShift;
    g_seedSouth = g_gridSouth >> g_seedShift;
    g_seedEast = g_gridEast >> g_seedShift;
    g_seedWest = g_gridWest >> g_seedShift;
}

// EAX holds the first column, EDX the last one.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20732313
// FUNCTION: FE 0x20732313
static void SkipSeedRange(int first, int last)
{
    g_objectPosition += (last - first + 1) * sizeof(SurfaceSeed) + sizeof(SeedRange);
}

// Finds the next record with visible seeds. A single seed stays in g_record, of a
// range only the visible part is read. Gives up after 15 records so that the
// caller can continue later. Retail returns the result in the carry and zero flags.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20732327
// FUNCTION: FE 0x20732327
SeedScanResult ReadSeeds()
{
    bool nextRow = g_objectPosition == -1;

    g_scanCount = 0;
    for (;;) {
        while (nextRow) {
            if (!ReadSceneryRecord(&g_scanBandPosition, sizeof(SeedRow)))
                return SEEDS_FINISHED;
            const SeedRow& row = (const SeedRow&)g_record;
            if (row.row >= g_seedSouth && row.row <= g_seedNorth) {
                g_seedRow = row.row;
                g_objectPosition = row.offset + g_sectionOffset;
                nextRow = false;
            } else {
                g_scanBandPosition += sizeof(SeedRow);
            }
        }

        if ((short)++g_scanCount > SCAN_LIMIT)
            return SEEDS_INTERRUPTED;

        switch (ReadSceneryRecord(&g_objectPosition, sizeof(SingleSeed))) {
        case 0:
            g_scanBandPosition += sizeof(SeedRow);
            nextRow = true;
            break;

        case SEED_SINGLE: {
            int column = ((const SingleSeed&)g_record).column;
            g_objectPosition += sizeof(SingleSeed);
            bool visible = g_seedEast >= g_seedWest ? column <= g_seedEast && column >= g_seedWest
                                                    : column <= g_seedEast || column >= g_seedWest;
            if (visible) {
                g_seedColumn = column;
                return SEEDS_FOUND;
            }
            break;
        }

        case SEED_RANGE: {
            int first = ((const SeedRange&)g_record).first;
            int last = ((const SeedRange&)g_record).last;
            if (!ClipSeedRange(first, last)) {
                SkipSeedRange(first, last);
                break;
            }
            SeedRun& run = (SeedRun&)g_record;
            int count = run.last - run.first + 1;
            g_recordOffset = g_objectPosition + sizeof(SeedRange) + (run.first - first) * sizeof(SurfaceSeed);
            ImportTable.api.link->file_position_set_abort(g_databaseFile, g_recordOffset, POSITION_BEGINNING);
            ImportTable.api.link->file_read_abort(g_databaseFile, run.seeds, count * sizeof(SurfaceSeed),
                &g_bytesRead);
            if (g_rangeSplit != 1)
                SkipSeedRange(first, last);
            g_seedColumn = -1;
            return SEEDS_FOUND;
        }

        default:
            return SEEDS_FINISHED;
        }
    }
}

// Limits a range to the grid and stores the result as the head of a SeedRun. A
// range that covers both edges of a grid across the date line is read twice, the
// eastern part first. EAX, EDX: range, EBX, ECX: west and east edge. Carry is set
// if nothing is visible.
// Retail is hand-written assembly.
// Original: FE.DLL 0x207324d7
// FUNCTION: FE 0x207324d7
static bool ClipSeedRange(int first, int last)
{
    const int west = g_seedWest;
    const int east = g_seedEast;

    if (east < west) {
        bool western = true;
        if (g_rangeSplit == 1) {
            g_rangeSplit = 0;
        } else if (first <= east) {
            if (last >= west)
                g_rangeSplit = 1;
            western = false;
        } else if (last < west) {
            return false;
        }
        if (western) {
            if (first < west)
                first = west;
        } else if (last > east) {
            last = east;
        }
    } else {
        if (first > east || last < west)
            return false;
        if (first < west)
            first = west;
        if (last > east)
            last = east;
    }

    SeedRun& run = (SeedRun&)g_record;
    run.first = (unsigned short)first;
    run.last = (unsigned short)last;
    return true;
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x2073253b
// FUNCTION: FE 0x2073253b
void StoreSeeds()
{
    const int mask = (1 << (g_seedShift & 0x1f)) - 1;

    if ((short)g_seedColumn != -1) {
        g_seed = ((const SingleSeed&)g_record).seed;
        StoreSeed(mask);
        return;
    }

    const SeedRun& run = (const SeedRun&)g_record;
    const SurfaceSeed* seed = run.seeds;
    g_seedColumn = run.first;
    int remaining = run.last - run.first;
    do {
        g_seed = *seed++;
        StoreSeed(mask);
        ++g_seedColumn;
    } while (--remaining >= 0);
}

// Stores g_seed in all grid cells that it covers. ESI holds the mask of the cell
// numbers within one seed.
// Retail is hand-written assembly.
// Original: FE.DLL 0x207325cf
// FUNCTION: FE 0x207325cf
static void StoreSeed(int mask)
{
    unsigned east = g_gridEast;
    unsigned column = g_seedColumn << g_seedShift;

    if (east <= (unsigned)g_gridWest) {
        unsigned turn = 1 << g_gridBits;
        east += turn;
        if (column <= turn / 2)
            column += turn;
    }

    unsigned firstColumn = column > (unsigned)g_gridWest ? column : g_gridWest;
    unsigned lastColumn = column + mask < east ? column + mask : east;
    int south = g_seedRow << g_seedShift;
    int firstRow = south > g_gridSouth ? south : g_gridSouth;
    int lastRow = south + mask < g_gridNorth ? south + mask : g_gridNorth;

    firstRow -= g_gridSouth;
    lastRow -= g_gridSouth;
    firstColumn -= g_gridWest;
    lastColumn -= g_gridWest;

    int row = firstRow;
    do {
        int cell = firstColumn;
        do {
            StoreCell(GetGridCell(row, cell));
        } while (++cell <= (int)lastColumn);
    } while (++row <= lastRow);
}

enum {
    SEED_PRIORITY = 0x80, // Beats all seeds without priority, the low bits order them
    SEED_PRIORITY_MASK = 0x8f,
    CELL_CURRENT_AREA = 0x40, // Written by the area that is being read
    CELL_WRITTEN = 0x20
};

// Stores g_seed in a cell unless the present seed takes precedence: one of an
// earlier area, a higher priority, a finer level or a higher elevation. EBX holds
// the cell.
// Retail is hand-written assembly.
// Original: FE.DLL 0x2073269d
// FUNCTION: FE 0x2073269d
static void StoreCell(GridCell* cell)
{
    if (g_areaIndex != g_drawnArea) {
        g_drawnArea = g_areaIndex;
        GridCell* p = g_grid + g_gridColumns * g_gridRows;
        do {
            --p;
            p->seed.flags &= ~CELL_CURRENT_AREA;
        } while (p != g_grid);
    }

    unsigned char priority = g_seed.flags & SEED_PRIORITY_MASK;
    unsigned char present = cell->seed.flags;
    if (present & CELL_WRITTEN && !(present & CELL_CURRENT_AREA))
        return;
    present &= SEED_PRIORITY_MASK;

    if (priority >= SEED_PRIORITY) {
        if (present >= SEED_PRIORITY && priority < present)
            return;
    } else {
        if (present >= SEED_PRIORITY)
            return;
        if (cell->shift < (signed char)g_seedShift)
            return;
        if (cell->shift == (signed char)g_seedShift) {
            // The difference wraps at 24 bits.
            unsigned difference = ((unsigned char)cell->seed.elevationHigh << 16 | cell->seed.elevation) -
                ((unsigned char)g_seed.elevationHigh << 16 | g_seed.elevation);
            if (!(difference & 0x800000))
                return;
        }
    }

    cell->seed = g_seed;
    cell->shift = (signed char)g_seedShift;
    cell->seed.flags |= CELL_CURRENT_AREA | CELL_WRITTEN;
}
