# GLOBAL shared state module

GLOBAL.DLL holds the state that all modules share. The retail module is an x86 PE DLL based at
`0x20910000` with module ID 2. Its COFF timestamp is 1998-10-02 22:23:44 UTC. It exports the 24-byte
`ImportTable` (0x20914318) and the 4888-byte `Linkage` (0x20913000). Its only resource is the version
block. It lists FS6API and itself as imports, but uses neither.

`Linkage` is the structure `GLOBAL` of [global.h](../../include/fs6/global.h). It begins with the header of
every module table, and the state follows instead of functions. Other modules read and write the members
through their import of module 2. The only function in the table is the empty `ModuleInit`, which is also
the `ModuleDeinit`.

| File | Contents |
| --- | --- |
| module/entry.c | Entry point |
| module/global_state.c | Initial values of the state, import table, `ModuleInit` |
| resources/global.rc | Version information |

## Initial values

`global_state.c` lists all members in the order of `global.h`, because VC5 has no designated initializers.
The comments give a meaning only if another module confirms it. Some examples:

| Members | Initial value |
| --- | --- |
| `clock_hour`, `sysclock_check` | Noon, until MAIN takes over the time of the system |
| `com_freq`, `nav1_freq`, `nav2_freq` | 124.85, 110.50 and 113.90 MHz |
| `average_temp_pres` and the other weather areas | 20 °C on the ground, 1013 millibars, no further layers |
| `average_visib` and the other visibilities | 20.12 miles |
| `sim_speed` | Normal speed |
| `realism` | Easy flight model, unlimited fuel and ammunition, strongest weapons |

Unknown are the meanings of `regen_flg`, `c_texture`, `image_complexity_cycl`, `version_ident` and the first
bit of `get_vor`, the units of `prop_length` and `oil_amount`, the assignment of the colors of the
scenery, and the reason for the digits in the DME readouts. All padding bytes and unused members are zero.

`sound_check` starts with 2, while MAIN resets the setting `SOUND` to 1.

## Current comparison

The report of 2026-12-31 covers both functions with 100%.

The build also links the objects without the debug directory into `build/tests/GLOBAL`. In this image all
functions and variables have the retail addresses. The sections `.text`, `.data`, `.idata` and `.reloc` are
equal. In the whole file 22 of 9216 bytes differ: five timestamps and the checksum.

```powershell
.venv/Scripts/python scripts/comparison/compare_bytes.py "original/Combat Flight Simulator/modules/GLOBAL.DLL" build/tests/GLOBAL/GLOBAL.DLL build/reports/GLOBAL.json --symbols-from build/GLOBAL/GLOBAL.DLL --file --differences
```

Retail calls `DisableThreadLibraryCalls` through a jump of the import library and not through the import
slot. The module is therefore compiled with `/D_KERNEL32_`, which removes the import declaration from the
Windows headers.
