# MAIN command and dialog module

MAIN.DLL handles the menu commands and most settings dialogs. It also owns
the simulator clock, the weather and cloud code, the pilot logbook and the
navigation radios. The retail module is an x86 PE DLL based at `0x20930000`
with module ID 3. Its COFF timestamp is 1998-10-02 22:23:45 UTC, twenty
minutes after COMBATFS.EXE. It exports the 216-byte `ImportTable`
(0x2094b000) and the 216-byte `Linkage` (0x2094b0d8).

| Directory | Contents |
| --- | --- |
| module | Entry point, tables, startup, frame timing, application dialogs |
| commands | Command dispatch, main menu and menu state |
| aircraft, display, numeric, preferences | Settings dialogs and their field tables |
| checklist | Checklist window, ATC menu and text substitution |
| clock | Clock dialog, date conversion and saved clock variables |
| environment | Sky, clouds, daylight and the EFIS path display |
| logbook | Logbook file, dialogs and flight time records |
| navigation | Station search, NAV, DME, ADF and marker receivers |
| simulation | Flight start, clamp and main loop |
| view | Axis indicator |
| weather | Weather dialogs, layer lists and validation |

## Current comparison

The report of 2026-12-28 covers all 348 known functions. The only other entry
is the import jump to `_ftol` at 0x209490d0.

| Kind | Functions | reccmp 100% |
| --- | ---: | ---: |
| Compiled by VC5 | 227 | 217 |
| Hand-written assembler | 121 | 1 |

