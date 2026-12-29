#include "module/assembler.h"
#include "database/surface.h"

enum { MAXIMUM_CELLS = 45 * 45, REDUCED_RADIUS = 21 };

// Area of the last seed that was stored in the grid.
// GLOBAL: FE 0x20740944
unsigned g_drawnArea;
// 0 if the scan bounds had to be reduced to the size of the grid. Not read.
// GLOBAL: FE 0x20740a81
unsigned short g_gridComplete;
// GLOBAL: FE 0x20740a87
long g_gridCenterLatitude;
// GLOBAL: FE 0x20740a8b
unsigned long g_gridCenterLongitude;
// GLOBAL: FE 0x20740a8f
int g_columnsPerTurn;
// GLOBAL: FE 0x20740abe
int g_gridNorth;
// GLOBAL: FE 0x20740ac2
int g_gridSouth;
// GLOBAL: FE 0x20740ac6
int g_gridEast;
// GLOBAL: FE 0x20740aca
int g_gridWest;

// Retail is hand-written assembly.
// Original: FE.DLL 0x20731f20
// FUNCTION: FE 0x20731f20
void SetGridDetail(unsigned short bits)
{
    EnterCriticalSection(&g_databaseLock);
    g_scanState = 0;
    g_gridBits = bits;
    ComputeGridBounds();
    LeaveCriticalSection(&g_databaseLock);
}

// Fills the grid with the default ground, texture 0 around the equator and 9
// elsewhere, unless GLOBAL::fe_mode disables the ground.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20731f8d
// FUNCTION: FE 0x20731f8d
void BeginScan()
{
    BeginSearch();
    g_scanInterrupted = 0;
    if (!(ImportTable.global.state->fe_mode & 8)) {
        ComputeGridBounds();
        if (!g_grid)
            ImportTable.api.link->memory_alloc(1, MAXIMUM_CELLS * sizeof(GridCell), (void**)&g_grid, 1);

        GridCell* cell = g_grid;
        int row = g_gridSouth;
        for (int rows = g_gridRows; rows != 0; --rows, ++row) {
            unsigned latitude = row << ((13 - g_gridBits) & 0x1f);
            for (int columns = g_gridColumns; columns != 0; --columns, ++cell) {
                cell->seed.texture = latitude + 0xa38 < 0x1470 ? 0 : 9;
                cell->seed.kind = 0x11;
                cell->seed.flags = 0;
                cell->seed.elevation = 0;
                cell->seed.elevationHigh = 0;
                cell->shift = 8;
            }
        }
    }
    g_drawnArea = 0;
}

// Converts the far scan bounds to cells, rounded outward to even cells. A range
// that does not fit into the grid is replaced by the cells around its center.
// Retail is hand-written assembly.
// Original: FE.DLL 0x2073205b
// FUNCTION: FE 0x2073205b
void ComputeGridBounds()
{
    BOUNDBOX* bounds = &ImportTable.global.state->far_scan_bound;

    g_gridNorth = LatitudeToCell(&bounds->N, g_gridBits);
    g_gridSouth = LatitudeToCell(&bounds->S, g_gridBits);
    g_gridEast = LongitudeToCell(&bounds->E, g_gridBits);
    g_gridWest = LongitudeToCell(&bounds->W, g_gridBits);
    g_gridComplete = 0;
    g_columnsPerTurn = 1 << (g_gridBits & 0x1f);

    for (;;) {
        g_gridSouth &= ~1;
        g_gridWest &= ~1;
        g_gridNorth |= 1;
        g_gridEast |= 1;
        int columns = g_gridEast - g_gridWest;
        if (columns < 0)
            columns += g_columnsPerTurn;
        g_gridColumns = columns + 1;
        g_gridRows = g_gridNorth - g_gridSouth + 1;
        if ((unsigned __int64)(unsigned)g_gridColumns * (unsigned)g_gridRows < MAXIMUM_CELLS)
            break;

        g_gridComplete = 1;
        g_gridCenterLatitude = (bounds->N + bounds->S) >> 1;
        g_gridCenterLongitude = ((bounds->E - bounds->W) >> 1) + bounds->W;
        g_gridNorth = LatitudeToCell(&g_gridCenterLatitude, g_gridBits) + REDUCED_RADIUS;
        g_gridSouth = g_gridNorth - 2 * REDUCED_RADIUS;
        int east = LongitudeToCell(&g_gridCenterLongitude, g_gridBits) + REDUCED_RADIUS;
        g_gridEast = (unsigned)east >= (unsigned)g_columnsPerTurn ? east - g_columnsPerTurn : east;
        g_gridWest = east - 2 * REDUCED_RADIUS;
        if (g_gridWest < 0)
            g_gridWest += g_columnsPerTurn;
    }
    --g_gridComplete;
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x20732f88
// FUNCTION: FE 0x20732f88
GridCell* GetGridCell(int row, int column)
{
    return &g_grid[g_gridColumns * row + column];
}
