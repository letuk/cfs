# ANALYSIS flight analysis module

ANALYSIS.DLL records the flight of the user's aircraft and shows it as a graph. The retail module is
an x86 PE DLL based at `0x20690000` with module ID 29. Its COFF timestamp is 1998-10-02 22:23:44 UTC.
It exports the 64-byte `ImportTable` (0x20694088) and the 64-byte `Linkage` (0x206940c8). Its only
resource is the version block. The dialogs are resources of other files.

It imports FS6API, GLOBAL, CHAIN, the module 13 (G2D) for lines, the module 14 (G3D) for the course in
the scenery, NUMERIC and UTIL.

| Offset | `Linkage` | Purpose |
| --- | --- | --- |
| +0x18 | `Unused18` | Empty |
| +0x1c to +0x24 | `GetSample`, `GetSamplePosition`, `GetSampleStatus` | Read a recorded sample |
| +0x28 | `SetSample` | Replaces a sample |
| +0x2c, +0x30 | `GetSampleCount`, `SetSampleCount` | Number of samples |
| +0x34 | `SelectAnalysis` | Dialog that selects the analysis |
| +0x38 | `ShowLandingAnalysis` | Altitude over the distance, with the vertical speed at touchdown |
| +0x3c | `ShowCourseAnalysis` | Course from above |

The module consists of assembler and C:

| Directory | Language | Contents |
| --- | --- | --- |
| module | C, assembler | Entry point, tables, interfaces, shared variables |
| recorder | Assembler | Recording, course in the scenery, access to the samples |
| landing | C | Graph of the landing |
| course | C | Graph of the course |
| dialogs | C | Selection of the analysis, window of the graphs |
| resources | RC | Version information |
| reference | C++ | [Readable version](#readable-reference) of the assembler. Not part of ANALYSIS.DLL |

## Recording

`GLOBAL::analysis_mode` selects the analysis. `RecordFlight` runs six times per second.

| Mode | Start | Interval | End |
| --- | --- | --- | --- |
| 1, landing | Descent below 30.48 m (100 ft) after a height of 34 m or more | 0.5 s | On the ground and slow, or a crash |
| 2, course | Immediately, if recording is on | 1, 2.5 or 5 s | None |
| 3, maneuver | Immediately | 1/3 s, doubles when the memory is full | Crash |

At the end of the landing and the maneuver the module opens the graph. It keeps up to 1000 samples
with status and position. A position that did not change is not recorded again. If the memory is
full, `ThinSamples` drops every second sample.

In the course mode the module can also draw the last 50, 250 or 500 points into the scenery.
`BuildCoursePath` writes them as scenery commands. The meaning of two fields in the command for the
origin is unknown.

## Graphs

Both graphs use a grid of 8192 by 6144 units, whatever the size of the window.

- The landing graph shows 256 feet of altitude with marks at 100 and 200 feet. Distances count back
  from the last sample.
- The course graph selects its scale so that the course fits. If the course is near the 180th
  meridian, longitudes are compared without a sign.

## Current comparison

The report of 2026-12-29 covers 51 functions with 100%: 19 in assembler and 32 in C. The remaining two
entries are import jumps.

The build also links the objects without the debug directory into `build/tests/ANALYSIS`. In this image
all functions and variables have the retail addresses. The sections `.text`, `.data`, `.idata` and
`.reloc` are equal. In the whole file 24 of 13312 bytes differ: five timestamps, the checksum and the
virtual size of `.reloc`. These are the same fields as in [ADVDRV](ADVDRV.md#current-comparison).

```powershell
.venv/Scripts/python scripts/comparison/compare_bytes.py "original/Combat Flight Simulator/modules/ANALYSIS.DLL" build/tests/ANALYSIS/ANALYSIS.DLL build/reports/ANALYSIS.json --symbols-from build/ANALYSIS/ANALYSIS.DLL --file --differences
```

Evidence for the source structure:

- 0x20691020 to 0x20691914 is one assembler object. It has the macros for aligned calls that FE and
  NUMERIC use, `USES` lists that save registers without need, and a loop that keeps a value in ECX
  across calls. Its data at 0x20694000 lies in front of `ImportTable` and contains unaligned values.
- The variables from 0x20694228 have no initial value in the source. `shared_state.c` defines them and
  `ANALYSIS.common` sets their order. The four borders of the course are separate variables: the linker
  would align structures of 16 bytes to 16 bytes, but retail does not.
- 28 bytes at 0x20694054 are never used. `g_unusedSample` stands for them, because a sample has this size.
- `DrawLandingPath` only matches with more declarations in front of it. `landing_analysis.c` includes
  `<stdio.h>` for this. The original header is unknown.

## Readable reference

[reference](../../src/modules/ANALYSIS/reference) describes the assembler as C++. It explains the
behavior and does not belong to the rebuilt ANALYSIS.DLL. `build.cmd ANALYSIS_reference` links it with
the compiled part to `build/ANALYSIS_reference/ANALYSIS.DLL`. It was compiled, linked and tried with
substitutes for the host functions, but not compared systematically with retail.

## Retail defects

The reconstruction keeps them.

- `ThinSamples` counts in ECX and calls `memory_copy` of the host in the loop. The host calls
  `memmove`, which may change ECX. With the `memmove` of VC5 the loop writes to the wrong place and
  keeps 8 instead of 500 samples. This was seen in a test with substitutes, not in the simulator.
- `ThinSamples` always rotates the bits of the interval, which doubles the interval of the maneuver up to 128, even for a course. Nothing resets it, so
  later maneuvers also use the longer interval.
- `AddSample` sets only the lower half of ECX before it compares 12 words.
- The height above the ground loses the borrow of the fraction in `RecordFlight`.
- `HandleCrash` reads through the event data before it checks the event.
- `FindCourseBounds` starts with the sample before the first one. `GetSamplePosition` ignores this
  index. Without samples the position stays uninitialized.
- `ExtendCourseBounds` compares the integer part of the latitude with the fraction of the northern
  border.
- `StoreAnalysis` evaluates the kind of analysis even if the user switched the analysis off, and thus
  sets the mode again unless the dialog returns no valid kind.
