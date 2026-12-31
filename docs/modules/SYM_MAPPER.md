# SYM_MAPPER map module

SYM_MAPPER.DLL draws the map window: the scenery from above, a grid and the airports. The retail module is
an x86 PE DLL based at `0x20a90000` with module ID 43. Its COFF timestamp is 1998-10-02 22:23:45 UTC.
It exports the 96-byte `ImportTable` (0x20a95000) and the 44-byte `Linkage` (0x20a95060). It has no
resources.

It imports FS6API, GLOBAL, CHAIN, FE, the module 13 (G2D) for lines and polygons, the module 14 (G3D) for
the view matrix, MAIN, MULTIPLAYER, NUMERIC, UTIL and WINDOW.

| Offset | `Linkage` | Purpose |
| --- | --- | --- |
| +0x18 | `PrepareMapView` | Sets the position and the matrix of the view from above |
| +0x1c | `DrawMapView` | Draws the scenery and the layers of the map |
| +0x20 | `GetMapAltitude` | Converts the zoom level to altitudes |
| +0x24 | `InitMap` | Initializes the projection and centers the map on the aircraft |
| +0x28 | `Unused28` | Empty |

| Directory | Language | Contents |
| --- | --- | --- |
| module | C | Entry point, tables, interfaces |
| map | C, assembler | Projection, grid, airports and mouse in C, view of the scenery in assembler |
| facilities | C | Built-in airports and stations, clipping of lines |
| reference | C | [Readable version](#readable-reference) of the assembler. Not part of SYM_MAPPER.DLL |

## Map

- The altitude comes from a table with a knot every 128 zoom units and linear interpolation between them.
- The scale is the height above the ground divided by the shorter side of the window. North is up.
- The height selects the spacing of the grid from a table, from 2 arcseconds to 15 degrees. The grid is
  only drawn from 30 arcseconds to one degree.
- The first click activates the window. A further click centers the map on the clicked point.
- Below a brightness of `0x8000` and with the panel lights on, a square around the eye shades the map.

## Built-in tables

`map_facilities.c` contains 92 airports, 87 radio stations and an outline with 15 points for the airport
"UNIV OF ILLINOIS WILLARD". The map does not use the database of FACILITIES. It draws the airports and the
outline. The stations are only selected. Unknown are a value in each airport (+0x60), the codes for the
type of a station and two words behind the outline.

## Current comparison

The report of 2026-12-31 covers 42 functions: 41 with 100%, 8 of them in assembler. The average is 99.8%.

| Address | Function | Match | Difference |
| --- | --- | --- | --- |
| 0x20a91730 | `DrawMapGrid` | 92% | Order of some instructions, EBX and EBP swapped in one loop |

The result of `DrawMapGrid` depends on the number of declarations in front of it. With two unused headers
it reaches 95.7%. As that is no full match either, the source does not include them.

The build also links the objects without the debug directory into `build/tests/SYM_MAPPER`. In this image
all functions and variables have the retail addresses. `.data` and `.idata` are equal. In the whole
file 209 of 25600 bytes differ, 94 of them in `DrawMapGrid`.

```powershell
.venv/Scripts/python scripts/comparison/compare_bytes.py "original/Combat Flight Simulator/modules/SYM_MAPPER.DLL" build/tests/SYM_MAPPER/SYM_MAPPER.DLL build/reports/SYM_MAPPER.json --symbols-from build/SYM_MAPPER/SYM_MAPPER.DLL --file --differences
```

Evidence for the source structure:

- 0x20a92820 to 0x20a92eff is one assembler object. Its rotation routines pass arguments in CX, BX, DX and
  ESI, a table lies between the functions, and it has the macros for aligned calls that FE and NUMERIC use.
- The data of this object starts on a 16-byte boundary, as the data of most assembler objects in UTIL, FE
  and MAIN does. MASM 6.11 aligns `.data` only to 4 bytes, also with `SEGMENT PARA`. `alignmentGap` fills
  the 12 bytes. The original was probably assembled with another version.
- Nothing refers to the 1024 bytes at 0x20a98210. `g_unusedMapStorage` stands for them.
- `g_cosLatitude` and `g_lineLongitude` are `volatile` in the reconstruction. Nothing else shows that the
  original declared them this way.

The module was compared with retail, but not tried in the simulator.

## Readable reference

[map_view_reference.c](../../src/modules/SYM_MAPPER/reference/map_view_reference.c) describes the assembler
as C. `build.cmd SYM_MAPPER_reference` links it with the compiled part to
`build/SYM_MAPPER_reference/SYM_MAPPER.DLL`.

## Retail defects

The reconstruction keeps them.

- `DrawPanelShade` adds the address of `GLOBAL` to the address of its matrix. It writes to the wrong
  place, which can crash, and passes an uninitialized matrix to G3D.
- `SelectStations` counts the stations by their own latitude, but copies them by the latitude of the
  airport with the same index. The list can contain empty records.
- `SelectGridSpacing` reads in front of its tables at a height of zero.
- `FindLatitudeLine` and `FindLongitudeLine` negate only the integer part for the south and the west.
- `GetMapX` and `GetMapY` lose the borrow of the fraction.
- `DrawMapGrid` does not end if a step of the grid is smaller than one pixel.
- `DrawAirport` uses an uninitialized position in mode 1. No caller uses this mode.
- The clipping truncates the slope of a line before it multiplies, so flat lines become horizontal.
- The zoom table has no entry for 18 bits, and its last six entries are zero.