The overall accuracy is 70.78%. This figure says little about the module,
because VC5 cannot reproduce the register use of the assembler functions.
They have another goal, see [assembler functions](#assembler-functions).

## C and C++ units

Retail mixes both languages. The file extensions follow this evidence:

| Evidence | Units |
| --- | --- |
| `UpdateViewPreviews` (0x20940530) and `UpdateSpotViewPreview` (0x20943550) end without a return value, which VC5 rejects in C++ (C2202) | display, numeric: C |
| VC5 loads narrow static variables with a DWORD access only in C | clock: C |
| `UpdateFlightClamp` (0x2093bf70) and `HandleLogbookDialog` (0x2093def0) match better as C++ | simulation, logbook: C++ |

The remaining units showed no difference or only weak evidence. The weather
unit stays C without proof. The assembler parts in environment and navigation
are C++ by choice.

## Services of other modules

`module/services.h` names the slots of the other modules' `Linkage` tables
that MAIN calls. The names are reconstructions based on the retail target
functions. Each member lists the retail target address. Slots without
a recovered purpose remain `unknown`. `module/events.h` lists the event
chains of CHAIN.DLL and the notifications posted on chain 20.

`SelectAircraft` (0x20931160, `Linkage` +0xac) is exported but has no caller
in the module. The menu opens the aircraft dialog of AI_PLAYR.DLL instead.
The ACONTAIN.DLL function behind slot +0x48 (0x20602450) takes other
arguments and returns 0 for this call. The dialog looks like a leftover from
an earlier Flight Simulator version.

## Assembler functions

These functions keep the simulator state in EDI, use 16-bit registers and
wrap external calls in a stack alignment sequence. The sources describe the
same behavior in C or C++. Private register arguments become ordinary
parameters and are described at the definition.

The scores cannot show whether such a function is correct. Unicorn runs of
the retail and the rebuilt DLL compared the shared state, all module
variables, the external calls with their arguments and the written buffers.
UTIL.DLL and FE.DLL ran as original code. Other modules were stubs.

| Area | Comparison |
| --- | --- |
| environment | All entries equal in 200 to 1,500 random states each. Of 3,517 retail instructions 98.0% ran in the main pass. Separate passes covered the gaps. The unreferenced cumulus transfer routines from 0x20938cfc ran in 3,000 states |
| Leftover registers in the cloud code | 1,500 states each for the three ways into the wisp test and 120 failed texture writes, no difference |
| navigation | 6,570 states through all public entries and event handlers without a difference. All assembler instructions ran except three each in `UpdateNav1` and `UpdateNav2`, which follow a test that is never true |
| logbook fields and file, frame timing, axis indicator, `SetSpotViewHeading` | 21 functions with 1,200 states each and no difference. All 1,406 retail instructions ran |

These runs cover the generated states and prove nothing about inputs outside
those ranges. One known difference lies outside: with an invalid month,
`InitializeClock` reads past the month table, where the two images hold
different data. Windows supplies months 1 to 12 only.

### Division overflow

Some assembler divisions can overflow their quotient register. COMBATFS.EXE
runs the application under an exception filter that handles this fault and
continues with the largest quotient, see
[arithmetic exception recovery](COMBATFS.md#arithmetic-exception-recovery).
The C code uses wider divisions, which do not fault, and limits the quotient
explicitly:

| Function | Input |
| --- | --- |
| `UpdateDaylight` | Days 365 and 366 at 0x20938087 |
| `UpdateSunlight` | Vertical sun component of exactly 1000 at 0x20938e7c |
| `GenerateCloudTexture` | Pixel value 255 at 0x209376b0. The original `clouds.r8` contains at most 252 |
| `UpdateNav1`, `UpdateNav2` | Course of 360 degrees or more at 0x209449cb and 0x20944ecf |

The emulation applied the same recovery to both images. All results agreed.

The DME distance would overflow from 65,536 nautical miles on. No position on
the globe is that far away, so the source has no special case for it.

## Units and formats

- Bearings and courses are 16-bit binary angles (65,536 per turn).
- Station distances are meters. DME readouts are tenths of a nautical mile.
- The glide slope has 17 fraction bits.
- An altitude of -9999 marks a position on the ground.
- In the EFIS display, density selects the distance between gates and depth
  the number of gates (3, 7 or 15).

## Retail defects

The source keeps these defects unless noted. Comments at the functions give
the details.

Sky and clock:

- `DrawUpperCloudLayer` (0x209385d3) overwrites half of its state pointer before
  it reads the density. The damaged address holds zero, so the upper layer is
  never drawn as overcast.
- The flicker table at 0x2094d159 has 30 entries for an index of 32 values.
  The last two reads hit the saved visibility behind the table. The rebuilt
  table contains the initial value of these bytes.
- `UpdateCumulusGrid` (0x20937dbe) stores the high word of the spacing in both
  halves of the longitude step.
- `AdvanceClock` compares the season table the other way round than
  `InitializeClock`. After a day change it selects season 0 or 1 only.

Logbook and frame timing:

- `ReadLogbookFile` can scan past its buffer for short files. The second scan
  tests only the low half of the remaining length at 0x2093fd6a. After a failed
  read the file stays open and counts as loaded.
- `CheckLogbookDate` accepts negative months and days.
- `HandleClockTick` adds the elapsed seconds to an 8-bit field, which wraps at the
  highest simulation speeds.

Navigation:

- `SplitCourseDeviation` (0x20945120) subtracts 0x7fff instead of 0x8000 on the TO
  side.
- `UpdateDme1` and `UpdateDme2` test the previous digits instead of the
  calculated differences. After a reading of 0.0 the text stays unchanged once.
- `FormatThreeDigits` (0x209451e4) compares the old last digit with the new tens
  digit when it reports a change.
- `CheckVorReception` (0x209454f7) compares the address of the station record
  instead of the distance for the two smaller station classes. The later limit
  check hides the effect.

Leftover registers:

- `GenerateCloudTexture` (0x209374b8) returns with the pixel buffer in EDI if the
  target file cannot be opened or written. `UpdateCloudTextures` then uses the
  buffer as the simulator state. It reads the upper layer from the pixels and
  stores the haze height in them. The source passes the state pointer by
  reference for this reason.
- `UpdateCloudVisibility` (0x209370f3) tests BX and CX as distances for the cloud
  wisps. Inside a cloud without cloud thickness they can hold other values:

  | Inside | BX | CX |
  | --- | --- | --- |
  | Lower layer with sky textures | Offset of the reached height | Sampled texture cell |
  | Dense layer without sky textures | Half the height of the upper layer | Low half of the latitude plus 16 |
  | Cumulus | Half the height of the upper layer | 0 |

  BX comes from WINDOW.DLL in the last two cases. The function at 0x20ad6fcf
  calculates the layer limits right before it calls `DrawClouds(0)`. No other
  retail module calls `DrawClouds`. The CX value for cumulus assumes that the
  cumulus layer is still active. Otherwise CX comes from another module.

## Known mismatches

These compiled functions stay below 100%. Several attempts with different
source forms are recorded here to avoid repeating them.

| Function | Entry | reccmp | Remaining difference |
| --- | --- | ---: | --- |
| TransferFuelVolume | `0x20935130` | 98.68% | Register names only |
| LoadLogbookList | `0x2093DAF0` | 79.63% | Register allocation |
| HandleLogbookDialog | `0x2093DEF0` | 96.58% | Operand order in address calculations |
| UpdateViewPreviews | `0x20940530` | 94.90% | Register allocation |
| FormatAdfFrequency | `0x209410E0` | 85.07% | Register allocation |
| ParseAdfFrequency | `0x20941230` | 95.10% | Decimal scan and one additional comparison |
| StartSmoke | `0x20942470` | 82.18% | Separate data symbols |
| DrawSmoke | `0x20942660` | 94.05% | Separate data symbols |
| StartMain | `0x20942920` | 96.83% | Order of the local buffers on the stack |
| StoreWeatherDialog | `0x20946FE0` | 80.94% | Register allocation |

`StartSmoke` and `DrawSmoke` calculate the size of the smoke model from the
addresses of separate symbols at 0x20950150, 0x20950192 and 0x209501fa. The model
probably came from an assembler module. VC5 aligns every C object to 8 bytes
and cannot place a symbol at 0x20950192. An assembler for this data could
bring both functions to 100%.

In `StartMain` only three buffers have other stack positions. Local names,
declaration order, inner blocks, branch forms and inline helpers do not move
them to the retail positions.

`ParseAdfFrequency` keeps a comparison for a length of 3 that the tested
branch forms remove.

`SnapWindowToCorner` (0x20931730) is a
[context tie](../toolchain.md#declaration-context). It matches when the
variables of the checklist follow the function in `checklist_window.c`.

## Build

`MAIN.mak` links with `/OPT:REF`. The two `/include` options retain the
unreferenced cumulus transfer routines. The resource script and its bitmaps
are in [resources](../../src/modules/MAIN/resources).
