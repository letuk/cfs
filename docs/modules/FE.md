# FE scenery database and library module

FE.DLL reads the scenery database: the world file (*.VIS), the BGL files of its
areas, the surface grid and the searches for stations and facilities. It also
owns the performance boosters, the texture files and the dialogs of the scenery
library. The retail module is an x86 PE DLL based at `0x20730000` with module ID
18. Its COFF timestamp is 1998-10-02 22:23:44 UTC. It exports the 72-byte
`ImportTable` (0x20740000) and the 176-byte `Linkage` (0x20740048).

| Directory | Contents |
| --- | --- |
| module | Entry point, tables, startup, services of other modules |
| database | World areas, scenery files, BGL records, surface grid and bounds |
| facilities | NDB, VOR and COM searches, magnetic variation, exclusions, library objects |
| boosters | Booster list and the timer that starts and stops them |
| textures | Texture files and the decompression of headerless textures |
| library | Scenery library dialogs, reading and writing of world files, path helpers |
| index | Names and facility records stored in BGL files |

## Current comparison

The report of 2026-12-29 covers all 277 known entries. Four of them are import
jumps, the others are functions.

| Kind | Entries | reccmp 100% |
| --- | ---: | ---: |
| Compiled by VC5 | 160 | 153 |
| Hand-written assembler | 113 | 1 |
| Import jumps | 4 | not scored |

The overall accuracy is 65.19%. The compiled part reaches 99.59%, the assembler
part 16.47%. VC5 cannot reproduce the register use of the assembler functions
(0x20731020 to 0x20736b20). Their sources describe the same behavior in readable
C++. They were written from the disassembly, but **no emulator comparison with
retail has been made yet**. Until then their equivalence is unproven.

A manual review against the disassembly found these remaining differences:

- `StopBooster` clears the started flag in two steps, retail with one atomic `xchg`.
- `NextComArea` writes to the caller's buffer where retail uses a leftover register
  and shifts the registers of its caller.
- `BoundsOverlap` returns the comparison, retail a leftover value in EAX.
- `GetStationSignal`, `GetObjectDistance` and `SetSearchBounds` keep intermediate
  values in locals, retail in shared scratch variables. The block routines of the
  surface grid use separate variables instead of `g_seedSouth` and `g_seedWest`.
- The direction to a localizer rounds ties up, retail to the nearest even number.

## Build

The module links with `/opt:ref` like MAIN. `StopBoosters` (0x20736434) has no
caller in retail and is requested with `/include`.

The assembler objects call the critical section functions through the import
jumps at 0x2073e3c0 to 0x2073e3d2, the compiled objects through the import table.
`module/assembler.h` selects the first form for the reconstructed assembler
units. The linker then creates the four jumps, in another order than retail.

Retail returns no value at the end of some non-void functions, which only the C
compiler accepts. The compiled units are C, the reconstructed assembler is C++
except for the startup and the texture decompression.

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
| BoosterCachePathField | `0x20738f00` | 90.00% | Matches as an object, differs only in the report |
| BoosterSourcePathField | `0x20738f50` | 90.00% | Matches as an object, differs only in the report |
| AreaPathExists | `0x2073c1c0` | 98.80% | One zero store uses a register |
| ReadFacilityNameIndex | `0x2073ca60` | 94.76% | Load order and one operand order |
| ReadFacilityRecords | `0x2073cd20` | 92.83% | Operand order in address calculations |
