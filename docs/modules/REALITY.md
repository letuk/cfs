# REALITY crash and failure module

REALITY.DLL lets instruments fail, passes crashes to AI_PLAYR, draws the cracks in the windshield and has a
dialog about the last seconds before a crash. The retail module is an x86 PE DLL based at `0x20a60000` with
module ID 32. Its COFF timestamp is 1998-10-02 22:23:45 UTC. It exports the 120-byte `ImportTable`
(0x20a64038) and the 32-byte `Linkage` (0x20a640b0). Its only resource is the version block.

It imports FS6API, GLOBAL, AI_PLAYR, CHAIN, CONTROLS, DEMO, FLIGHT, G2D, MAIN, NUMERIC, SOUND, UTIL, WINDOW
and WINMSG. FLIGHT is not used.

| Offset | `Linkage` | Purpose |
| --- | --- | --- |
| +0x18 | `ResetFailures` | Repairs the lamp, `emergency` and all instruments with the state 1 |
| +0x1c | `DrawCracks` | Draws the cracks over the view from the cockpit |

| Directory | Language | Contents |
| --- | --- | --- |
| module | C, assembler | Entry point, tables and interfaces |
| crash | Assembler | Failures, crashes and cracks |
| dialogs | C | Crash dialog with its graph |
| resources | RC | Version information |
| reference | C | [Readable version](#readable-reference) of the assembler. Not part of REALITY.DLL |

`ModuleInit` adds `OnFrame` to chain 1 and `OnSecond` to chain 3 of CHAIN.

## Failures

`OnSecond` tests for failures unless the slew mode is active.

- Every 121 seconds a random number from 0 to 255 is drawn. If it is below 100 and not below
  `GLOBAL::reliability_sense`, the message 630 (failure in an aircraft system) appears and one of eight
  systems fails. Bits 1 to 3 of the clock `elapsed_1hz_sync` select it: air, two groups of bits in
  `emergency`, heading, altimeter, navigation, pitot or vacuum. The meaning of the bits in `emergency` is unknown.
- If bit 3 of `realism_systems` and the panel lights are on, the lamp burns out with a chance of 0.0002 per second.

`OnSecond` also counts the seconds in `repair_refuel_counter` in which `repair_refuel` is set and the aircraft
is slow enough.

## Crashes

SIM1 and G3D set `GLOBAL::crash_flag`. `OnFrame` clears it during a demo, when the simulation is off or when a
crash is already in progress. `crash_protector` ignores crashes for some seconds. Otherwise the module calls
AI_PLAYR +0x110. While no crash is reported, it stores the vertical speed and the airspeed for the dialog.

Behind the call of AI_PLAYR lies older code that handles the crash in this module. Retail jumps over it. It shows one of the
texts 602 to 620, plays a sound, changes to the view from outside and starts `crash_seq`. AI_PLAYR also
writes this counter, and SIM1 sets it to 5 or 6 when it is 7 or more. `OnSecond` lowers it once per second:

| Stage | Effect |
| --- | --- |
| 7 | Start with the view from outside |
| 6 | Waits until `crash_aircraft_damage` is zero |
| 5 | Start |
| 4 | Releases the control 8 of CONTROLS |
| 3 | Waits for the sound, removes the cracks, saves `crash_aircraft_damage` |
| 2 | None |
| 1 | Restores `crash_aircraft_damage`, enables the menus, sends the slew event 0x100c2 or 0x100c3 and notification 0x82 |

## Cracks

`DrawCracks` draws a table of lines with coordinates from 0 to 256 for the width and height of the view. Each
line is drawn five times: four times in color 0, moved by one pixel to each side, then in color 15.

## Crash dialog

`ShowCrashDialog` opens the dialog 0x14050001 with the speeds and a graph of the altitude from 22 seconds before to 2
seconds after the crash. The positions come from the replay in DEMO. The graph uses the grid of 8192 by 6144
units known from [ANALYSIS](ANALYSIS.md#graphs), and the first of twelve scales that covers the difference in
altitude. Only `OpenCrashDialog` (0x20a61745) opens it, and nothing calls that function.

## Current comparison

The report of 2027-01-01 covers 44 functions with 100%: 27 in assembler and 17 in C. The two import jumps
come from the libraries.

The build also links the objects without the debug directory into `build/tests/REALITY`. In this image all
functions and variables have the retail addresses. The sections `.text`, `.data`, `.idata` and `.reloc` are
equal. In the whole file 22 of 9728 bytes differ: five timestamps and the checksum.

```powershell
.venv/Scripts/python scripts/comparison/compare_bytes.py "original/Combat Flight Simulator/modules/REALITY.DLL" build/tests/REALITY/REALITY.DLL build/reports/REALITY.json --symbols-from build/REALITY/REALITY.DLL --file --differences
```

Evidence for the source structure:

- 0x20a61020 to 0x20a6186c is one assembler object. It has the aligned calls of `module_calls.inc`, passes
  `GLOBAL` in EDI and contains comparisons whose jump leads to the next instruction. Its data lies in front of `ImportTable`.
- 0x20a61870 to 0x20a61a0e is a second one. It starts at a 16-byte boundary, and its data lies behind `Linkage`.
- The dialog is C. The positions of the grid lines come from a counter, the end of the loop at
  0x20a61e60 is 41 + 13 * 675.
- The order of the constants at 0x20a63100 shows that `ProjectPosition` computes x in two statements.

The module was not tried in the simulator.

## Readable reference

[reference](../../src/modules/REALITY/reference) describes the assembler as C. `build.cmd REALITY_reference` links it
with the compiled part to `build/REALITY_reference/REALITY.DLL`. An emulator ran both handlers, `ResetFailures` and
`DrawCracks` of retail and of the reference in 3000 random cases with substitutes for the other modules. All calls and
the resulting `GLOBAL` were equal. The unreachable crash code (`StartCrash`) was only compared by reading.

## Retail defects

The reconstruction keeps them.

- The vertical speed of the dialog is wrong. `CheckCrash` (0x20a61575) multiplies by 0xc4d9b366, which is the factor
  0.769 for feet per minute as a fraction of 2^32. The signed `imul` takes it as -0.231. The dialog thus gets about 30% of
  the sink rate.
- A climb rate above the limit loses only its lower word (0x20a61565), so the result is not limited.
- `SelectScale` advances six entries instead of one in the table for meters. It only finds the limits 10 and 1000
  and then reads the constants behind the table.
- The last limit in this table is 65335, probably a typing error for 65535.
- Three comparisons have no effect: `realism_sense` with 50 (0x20a6119a), the saved `crash_cycl` with 2
  (0x20a6166f) and the result of the dialog (0x20a6174b).
