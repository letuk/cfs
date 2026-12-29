; Records and constants of the ground grid, bounds and distances.

; The latitude of a packed point counts pairs of meters.
Coordinate24 STRUCT
    lowPart DW ?
    highByte DB ?
Coordinate24 ENDS

MapPoint24 STRUCT
    latitude Coordinate24 <>
    longitude Coordinate24 <>
MapPoint24 ENDS

MapBounds24 STRUCT
    north Coordinate24 <>
    south Coordinate24 <>
    east Coordinate24 <>
    west Coordinate24 <>
MapBounds24 ENDS

LONGITUDE_MASK EQU 0FFFFFF00h

BAND_BITS EQU 8
BAND_FRACTION_BITS EQU 7

LONGITUDE_BITS EQU 16

; The distance calculation uses the four bytes following the station.
StationScratch STRUCT
    station StationPosition <>
    east DD ?
StationScratch ENDS

MAX_SIGNAL EQU 7FFFh

; The scan reuses its row offset and adjacent scratch space for the center.
ScanCenter STRUCT
    bandPosition DD ?
    latitude SIF48 <>
    longitude ANGL48 <>
ScanCenter ENDS

ScanObject STRUCT
    recordType DB ?
    position MapPoint <>
    distance DB ?
    farDistance DB ?
ScanObject ENDS

; Only the slots used for object distances are named.
DistanceWork STRUCT
    unknown00 DD ?
    north DD ?
    unknown08 DD ?
    east DD ?
    unknown10 DD ?
    northSquare DQ ?
    unknown1c DQ ?
    eastSquare DQ ?
DistanceWork ENDS

METERS_PER_KM EQU 1000
FINE_DISTANCE_LIMIT EQU 100
COARSE_STEP_KM EQU 10
MAX_COARSE_STEPS EQU 255 - FINE_DISTANCE_LIMIT

MAXIMUM_CELLS EQU 45 * 45
GRID_BYTES EQU MAXIMUM_CELLS * SIZEOF GridCell
REDUCED_RADIUS EQU 21
FULL_GRID_BITS EQU 13
TROPICAL_HALF_WIDTH EQU 2616
DEFAULT_TEXTURE EQU 9
DEFAULT_KIND EQU 11h
DEFAULT_SHIFT EQU 8

; Seed section row index and the two forms of seed record.
SeedRow STRUCT
    recordType DB ?
    row DW ?
    sectionOffset DD ?
SeedRow ENDS

SingleSeed STRUCT
    recordType DB ?
    column DW ?
    seed SurfaceSeed <>
SingleSeed ENDS

SeedRange STRUCT
    recordType DB ?
    first DW ?
    last DW ?
SeedRange ENDS

; The visible part of a range replaces the original record in g_record.
SeedRun STRUCT
    first DW ?
    last DW ?
    seeds SurfaceSeed <>
SeedRun ENDS

SEED_SINGLE EQU 4
SEED_RANGE EQU 5
NO_SEED_ROW EQU -1
SEED_RUN_COLUMN EQU -1
SEED_PRIORITY EQU 80h
SEED_PRIORITY_MASK EQU 8Fh
CELL_CURRENT_AREA EQU 40h
CELL_WRITTEN EQU 20h

SURFACE_BLENDED EQU 22h
G2D_SINGLE_CELL EQU 80h
SQUARE_QUALITY EQU 2
MAXIMUM_BLOCK EQU 46
SCALE_LEVELS EQU 6

; Bits for neighboring cells with the same seed.
SAME_WEST EQU 01h
SAME_EAST EQU 02h
SAME_SOUTH EQU 04h
SAME_NORTH EQU 08h
SAME_SOUTH_WEST EQU 10h
SAME_SOUTH_EAST EQU 20h
SAME_NORTH_WEST EQU 40h
SAME_NORTH_EAST EQU 80h
SAME_SIDES EQU 0Fh

SurfaceCommand STRUCT
    origin DW ?
    originSize DW ?
    scale DW ?
    scaleEnd DW ?
    surface DW ?
    surfaceSize DW ?
    position DW ?
    unknown0e DW ?
    unknown10 DW ?
    unknown12 DW ? ; left untouched
    gridScale DD ?
    latitudeFraction DW ?
    latitude DD ?
    longitudeFraction DW ?
    longitudeLow DW ? ; left untouched
    longitudeHigh DW ?
    altitudeFraction DW ?
    altitude DW ?
    altitudeSign DW ?
    texture DW ?
    textureNumber DW ?
    kind DB ?
    flags DB ?
    blockWidth DD ?
    height DD ?
    elevationFraction DW ?
    elevation DW ?
    row DW ?
    column DW ?
    unknown40 DW ?
    endOpcode DW ?
SurfaceCommand ENDS
.ERRNZ SIZEOF SurfaceCommand - 44h

ORIGIN_OPCODE EQU 5Ah
SCALE_OPCODE EQU 0Dh
SCALE_END_OPCODE EQU 40h
SURFACE_OPCODE EQU 76h
POSITION_OPCODE EQU 38h
TEXTURE_OPCODE EQU 3Dh
END_OPCODE EQU 22h
ORIGIN_SIZE EQU 8
SURFACE_SIZE EQU 47
TEXTURE_SIZE EQU 256
FULL_GRID_SCALE EQU 1FFFC000h

; The three object groups share the same size fields.
RangedSize STRUCT
    farDistance DB ?
    size16 DW ?
RangedSize ENDS

ObjectRecord STRUCT
    recordType DB ?
    position MapPoint <>
    distance DB ?
    UNION
        size8 DB ?
        size16 DW ?
        size32 DD ?
        ranged RangedSize <>
    ENDS
ObjectRecord ENDS

OBJECT_SIZE16 EQU 5
OBJECT_SIZE32 EQU 6
OBJECT_RANGED EQU 13
OBJECT_LONG EQU 14

; Views of fixed-width values for the word and doubleword operations below.
WordPair STRUCT
    lowPart DW ?
    highPart DW ?
WordPair ENDS

DwordPair STRUCT
    lowPart DD ?
    highPart DD ?
DwordPair ENDS

VECTOR_SHIFT EQU 8

WEST_PENDING EQU 1
