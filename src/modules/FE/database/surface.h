#ifndef FE_SURFACE_H
#define FE_SURFACE_H

#include "database/database.h"

// Ground texture grid. The scenery files hold "seeds": texture numbers for the
// cells of latitude and longitude grids with 256 to 32768 cells per turn. A scan
// collects them for the cells in the far scan bounds, where a finer level replaces
// a coarser one, and then emits the grid as rectangular surface commands.

#pragma pack(push, 1)

struct SurfaceSeed {
    unsigned short texture;
    unsigned char kind; // SURFACE_BLENDED: texture holds border flags in the high byte
    unsigned char flags;
    unsigned short elevation; // 24-bit fixed point, 1/256 meters
    signed char elevationHigh;
};
typedef char CheckSurfaceSeed[sizeof(SurfaceSeed) == 7 ? 1 : -1];

struct GridCell {
    SurfaceSeed seed;
    signed char shift; // Grid bits minus level of the seed, SURFACE_EMITTED after output
};
typedef char CheckGridCell[sizeof(GridCell) == 8 ? 1 : -1];

// Command that draws a rectangle of ground cells. ReadScenery returns it.
struct SurfaceCommand {
    unsigned short origin; // +0x00, opcode 0x5a
    unsigned short originSize;
    unsigned short scale; // +0x04, opcode 0x0d
    unsigned short scaleEnd;
    unsigned short surface; // +0x08, opcode 0x76
    unsigned short surfaceSize;
    unsigned short position; // +0x0c, opcode 0x38
    unsigned short unknown0e;
    unsigned short unknown10;
    unsigned short unknown12; // Not written
    unsigned long gridScale; // +0x14
    unsigned short latitudeFraction; // +0x18
    long latitude;
    unsigned short longitudeFraction; // +0x1e
    unsigned short longitudeLow; // +0x20, not written
    unsigned short longitudeHigh;
    unsigned short altitudeFraction; // +0x24
    unsigned short altitude;
    short altitudeSign;
    unsigned short texture; // +0x2a, opcode 0x3d
    unsigned short textureNumber;
    unsigned char kind;
    unsigned char flags;
    unsigned long width; // +0x30
    unsigned long height;
    unsigned short elevationFraction; // +0x38
    unsigned short elevation;
    unsigned short row; // +0x3c, cell number at 13 grid bits
    unsigned short column;
    unsigned short unknown40;
    unsigned short end; // +0x42, opcode 0x22
};
typedef char CheckSurfaceCommand[offsetof(SurfaceCommand, latitude) == 0x1a &&
    offsetof(SurfaceCommand, texture) == 0x2a && offsetof(SurfaceCommand, width) == 0x30 &&
    offsetof(SurfaceCommand, end) == 0x42 && sizeof(SurfaceCommand) == 0x44 ? 1 : -1];

#pragma pack(pop)

enum {
    SURFACE_BLENDED = 0x22,
    SURFACE_EMITTED = -128
};

enum SeedScanResult {
    SEEDS_FINISHED,
    SEEDS_INTERRUPTED,
    SEEDS_FOUND
};

void ComputeGridBounds(); // 0x2073205b
void BeginScan(); // 0x20731f8d
GridCell* GetGridCell(int row, int column); // 0x20732f88, ESI row, EDI column

void BeginSeedScan(); // 0x207322d2, for the level in g_seedShift
SeedScanResult ReadSeeds(); // 0x20732327
void StoreSeeds(); // 0x2073253b

void EmitBlock(GridCell* cell, int row, int column); // 0x20732755
int WriteSurfaceCommand(SurfaceCommand* command); // 0x20732b7a, size of the command

extern int g_gridNorth;
extern int g_gridSouth;
extern int g_gridEast;
extern int g_gridWest;
extern unsigned g_drawnArea;

#endif
