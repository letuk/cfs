# FE scenery database and library module

FE.DLL reads the scenery database: the world file (*.VIS), the BGL files of its
areas, the surface grid and the searches for stations and facilities. It also
owns the performance boosters, the texture files and the dialogs of the scenery
library. The retail module is an x86 PE DLL based at `0x20730000` with module ID
18. Its COFF timestamp is 1998-10-02 22:23:44 UTC. It exports the 72-byte
`ImportTable` (0x20740000) and the 176-byte `Linkage` (0x20740048).

The module consists of assembler and C. Both are required parts of the build:

| Directory | Language | Contents |
| --- | --- | --- |
| module | C, assembler | Entry point, tables, startup, common assembler includes |
| database | Assembler | World areas, scenery files, BGL records, surface grid and bounds |
| facilities | Assembler | NDB, VOR and COM searches, magnetic variation, exclusions, library objects |
| boosters | Assembler | Booster list and the timer that starts and stops them |
| textures | C, assembler | Texture files (C), decompression of headerless textures (assembler) |
| library | C | Scenery library dialogs, reading and writing of world files, path helpers |
| index | C | Names and facility records stored in BGL files |
| resources | RC | Resource script |
| reference | C++, C | [Readable version](#readable-reference) of the assembler. Not part of FE.DLL |

## Current comparison

The report of 2026-12-29 covers all 277 known entries. Four of them are import
jumps, the others are functions.

| Kind | Entries | reccmp 100% |
| --- | ---: | ---: |
| Compiled by VC5 | 160 | 155 |
| Assembled by MASM | 113 | 113 |
| Import jumps | 4 | not scored |

The overall accuracy is 99.84%. The code and the initialized data of the three
assembler objects are identical to retail apart from the addresses.

## Assembler part

The code from 0x20731020 to 0x20736b12 was assembler in the original. The evidence:

- Procedures return results in flags or in registers that the caller of a compiled
  function cannot rely on. Callers and callees agree on this across the whole part.
- `IsPointExcluded` and four other procedures jump into or enter other procedures.
- Every call of another module uses the same sequence to align the stack. It writes
  below ESP and is not a known VC5 output.
- Prologues have the form that MASM generates for `PROC USES` and `LOCAL`.
- The variables are packed without alignment.

Alignment and padding show three objects:

| Source in src/modules/FE | Code | Contents |
| --- | --- | --- |
| database/scenery_database.asm | 0x20731020 | Startup, database, grid, searches. Includes the `.inc` files of module, database and facilities |
| boosters/booster_cache.asm | 0x20736070 | Boosters |
| textures/texture_strings.asm | 0x20736820 | Texture decompression |

`module/common.inc` is the common head, `module/macros.inc` has the call macros, which it
shares with NUMERIC and UTIL through `include/fs6/module_calls.inc`,
`module/services.inc` the callback tables and `database/structures.inc` the shared
structures. The three `*_definitions.inc` files hold records and constants of the
subsystems. File names, the split into includes, macros, labels and comments are
reconstructions.

MASM 6.11 reproduces all encodings. MASM 8.00 differs in three `cmp` instructions
between byte registers. This suggests an original assembler older than 8.00. It was
probably not 6.11 itself: that version aligns its sections to 4 bytes, retail aligns
these objects to 16. Therefore the variables start 8 bytes earlier than in retail.

reccmp reads annotations from C and C++ only. `assembler_symbols.py` converts those of
the assembler sources to `build/FE/assembler.csv` before each report. The sources are
assembled with `/Zd`, because MASM 6.11 writes wrong procedure sizes with `/Zi`.

### Readable reference

The directory reference contains a C++ version of the assembler procedures, with the
same subdirectories. It documents the behavior and does not belong to the rebuilt
FE.DLL. `build.cmd FE_reference` links it with the compiled part to
`build/FE_reference/FE.DLL`, so that it stays complete and buildable.

An x86 emulator ran both versions with random world files, positions and buffers and
compared results, output buffers and shared variables. After two corrections, 90 runs
gave no difference. They executed about 89% of the retail instructions of this part.
Not covered are the texture decompression, `IsObjectExcluded` and the loader of object
exclusions, parts of `LimitVorRange` and the small buffer path of `NextComArea`.

Known differences of the reference:

- `StopBooster` clears the started flag in two steps, retail with one atomic `xchg`.
- `NextComArea` writes to the caller's buffer where retail uses a leftover register
  and shifts the registers of its caller.
- `BoundsOverlap` returns the comparison, retail only sets the carry flag.
- `GetStationSignal`, `GetObjectDistance` and `SetSearchBounds` keep intermediate
  values in locals, retail in shared scratch variables. The block routines of the
  surface grid use separate variables instead of `g_seedSouth` and `g_seedWest`.
- The direction to a localizer rounds ties up, retail to the nearest even number.

## Build

The module links with `/opt:ref` like MAIN.

The assembler objects call the critical section functions through the import
jumps at 0x2073e3c0 to 0x2073e3d2, the compiled objects through the import table.
The linker creates the four jumps in another order than retail. In the reference
`reference/module/import_thunks.h` selects the same form.

Retail returns no value at the end of some non-void functions, which only the C
compiler accepts. The compiled units are C.

## Formats

- A world file starts with eight 16-bit words: file size, an unknown word and the
  offsets of title, description, world sets, areas, boosters and a string list.
  Sixteen reserved bytes follow. Lists end with a byte other than 1.
- The description always takes 256 bytes.
- In area paths `=:` stands for the drive and `\=\` for the directory of the
  simulator. World files omit the SCENERY directory and the extension.
- Textures of older versions have no header: 256 x 256 pixels, either raw or
  compressed with 9-bit pair codes and run lengths.
- Bitmaps with 256 colors can contain smaller levels of detail. The reader detects
  them by the file size, 4/3 of the image plus the headers.
- The latitude tables form a Mercator-like grid.
- The VOR range limits are the FAA standard service volumes.
- UTIL.DLL +0xdc returns angles in radians, +0xe8 distances in nautical miles.

## Retail defects

The source keeps these defects. Comments at the functions give the details.

Database and searches:

- Exclusion records of type 4 are written without the address of the list. The
  list is allocated only if its pointer is negative.
- The surface command stores the odd half unit of the longitude at +0x1e instead
  of +0x20.
- `BoundsOverlap` returns its result only in the carry flag.
- The default scenery area does not increase the area count, so `AddSceneryFile`
  rejects it.
- The station search divides by zero for stations closer than 256 m.
- `NextComArea` does not pass the buffer if it is too small.
- The comparison of library ids tests only the upper 32 bits of the difference.
- `HandleBoosterTimer` makes 65,536 passes for an empty list.

Facility index:

- `ReadLinkedFacility` allocates a list but never fills it.
- `ReadFacilityRecord` allocates eight bytes too few.
- `SearchFacilityRecord` advances the position of children by the size of the next
  record. Positions are wrong from the second child on.
- `FindFacilitiesNear` multiplies the width by the cosine of the latitude
  instead of dividing by it.
- `ReadFacilityGroup` always returns zero.

Library:

- `IsDuplicateAreaPath` compares nothing if the row to skip is the first one.
- `AddArea` writes the limit of the path into the title control.
- `LoadAreaRows` allocates 257 bytes for a path control with a limit of 260.
- `NextSearchDirectory` splits the next entry before it checks the end of the list.
- `FreeWorldFileData` always returns -1.
- Both booster validators mark a duplicate source path without rejecting it.

## Known mismatches

| Function | Entry | reccmp | Remaining difference |
| --- | --- | ---: | --- |
| FreeWorldList | `0x20736f50` | 85.71% | Initial loads and register allocation |
| FreeAreaRows | `0x20737bd0` | 82.93% | Initial loads and register allocation |
| AreaPathExists | `0x2073c1c0` | 98.80% | One zero store uses a register |
| ReadFacilityNameIndex | `0x2073ca60` | 94.76% | Load order and one operand order |
| ReadFacilityRecords | `0x2073cd20` | 92.83% | Operand order in address calculations |
