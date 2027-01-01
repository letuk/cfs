# Build and comparison

Follow [toolchain setup](toolchain.md) first. Run commands from the
repository root in PowerShell. Keep the retail images at these paths under
`original/Combat Flight Simulator/`: `COMBATFS.EXE`, `sim/SIM1.sim`,
`modules/MAIN.DLL`, `modules/FE.DLL`, `modules/NUMERIC.DLL`,
`modules/FLIGHT.DLL`, `modules/UTIL.DLL`, `modules/BOOSTER.DLL`, `modules/CHAIN.DLL`,
`modules/WINMSG.DLL`, `modules/ACONTAIN.DLL`, `modules/ADVDRV.DLL`, `modules/ANALYSIS.DLL`, `modules/BGL_EDIT.DLL`, `modules/FACILITIES.DLL`, `modules/SYM_MAPPER.DLL`, `modules/GLOBAL.DLL`, `modules/LANDME.DLL`, `modules/SLEW.DLL`, `modules/REALITY.DLL`, `modules/WEATHERM.DLL`, `gauges/BF109e.gau`, `gauges/FW190a.gau`, `gauges/P47d.gau` and `gauges/P51d.gau`.

| Command | Effect |
| --- | --- |
| `.\build.cmd` | Incrementally build all targets |
| `.\build.cmd COMBATFS` | Build only the host |
| `.\build.cmd SIM1` | Build only the simulator module |
| `.\build.cmd MAIN` | Build only the command and dialog module |
| `.\build.cmd MAIN_reference` | Build MAIN with the [C and C++ version](modules/MAIN.md#readable-reference) of its assembler part |
| `.\build.cmd FE` | Build only the scenery database module |
| `.\build.cmd FE_reference` | Build FE with the [C++ version](modules/FE.md#readable-reference) of its assembler part |
| `.\build.cmd NUMERIC` | Build only the text conversion module |
| `.\build.cmd NUMERIC_reference` | Build NUMERIC with the [C++ version](modules/NUMERIC.md#readable-reference) of its assembler part |
| `.\build.cmd FLIGHT` | Build only the saved flight module |
| `.\build.cmd UTIL` | Build only the utility module |
| `.\build.cmd UTIL_reference` | Build UTIL with the [C++ version](modules/UTIL.md#readable-reference) of its assembler part |
| `.\build.cmd BOOSTER` | Build only the scenery cache module |
| `.\build.cmd CHAIN` | Build only the event module |
| `.\build.cmd WINMSG` | Build only the message window module |
| `.\build.cmd ACONTAIN` | Build only the aircraft container module |
| `.\build.cmd ADVDRV` | Build only the adventure module |
| `.\build.cmd ANALYSIS` | Build only the flight analysis module |
| `.\build.cmd BGL_EDIT` | Build only the scenery layout module |
| `.\build.cmd FACILITIES` | Build only the airport database module |
| `.\build.cmd SYM_MAPPER` | Build only the map module |
| `.\build.cmd GLOBAL` | Build only the module with the shared state |
| `.\build.cmd LANDME` | Build only the automatic landing module |
| `.\build.cmd SLEW` | Build only the slew mode module |
| `.\build.cmd REALITY` | Build only the crash and failure module |
| `.\build.cmd WEATHERM` | Build only the weather module |
| `.\build.cmd ANALYSIS_reference` | Build ANALYSIS with the [C++ version](modules/ANALYSIS.md#readable-reference) of its assembler part |
| `.\build.cmd SYM_MAPPER_reference` | Build SYM_MAPPER with the [C version](modules/SYM_MAPPER.md#readable-reference) of its assembler part |
| `.\build.cmd LANDME_reference` | Build LANDME with the [C version](modules/LANDME.md#readable-reference) of its assembler part |
| `.\build.cmd SLEW_reference` | Build SLEW with the [C version](modules/SLEW.md#readable-reference) of its assembler part |
| `.\build.cmd REALITY_reference` | Build REALITY with the [C version](modules/REALITY.md#readable-reference) of its assembler part |
| `.\build.cmd WEATHERM_reference` | Build WEATHERM with the [C version](modules/WEATHERM.md#readable-reference) of its assembler part |
| `.\build.cmd BF109E` | Build only the gauges of the Bf 109 E. FW190A, P47D and P51D work the same way |
| `.\build.cmd clean` | Remove the contents of build, including reports |
| `.\build.cmd rebuild` | Clean and build all targets |
| `.\report.ps1` | Compare all targets and write the overview |
| `.\report.ps1 -Target SIM1,FE` | Compare only these targets and update the overview |

`report.ps1` has no reports for MAIN_reference, FE_reference,
NUMERIC_reference, UTIL_reference, ANALYSIS_reference, SYM_MAPPER_reference,
LANDME_reference, SLEW_reference, REALITY_reference and WEATHERM_reference.

Each module builds in `build/<target>/` using the pinned Python environment
and VC5 NMAKE. The dependency scanner follows project includes and generates
`dependencies.mak` there. Objects, image, PDB and linker map are isolated by
target. Makefile and environment changes invalidate the module's objects.
Use rebuild after replacing the toolchain or changing SDK installation paths.
Compiler and linker options are uniform within each module. Keep changes in
the module-wide settings; do not introduce translation-unit-specific flags.

COMBATFS also builds a private [CRT archive](toolchain.md#combatfs-library-and-linker-settings)
from the VC5 media. Its order file uses `*directplay_storage.obj` to place
the compiler-generated local functions together. The final entries order
import thunks and CRT code. The separate imports response file controls IAT order.

`build/reports/index.html` lists all targets with their scores and links to
`<target>.html` with the assembly differences. `OVERVIEW.md` has the same table
as text, `<target>.json` the data and `<target>.log` the output of reccmp.
The targets come from [reccmp-project.yml](../reccmp-project.yml).
Scores measure the discovered comparison set. Check individual matches at
the original addresses when reviewing a change. The reports do not measure
the fraction of the full binary reconstructed.

To check literal bytes after generating the reports, run the following
commands against the same build. Append `--list` to print matching address
pairs, lengths and names.
Use `--differences` to list nonidentical spans with the differing-byte count,
rebuilt span length and first differing offset. These counts include address
operands; they do not distinguish relocation differences from code changes.

```powershell
.venv/Scripts/python scripts/comparison/compare_bytes.py "original/Combat Flight Simulator/COMBATFS.EXE" build/COMBATFS/COMBATFS.EXE build/reports/COMBATFS.json --globals src/COMBATFS --imports --resources --range 0x41b020 0x41bc80 --range 0x41bc80 0x41bfe0 --range 0x41bfe0 0x41c7a8
.venv/Scripts/python scripts/comparison/compare_bytes.py "original/Combat Flight Simulator/sim/SIM1.sim" build/SIM1/SIM1.sim build/reports/SIM1.json
```

COMBATFS, ACONTAIN, ADVDRV, ANALYSIS, BGL_EDIT, FACILITIES, SYM_MAPPER, GLOBAL, LANDME, SLEW and REALITY also link the same objects without the debug directory into
`build/tests/<target>`. Use this image for retail data addresses and raw
byte counts. The command below checks that the code sections and symbols
in both maps agree before using the PDB build's addresses and sizes.
Normalized scores always refer to the reccmp build.

Append `--file` for the whole-file count including PE headers, section
alignment and trailing bytes. The denominator is the larger file size.
Individual section counts compare the original physical file ranges at
the same offsets in both files. This exposes layout shifts even when the
virtual addresses match.

Append `--entry-ranges` to list differing intervals across the entire
`.text` section. This requires identical section addresses and virtual
sizes and aligned function entries. Each interval includes all bytes up to
the next distinct entry or the section end, including any padding or
unreported code. This also covers entries without PDB lengths. A prefix
before the first entry counts as a separate interval if present.

```powershell
.venv/Scripts/python scripts/comparison/compare_bytes.py "original/Combat Flight Simulator/COMBATFS.EXE" build/tests/COMBATFS/COMBATFS.EXE build/reports/COMBATFS.json --imports --resources --range 0x41b020 0x41bc80 --range 0x41bc80 0x41bfe0 --range 0x41bfe0 0x41c7a8 --symbols-from build/COMBATFS/COMBATFS.EXE --range 0x419000 0x41a8e8 --range 0x401000 0x418b52
```

The script compares the rebuilt PDB length at each pair of entry addresses,
including absolute operands and relative call displacements. A matching span
does not independently establish the retail function end. Entries without
a known rebuilt size are counted separately. See the [compiler comparison](toolchain.md#matching-settings).

`--resources` compares the bytes of each PE resource by type, name and
language. It reports matching RVAs and code pages separately. Use
`--range 0x423000 0x426050` to check the full resource directory range
of the COMBATFS comparison link, including the directory structures.

`--imports` checks the DLL and symbol name or ordinal at each import address.
For each distinct DLL and symbol name it also compares the two-byte hint
and the RVA of the hint/name record through the import lookup table.
Ordinal imports have no hint/name record and count only in the slot check.
The loader can resolve the same imports even when hint/name records have
different offsets on disk. Add `--range 0x421000 0x422e4e` to compare
the entire COMBATFS import section through the last hint/name record.
Each `--range` checks literal bytes at the same
addresses in both images, up to the exclusive end. The middle range above
is the FS6API table. Its function pointers depend on the code layout.

`--globals` checks the addresses of annotated `g_` definitions in C and C++
source files against public symbols in the VC5 map beside the rebuilt image.
The report filename stem identifies the module in the GLOBAL markers.
The output lists the original VA first and counts missing names separately.
This check measures placement only. It cannot verify types or object sizes.

### Comparing single units

`scripts/comparison/match_object.py` compiles individual source files with the
module's options in a temporary directory and compares every annotated function
with the retail image. It needs no link, so it works while a module is
incomplete. MATCH means equal instructions and consistent operands, OPERANDS
equal instructions with at least one contradictory operand, and DIFF different
instructions.
`--diff` prints the differences, `--function` selects one function and `--data`
checks initialized globals. Run it with `--help` for all options. The reccmp
report remains the reference for scores.

`scripts/comparison/match_assembler.py` does the same for one assembler source. It
compares all code and initialized data bytes, with addresses resolved through the
annotations, and reports IDENTICAL or the differing ranges:

```powershell
.venv/Scripts/python scripts/comparison/match_assembler.py NUMERIC src/modules/NUMERIC/parsing/value_parser.asm
```

### COMBATFS link order

`scripts/build/COMBATFS.order` lists public functions in retail entry order.
VC5 adds the leading underscore for C names. Use the decorated spelling in
the linker map for C++ names. Update this list when renaming functions and
check for LNK4037 warnings. VC5 cannot place the local CRT initializers by
name. The MFC startup code uses `.early$a` and `.early$b` merged into
`.text`. Check the local initializer addresses at 0x00401000 and 0x004010b0
separately in the map.

`COMBATFS.common` lists tentative C definitions in desired address order.
Keep each definition on one line in the storage files named by `COMMON_UNITS`.
These files accept quoted includes, line comments and simple uninitialized
definitions. The dependency scanner generates a separate `common_*.c` file
under `build/COMBATFS` for each definition and lists the objects in reverse
order. All use the module's normal compiler options. VC5 LINK then allocates
these symbols after regular zero-initialized data with size-dependent
alignment. Naming them in `/ORDER` moved them ahead of that data in tests.
The split is a reconstruction technique. The retail object boundaries are
unknown. ADVDRV, ANALYSIS and BGL_EDIT use the same method with `ADVDRV.common`, `ANALYSIS.common` and `BGL_EDIT.common`.

`COMBATFS.order` ends at `__CxxFrameHandler`. VC5 resolves the legacy
`strcmpi` and `strupr` names through `OLDNAMES.LIB` before searching the
private CRT archive. This places the next two import jumps at 0x004188c0
and 0x004188c6. Ordering those jumps explicitly placed both ten bytes early.

`COMBATFS.imports.rsp` requests `__IMPORT_DESCRIPTOR_MSVCRT` before
`_WinMainCRTStartup` to place the DLL name after 20 CRT hint/name records
in `.idata`, as in retail. It requests `_WinMainCRTStartup` before the DLL on-exit
helper and `__setdefaultprecision` before the control-word import. The
positions of these two archive requests determine the code order after
`__CxxFrameHandler`. The file also requests 327 of the 329 imports. The CRT and
MFC startup objects pull in `GetStartupInfoA` and `AfxWinMain` later.
The request order compensates for the linker's ordering of import
contributions. It depends on the library order, linker revision and
[linker runtime](toolchain.md#linker-runtime). The original
link command is unknown. Check the import count and addresses after changing
libraries, including any new references. The explicit requests can retain
an import even when no compiled function references it.

Keep handwritten work outside `build/`, since cleaning removes everything
there. Reusable tools belong in `scripts/`. One-off matching experiments
belong in `analysis/experiments/<target>/`, which Git ignores, and may write
their output to `build/`. Cleaning leaves the original
installation, analysis databases, toolchain and virtual environment intact.
The local reccmp paths are regenerated by report.ps1.
