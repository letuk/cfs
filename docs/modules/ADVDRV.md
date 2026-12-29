# ADVDRV adventure module

ADVDRV.DLL runs adventures, lessons and challenges. These are programs in the language APL, compiled
to byte code. The retail module is an x86 PE DLL based at `0x20610000` with module ID 21 and the
priority 0. Its COFF timestamp is 1998-10-02 22:23:44 UTC. It exports the 88-byte `ImportTable`
(0x2061a000) and the 60-byte `Linkage` (0x2061a058). Its only resource is the version block.

It imports FS6API, GLOBAL, the module 38 with the missions, CHAIN, the module 7 with the recorded
demos, FLIGHT, MAIN, the module 39 for sounds, UTIL and WINMSG.

| Offset | `Linkage` | Purpose |
| --- | --- | --- |
| +0x18 | `IsAdventureRunning` | Tells whether a program runs, and its file type |
| +0x1c | `LoadAdventure` | Loads and starts a program |
| +0x20 | `StartAdventure` | Lets the loaded program run |
| +0x24 | `StopAdventure` | Stops and frees the program |
| +0x28 | `SelectAdventure` | Dialog for adventures |
| +0x2c | `SelectAdventureAtStart` | The same dialog at the start of the simulator |
| +0x30 | `SelectLesson` | Dialog for lessons |
| +0x34 | `IgnoreFlightLoad` | Keeps the program when the next flight loads |
| +0x38 | `ListAdventures` | Lists the files of a type |

The names of statements, operators, variables and notifications are inferred from their effect.
The original names of the language are only known where the module contains them as text.

## Program files

A file begins with a header of 0x200 bytes: signature, title, description, version, checksum and the
offsets of the following parts. The checksum covers everything behind the header.

| Signature | Version |
| --- | --- |
| `FS6 Adventure` | 1.0 |
| `FS6X Adventure` | 6.1 |
| `WWII Adventure` | 6.2 |

The code follows the header, then the numeric variables of the program as doubles, then a table of
strings. Offsets in the code count from the start of the file. Operands are not aligned.

## Interpreter

`RunFrame` runs on an event chain of CHAIN. In each frame it checks for a crash, a stall and the
triggers, then executes a limited number of statements. A program waits for a time, a key, the end
of a message or the end of a sound.

- `statements.c` holds the 46 statements 0 to 0x2d, among them jumps, `FOR`, messages, sounds,
  videos, weather, flights and missions. An unknown statement ends the program.
- `expressions.c` evaluates expressions in postfix notation with a stack of 100 doubles. The
  operators 2 to 8 load operands, 9 to 0x31 calculate, and 0x33 to 0x3f read the values of another
  aircraft in the mission.
- `variables.c` maps the numbers of the 182 variables of the simulator to functions that read and
  write them. Most use an offset into GLOBAL. Variables without a function for writing are read-only.

Handlers for keys, crashes, stalls and triggers interrupt the program like a subroutine. Triggers
are conditions with two targets. They react to the value, to a change between true and false, or to
any change. The entry `MAX_EVENTS` in the section `[APL]` limits their number to 200 by default.

## Sounds

Sounds are searched next to the program, in the wave directory, in the cache and in the directory
from the entry `WAVE` in `[APL]`. If `CACHE_WAV_FILES` is set, which is the default,
`UpdateWaveCache` walks through the code when a program loads, copies its missing sounds from the CD
and deletes the copies at the end. `wave_cache.c` therefore knows the length of every statement.

## Weather

The seven weather statements fill the local weather area in GLOBAL: area, course, clouds, winds,
temperatures, pressure and visibility. Layers have numbers from the program. The module keeps them
sorted by altitude and moves the others when it inserts or removes one.

## Current comparison

The report of 2026-12-29 covers all 302 functions with 100%.

The build also links the objects without the debug directory into `build/tests/ADVDRV`. In this image
all functions and variables have the retail bytes at the retail addresses. The sections `.text`,
`.data`, `.idata` and `.reloc` are equal. In the whole file 24 of 45056 bytes differ. None of them
belongs to code or data:

| Bytes | Field | Retail | Rebuilt |
| --- | --- | --- | --- |
| 4 | Timestamp in the COFF header | 0x36155270 | Time of the link |
| 16 | Timestamps of the export directory and of three resource directories | 0x36154ddf | Time of the link |
| 3 | Checksum of the file | 0x13042 | 0, not set by the linker |
| 1 | Virtual size of `.reloc` | 0xf78 | 0xf72 |

The retail header is 19 minutes newer than the timestamps inside the file. A tool probably changed
the header after the link and set the checksum. The linker option `/release` also sets it, but the
file then grows to 48128 bytes with other section offsets, so retail did not use it. The project
does not patch binaries, so these fields stay different.

```powershell
.venv/Scripts/python scripts/comparison/compare_bytes.py "original/Combat Flight Simulator/modules/ADVDRV.DLL" build/tests/ADVDRV/ADVDRV.DLL build/reports/ADVDRV.json --symbols-from build/ADVDRV/ADVDRV.DLL --file --differences
```

Evidence for the source structure:

- `EndProgram` and `StopOperator` have the same code but separate addresses, so retail was linked
  without merging them (`/OPT:NOICF`).
- The variables from 0x2061baa0 have no initial value in the source. `shared_state.c` defines them,
  and `ADVDRV.common` sets their order as for
  [COMBATFS](../building.md#combatfs-link-order). In the original they were probably spread over the
  units that use them.
- The numbers of the weather layers are `static`. Only this gives the 32-bit loads of retail.
- `weather.c` and `wave_cache.c` begin with 8 bytes in `.bss` that no code uses. `g_unusedA30` and
  `g_unusedA88` stand for them with a guessed type.
- VC5 orders the operands of commutative operations by the numbers of its symbols, so the number of
  declarations in front of a function matters. `statements.c` and `variable_access.c` match with
  about 1040 to 1530 declarations more than they need. The original probably included a large common
  header. `module/system_headers.h` stands for it with a guessed selection of files.
- `GetAdfBearing` needs a local pointer to the state. `GetAdfFrequency` and `GetTransponderCode` add
  the hundreds to the sum of the other digits.
- `WalkProgram` matches with an inline function that reads the table, and a loop with its test at the
  end. A direct access to the table gives a call through memory instead of a register.
- `ElevationAngle` contains the only inline assembly, an `fpatan` that VC5 does not generate from
  this form of the source. It keeps a frame pointer only there.

## Retail defects

The reconstruction keeps them.

- `Push` and `Pop` continue after they stopped the program because of the stack.
- `SetCloudLayer`, `SetWindLayer` and `SetTemperatureLayer` use uninitialized values if a program
  switches the layer off with the byte in front of its data.
- `RemoveCloudLayer`, `RemoveWindLayer` and `RemoveTemperatureLayer` compare with the new numbers
  after they moved a layer down. The layer then stays in both places.
- `SetWindLayer` does not take over the bottom of the old low layer when it moves up.
- `SetTemperatureLayer` never stores the number of the highest layer.
- `GetWeatherAltitude` compares an unsigned value with -9999. An empty layer thus has an altitude.
- `WalkProgram` does not check the statement. The table has no entry for the statement 15.
- `AddTrigger` does not check whether the allocation failed.
- `RemoveTriggerOfKind` is empty, so a trigger cannot be removed by its condition.
- `GroundDistance` shifts the altitude of the ground by 24 bits. Other code uses 8 bits.
