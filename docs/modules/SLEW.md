# SLEW slew mode module

SLEW.DLL is the slew mode of Combat Flight Simulator. It moves the aircraft from the slew
input fields of `GLOBAL`, checks the ground and the altitude ceiling, and updates attitude,
vertical speed and airspeed. The retail module is an x86 PE DLL based at `0x20a70000` with
module ID 9 and COFF timestamp 1998-10-02 22:23:45 UTC. It exports the 48-byte `ImportTable`
(0x20a73060) and the 28-byte `Linkage` (0x20a73090). Its only resource is the version block.

It imports FS6API, GLOBAL, G3D, SIM1 and UTIL. Only GLOBAL, G3D and UTIL are read through the
import table; SIM1 is reached through `GLOBAL::sim_module_ptr`. `Linkage` has one function,
`Update` (+0x18). `ModuleInit` (0x20a71650) is empty and used for both `ModuleInit` and
`ModuleDeinit`. `DllMain` (0x20a71000) calls `DisableThreadLibraryCalls` through the import
library jump at 0x20a71660.

| Directory | Language | Contents |
| --- | --- | --- |
| module | C, assembler | Entry point, import table, linkage and interfaces |
| slew | Assembler | Slew update, height above ground and input scaling |
| resources | RC | Version information |
| reference | C | [Readable version](#readable-reference) of the assembler. Not part of SLEW.DLL |

## Slew mode

MAIN calls `Update` each frame while `GLOBAL::slew_active` is set and simulation is not paused
or replaying (`RunFrame` 0x2093ba50); when inactive MAIN sets `GLOBAL::slew_reset` to 1. BGL_EDIT
sets `GLOBAL::slew_scenery_edit` while it places objects. FLIGHT saves and loads the six
increments; the control layer that fills them is not in the reconstructed source.

`Update` returns when `GLOBAL::fs_clamp` is not zero. The rest of the work is:

| Stage | Purpose |
| --- | --- |
| Reset | `slew_zero_pbh` clears the attitude, resets SIM1 angular motion and, when not above the ground threshold, linear motion and the initial pitch if the gear is down. `slew_reset` centers the increments. |
| Horizontal | `ScaleSlewInput` and UTIL `sinCos` rotate `slew_ahead`/`slew_sideways` into 16.16 m/s rates; `frame_fract` converts them to 32.16 meters. Latitude is subtracted, longitude goes through UTIL `metersToLongitude`. Map view multiplies both steps by 16. |
| Vertical | `vertical_rate = (slew_alt - 4000h) << 9` is 16.16 m/s; values above 4000h descend. It is scaled by `frame_fract` into 32.16 meters and subtracted. |
| Ground | G3D `queryGround` gives the elevation, converted by UTIL `doubleToLatitude`; `static_cg_to_ground` is added when the gear is down. The altitude is held above it, SIM1 motion is reset and the initial pitch is set when `slew_alt >= 4000h`. `max_altitude` is a `FIXED48` at 0x20a73000 with whole 30480 m (100000 ft). |
| Attitude | Pitch is reversed when bank is between 90 and 270 degrees, and a result past ±90 degrees is turned over by half a turn of pitch, bank and heading. `slew_scenery_edit` skips the pitch and bank update. |
| Speed | `vertical_speed` is `-(vertical_rate) >> 8`, capped at 7fffh. The squared rates go through UTIL `squareRoot64`; `slew_vel` and both airspeed fields receive the root >> 8, times 16 in map view. |

Units:

- Positions are `SIF48` 32.16 meters (latitude, altitude) and `ANGL48` 48-bit fractions of a
  turn (longitude). Pitch, bank and heading are 32-bit binary angles with a full turn of 2^32.
- `frame_fract` is Q15 seconds (`7fffh` is one second). `static_cg_to_ground` is 16.16 meters
  (default `ca20h`, about 0.79 m).
- The horizontal and vertical rates are 16.16 meters per second, so `slew_vel` and both airspeed
  fields receive meters per second with 8 fraction bits. Elsewhere the airspeed members use
  1/128 knot: 1 m/s is 248.8 of those units while SLEW writes 256, so the value is about 3 %
  too high. `vertical_speed` is also meters per second in Q8.
- `slew_bank` and `slew_heading` are read as signed words with `movsx`; `include/fs6/global.h`
  types them as unsigned short.

`UpdateHeightAboveGround` (0x20a715d1) computes altitude in meters minus the ground elevation
and `static_cg_to_ground / 65536`; its ground-plus-clearance store at 0x20a73020 is never read.
`ScaleSlewInput` (0x20a71606) returns a signed response in `AX` with the sign of the input; the
magnitude grows by `m += (m >> 2) + 1` once per unit of the input magnitude and saturates at
`7fffh`.

G3D slot +0x58 is named `queryGround`: G3D 0x20895d5f takes a position, a double elevation
output in meters, optional normal and result outputs and flags. SLEW passes 0 for the optional
outputs and 0fh for the flags; the flag meanings are inferred from 0x20895d5f. SIM1 slots in
`GLOBAL::sim_module_ptr` are +0x44 `GetInitialPitch`, +0x90 `ResetAngularMotion` and +0x94
`ResetLinearMotion`; SLEW saves `EDI` around these calls even though they preserve it.

## Current comparison

The report of 2026-12-31 covers all 5 functions with 100%: `Update`, `UpdateHeightAboveGround`
and `ScaleSlewInput` in assembler, `DllMain` and `ModuleInit` in C.

The build also links the objects without the debug directory into `build/tests/SLEW`. In this
image all functions and variables have the retail addresses. `.text`, `.data`, `.idata` and
`.reloc` are equal. In the whole file 22 of 6144 bytes differ: the COFF timestamp at 0x88, the
checksum at 0xd8, one timestamp in `.rdata` (0xc04) and three in `.rsrc` (0x1204, 0x121c and
0x1234).

```powershell
.venv/Scripts/python scripts/comparison/compare_bytes.py "original/Combat Flight Simulator/modules/SLEW.DLL" build/tests/SLEW/SLEW.DLL build/reports/SLEW.json --symbols-from build/SLEW/SLEW.DLL --file --differences
```

Evidence for the source structure:

- 0x20a71020 to 0x20a71645 is one assembler object with three procedures. `Update` and
  `UpdateHeightAboveGround` take `GLOBAL` in `EDI`; `ScaleSlewInput` takes and returns `AX`.
  They use `loop`, `xchg`, packed data without alignment and the aligned calls of
  `include/fs6/module_calls.inc`. The object owns the data at 0x20a73000 to 0x20a7305f; the six
  zero bytes at 0x5a to 0x5f keep the C `ImportTable` at 0x20a73060.
- 0x20a73060 `ImportTable`, 0x20a73090 `Linkage` and the empty `ModuleInit` at 0x20a71650 are
  in one C object, as in [SYM_MAPPER](SYM_MAPPER.md#current-comparison).
- The import jump of `DisableThreadLibraryCalls` at 0x20a71660 comes from `kernel32.lib` and
  has no source. SLEW imports only that one function.
- The version resource has the same fields as the [LANDME](LANDME.md) version block: language
  9, 1, block 040904b0, version 1.0.5020, `Combat Simulator Module`,
  `Microsoft Combat Flight Simulator` and the Microsoft copyright.

The module was compared with retail, but not tried in the simulator.

## Retail defects

The reconstruction keeps them.

- The qword at 0x20a73042 is compared as a double at 0x20a71086 but holds the integer 5000
  (`88 13 00 00 00 00 00 00`). As a double it is 2.4703e-320, so the height comparison is
  effectively against zero. The intended value cannot be verified.
- The sign tests at 0x20a714ef, 0x20a71501 and 0x20a71513 read dwords at 0x20a7300a,
  0x20a7300e and 0x20a73012 (the upper half of 0x20a73008, 0x20a7300c and 0x20a73010) masked
  with 0ffffh. The sign flag is always clear and the `neg` instructions at 0x20a714fb,
  0x20a7150d and 0x20a7151f are unreachable.
- The 64-bit sum of the squares at 0x20a71525 to 0x20a71557 adds the high dwords before the low
  dwords with `add` and `adc`; the carry propagation is wrong, corrupting `slew_vel` and both
  airspeed fields at large rates.
- `UpdateHeightAboveGround` (0x20a715d1) reads the unsigned altitude fraction at
  `[edi + 572h]` with `fild word`, treating values 8000h to ffffh as negative; altitude and
  height above ground are then one meter too low. `static_cg_to_ground` is also read with
  signed `fild dword`.
- Map airspeed clamp: roots below 3fffffh give up to 3ffffh after the shift, while roots at or
  above 3fffffh are set to 3ffffh and give only 3fffh, so the speed drops to a sixteenth at the
  threshold. 3ffffh is presumably a typing error for 3fffffh (assumption).

## Unknowns

- The writers of the slew increments are outside the reconstructed source. At heading 0 a
  positive `slew_ahead` lowers latitude while a positive `slew_sideways` raises longitude;
  whether the control sign convention expects this is not verified.
- The unreferenced double 256.0 at 0x20a73052 and the never-read `ground_clearance` store at
  0x20a73020 have no known purpose.
- The meaning of the G3D `queryGround` flags and optional outputs is reconstructed from
  0x20895d5f; SLEW only reads the elevation output.

## Readable reference

[slew_mode_reference.c](../../src/modules/SLEW/reference/slew_mode_reference.c) describes the
assembler as C. `build.cmd SLEW_reference` links it with the compiled part to
`build/SLEW_reference/SLEW.DLL`. An emulator ran `Update` of retail and of the reference with the same 32000
random frames and simplified callbacks of G3D, SIM1 and UTIL. All calls and the resulting `GLOBAL` were equal.
