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
| environment | Assembler for sky, clouds, daylight and the EFIS path display |
| logbook | Logbook dialogs, assembler for the files and the flight time |
| navigation | Assembler for station search, NAV, DME, ADF and marker receivers |
| simulation | Flight start, clamp and main loop |
| view | Assembler for the axis indicator |
| weather | Weather dialogs, layer lists and validation |
| reference | [Readable version](#readable-reference) of the assembler. Not part of MAIN.DLL |

## Current comparison

The report of 2026-12-29 covers all 348 known functions. 340 of them have 100%, the average is 99.7%. The
only other entry is the import jump to `_ftol` at 0x209490d0.

| Kind | Functions | reccmp 100% | Average |
| --- | ---: | ---: | ---: |
| Compiled by VC5 | 227 | 219 | 99.68% |
| Assembler | 121 | 121 | 100% |

`match_assembler.py` compares code and data of the nine assembler objects with the retail bytes. All of
them are identical. The remaining compiled functions are listed under
[known mismatches](#known-mismatches).

## Assembler part

Nine objects were assembler in the original:

| Source in src/modules/MAIN | Code | Data | Contents |
| --- | --- | --- | --- |
| view/axis_lines.asm | 0x20931310 | none | Axis indicator |
| environment/efis_path.asm | 0x20936180 | 0x2094c9c0 | EFIS flight path |
| environment/sky_clouds.asm | 0x20936a10 | 0x2094cbd0 | Sky, daylight, cloud layers and cumulus |
| environment/textured_clouds.asm | 0x20938f80 | 0x2094e580 | Textured clouds near the aircraft |
| logbook/flight_time.asm | 0x2093fa40 | 0x2094eea0 | Flight time |
| logbook/flight_log.asm | 0x2093fb90 | 0x2094eeb0 | Logbook files, hours and dates |
| display/smoke_model.asm | none | 0x20950150 | Template of the smoke |
| clock/system_clock.asm | 0x20942ff0 | 0x20950a30 | Clock start, tick and readout |
| navigation/radio_navigation.asm | 0x20943c00 | 0x20950cb0 | Radios, station search, markers |

The evidence:

- The objects start at multiples of 16 behind a fill of `int3`, and so do their variables. VC5 fills
  with `nop`.
- Variables have odd addresses and no padding, for example the logbook variables from 0x2094eeb6.
- Helpers take and return values in registers and flags. EDI holds the shared state across calls.
- Prologues have the form that MASM generates for `PROC USES` and `LOCAL`. 16-bit arguments are pushed
  as MASM does it for `INVOKE`, with `sub esp, 2` and a push of the word.
- Calls of other modules use the same stack alignment as the assembler of
  [FE.DLL](FE.md#assembler-part). The macros are shared in
  [module_calls.inc](../../include/fs6/module_calls.inc).
- Tables of the station search lie in the code segment in front of the procedures.
- Repeated blocks contain operations without an effect, such as an addition of 0. They come from
  macros with constant operands.
- `StartSmoke` and `DrawSmoke` subtract the addresses of three symbols in the smoke template. The second
  one is at +0x42, where VC5 cannot place an object.

The objects do not follow the subjects. `UpdateFrameTiming` (0x20942ee0) and the functions from
`HandleMinuteElapsed` (0x209431b0) to `NormalizeClock` lie around the clock object, but VC5 compiled them.
`SetSpotViewHeading` (0x209439f0) is compiled as well.

`sky_clouds.asm` and `radio_navigation.asm` include their `.inc` files in address order. File names, the
split into includes, macros, labels and comments are reconstructions. The common includes are in `module`:
`structures.inc` for the shared state, `services.inc` for the tables of the other modules and
`scenery.inc` for the scenery commands.

### Scenery commands

The sky, the clouds, the EFIS path and the smoke are command lists for `runScenery` of G3D.DLL, the
language of the scenery files. The interpreter of G3D.DLL (loop at 0x20892850) proves the macros of
`scenery.inc`. Its table at 0x208b82c0 has 8 bytes for each of the commands 0 to 0xa9, with handler and
size.

- Distances to other commands count from the command that contains them.
- Command 0x89 selects a base address. Variables are offsets from it. After command 0x48 they are numbers
  of shared variables, which the table at 0x208ba990 maps to offsets in `GLOBAL`. The names `SHARED_*`
  come from this table.
- Points go to a table with 16 bytes for each point. The code of the textured clouds reads and changes
  it directly.
- The code patches some commands: positions, colors and the word that selects between drawing and
  returning.

### Readable reference

[reference](../../src/modules/MAIN/reference) contains the C and C++ version of the assembler. It documents
the behavior and does not belong to the rebuilt MAIN.DLL. `build.cmd MAIN_reference` links it with the
compiled part to `build/MAIN_reference/MAIN.DLL`. Its two `/include` options retain the unreferenced
cumulus transfer routines. Private register arguments are ordinary parameters there.

An x86 emulator ran retail and this version and compared the shared state, all module variables, the
external calls with their arguments and the written buffers. UTIL.DLL and FE.DLL ran as original code.
Other modules were substitutes.

| Area | Comparison |
| --- | --- |
| environment | All entries equal in 200 to 1,500 random states each. Of 3,517 retail instructions 98.0% ran in the main pass. Separate passes covered the gaps. The unreferenced cumulus transfer routines from 0x20938cfc ran in 3,000 states |
| Leftover registers in the cloud code | 1,500 states each for the three ways into the wisp test and 120 failed texture writes, no difference |
| navigation | 6,570 states through all public entries and event handlers without a difference. All assembler instructions ran except three each in `UpdateNav1` and `UpdateNav2`, which follow a test that is never true |
| logbook, clock, axis indicator | 1,200 states for each function and no difference. All retail instructions ran |

These runs cover the generated states and prove nothing about inputs outside those ranges. Three
differences are known:

- With an invalid month `InitializeClock` reads past the month table, where the two images hold different
  data. Windows supplies months 1 to 12 only.
- With an invalid depth `DrawEfis` uses the gate count that a call left in ECX. The reference uses 3. The
  dialog limits the depth to valid values.
- Some assembler divisions can overflow their quotient register. COMBATFS.EXE runs the application under
  an exception filter that handles this fault and continues with the largest quotient, see
  [arithmetic exception recovery](COMBATFS.md#arithmetic-exception-recovery). The reference uses wider
  divisions, which do not fault, and limits the quotient explicitly. The emulation applied the same
  recovery to both images, and all results agreed.

| Function | Input that overflows |
| --- | --- |
| `UpdateDaylight` | Days 365 and 366 at 0x20938087 |
| `UpdateSunlight` | Vertical sun component of exactly 1000 at 0x20938e7c |
| `GenerateCloudTexture` | Pixel value 255 at 0x209376b0. The original `clouds.r8` contains at most 252 |
| `UpdateNav1`, `UpdateNav2` | Course of 360 degrees or more at 0x209449cb and 0x20944ecf |

The DME distance would overflow from 65,536 nautical miles on. No position on the globe is that far away,
so the reference has no special case for it.

## C and C++ units

Retail mixes both languages. The file extensions follow this evidence:

| Evidence | Units |
| --- | --- |
| `UpdateViewPreviews` (0x20940530) and `UpdateSpotViewPreview` (0x20943550) end without a return value, which VC5 rejects in C++ (C2202) | display, numeric: C |
| VC5 loads narrow static variables with a DWORD access only in C | clock: C |
| The variables from 0x20951c20 to 0x209565dc lie in `.bss`, in the order of the objects and the declarations. C needs an [explicit zero](../toolchain.md#order-of-variables) for that | clock, aircraft, display, numeric, weather |
| `UpdateFlightClamp` (0x2093bf70) and `HandleLogbookDialog` (0x2093def0) match better as C++ | simulation, logbook: C++ |

The remaining units showed no difference or only weak evidence. The weather
unit stays C without proof.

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

## Units and formats

- Bearings and courses are 16-bit binary angles (65,536 per turn).
- Station distances are meters. DME readouts are tenths of a nautical mile.
- The glide slope has 17 fraction bits.
- An altitude of -9999 marks a position on the ground.
- In the EFIS display, density selects the distance between gates and depth
  the number of gates (3, 7 or 15).

## Retail defects

The source keeps these defects. Comments at the functions give the details.

Sky and clock:

- `DrawUpperCloudLayer` (0x209385d3) overwrites half of its state pointer before
  it reads the density. The damaged address holds zero, so the upper layer is
  never drawn as overcast.
- The flicker table at 0x2094d159 has 30 entries for an index of 32 values.
  The last two reads hit the saved visibility behind the table.
- `UpdateCumulusGrid` (0x20937dbe) stores the high word of the spacing in both
  halves of the longitude step.
- `ImportCumulus` (0x20938d02) sets the carry flag before its first test and always
  reports a failure. `ExportCumulus` returns only its last field. No retail module
  refers to these functions.
- The textured clouds do not check whether G3D.DLL accepts the position of the grid.
  They would draw with the points of an earlier call. `SampleCloud` does not check for
  a null result of `lockTexture`.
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
  stores the haze height in them. The reference passes the state pointer by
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
| TransferFuelVolume | `0x20935130` | 98.68% | Register names only, an effective match |
| LoadLogbookList | `0x2093daf0` | 79.63% | Register allocation |
| HandleLogbookDialog | `0x2093def0` | 96.58% | Operand order in address calculations |
| UpdateViewPreviews | `0x20940530` | 94.90% | Register allocation |
| FormatAdfFrequency | `0x209410e0` | 85.07% | Register allocation |
| ParseAdfFrequency | `0x20941230` | 95.10% | Decimal scan and one additional comparison |
| StartMain | `0x20942920` | 96.83% | Order of the local buffers on the stack |
| StoreWeatherDialog | `0x20946fe0` | 80.94% | Register allocation |

In `StartMain` only three buffers have other stack positions. Local names,
declaration order, inner blocks, branch forms and inline helpers do not move
them to the retail positions.

`ParseAdfFrequency` keeps a comparison for a length of 3 that the tested
branch forms remove.

`SnapWindowToCorner` (0x20931730) is a
[context tie](../toolchain.md#declaration-context). It matches when the
variables of the checklist follow the function in `checklist_window.c`.

## Build

`MAIN.mak` links with `/OPT:REF`. `MAIN_reference.mak` builds the
[reference](#readable-reference). The resource script and its bitmaps
are in [resources](../../src/modules/MAIN/resources).
