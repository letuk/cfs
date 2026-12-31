# LANDME automatic landing module

LANDME.DLL lands the user's aircraft on the nearest runway. The retail module is an x86 PE DLL based at
`0x20920000` with module ID 26. Its COFF timestamp is 1998-10-02 22:23:44 UTC. It exports the 64-byte
`ImportTable` (0x209237f8) and the 28-byte `Linkage` (0x20923838). Its only resource is the version block.

It imports FS6API, GLOBAL, MAIN for bearings, CHAIN, FE for the scenery, UTIL for coordinates and WINMSG for
messages. `Linkage` has one function, `Update` (+0x18). MAIN calls it when a landing is requested.

| Directory | Language | Contents |
| --- | --- | --- |
| module | C, assembler | Entry point, tables, interfaces |
| autopilot | Assembler | States, rules and maneuvers of the landing |
| resources | RC | Version information |
| reference | C | [Readable version](#readable-reference) of the assembler. Not part of LANDME.DLL |

## Landing

`LandingTick` runs once per second. It calls the function of the current state.

| State | Function | Purpose |
| --- | --- | --- |
| 0 | `Idle` | Waits for `Update` |
| 1 | `BeginLanding` | Finds the runway, switches off the autopilot and the automatic coordination |
| 2 | `SelectManeuver` | Selects a maneuver by the position and the heading |
| 3 | `TrackManeuver` | Waits for the end of the maneuver |
| 4 | `ReleaseControls` | Returns the controls to the user |
| 5 | `AnnounceRunway` | Shows the airport and the runway, or that there is none |
| 6 | `ReportLanding` | Reports the landing |

If the user cancels the request, state 4 follows. The module only sets a target, a direction and a slope in
`GLOBAL::landme_vars`, and the speed, flaps and gear. SIM1 flies along this line and reports the landing.

- `FindRunway` searches within 100 km and takes the runway whose first end is nearest. With a wind of 5 knots or
  more it selects the end against the wind.
- Positions are in meters relative to the middle of the runway: across, along and above it.
- 40 rules cover the area around the runway. Each has a box and a maneuver for each of eight headings.
  The first rule that fits decides. If none fits, the aircraft returns to the field.
- 11 maneuvers form the traffic pattern: departure, crosswind, downwind, base, final and the ways to join it.
  Each ends at a limit that takes the wind into account.
- The flaps extend only below 140, 120 and 100 knots.

The strings 500 to 532 of the language library name the maneuvers.

## Current comparison

The report of 2026-12-31 covers all 43 functions with 100%: 42 in assembler and `DllMain` in C.

The build also links the objects without the debug directory into `build/tests/LANDME`. In this image all
functions and variables have the retail addresses. The sections `.text`, `.data`, `.idata` and `.reloc` are
equal. In the whole file 22 of 10752 bytes differ: five timestamps and the checksum.

```powershell
.venv/Scripts/python scripts/comparison/compare_bytes.py "original/Combat Flight Simulator/modules/LANDME.DLL" build/tests/LANDME/LANDME.DLL build/reports/LANDME.json --symbols-from build/LANDME/LANDME.DLL --file --differences
```

Evidence for the source structure:

- 0x20921020 to 0x20921ff7 is one assembler object. It has the macros for aligned calls that FE and NUMERIC
  use. Functions pass arguments in EDI, ESI and EBX and results in flags, and seven of them jump to a shared
  end behind the last one. The variables are packed without alignment.
- Nothing calls `UntilAlongMinusBelow` and `UntilAlongPlusAbove`, and nothing refers to `UnusedTarget`.
  Retail contains them.
- Retail calls `DisableThreadLibraryCalls` through a jump of the import library, as in
  [GLOBAL](GLOBAL.md#current-comparison).

The module was compared with retail, but not tried in the simulator.

Unknown are the meaning of the runway class (0x20923074), the use of the rule counter (0x209230d3) and the
name of the event 0x100d7, which is sent on final at night without landing lights.

## Readable reference

[landing_autopilot_reference.c](../../src/modules/LANDME/reference/landing_autopilot_reference.c) describes the
assembler as C. `build.cmd LANDME_reference` links it with the compiled part to
`build/LANDME_reference/LANDME.DLL`. It was compiled and linked, but not compared with retail in a test.

## Retail defects

The reconstruction keeps them.

- `MeasureRunway` averages coordinates without their sign. The middle of a runway across the equator, the
  prime meridian or sea level is wrong.
- `FindRunway` also evaluates the ends and the name if it found no runway. These are the ones of the
  previous search.
- `FindRunway` can overwrite the last character of an airport name with 31 characters.
- `FindRunway` does not check the size of a runway record.
- `StartDescendToPattern` leaves the target and the slope of the previous maneuver. It also does not change
  the state, so its limit of 460 m is never tested.
- `LandingTick` sets the flaps even without a landing. `ReleaseControls` does not reset the request.
