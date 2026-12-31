# Reconstruction workflow

Read [AGENTS.md](../AGENTS.md) before changing reconstructed source.
Use the build and [comparison workflow](building.md) on a clean baseline.
Record the retail binary and entry address on each definition. Label
inferred names and reconstruction-only helpers. Keep original-address
markers in the owning module so that reccmp can resolve them.

Use debug records for names and layout where available. Confirm field
accesses, call sites and calling conventions independently. Keep the
observed object order and compare scores by original address after
changing headers or compiler settings. VC5 can change instruction
scheduling when the visible declarations change. [matching-idioms.md](matching-idioms.md)
lists source forms that fixed such differences.

## Headless analysis

`scripts/analysis/ExportFunctions.java` exports Ghidra decompiler results for analysis;
its output is evidence to review, not reconstructed source. The first script
argument is the output path. Optional second and third arguments restrict the
entry VA range (inclusive start, exclusive end).

```powershell
$env:JAVA_HOME = 'C:/Program Files/Java/jdk-25.0.4.1'
& 'G:/Apps/ghidra_12.1.4_PUBLIC/support/analyzeHeadless.bat' `
  "$PWD/analysis" COMBATFS -process COMBATFS.EXE -noanalysis `
  -scriptPath "$PWD/scripts/analysis" -postScript ExportFunctions.java `
  "$PWD/analysis/functions.c"
```

The local `analysis/COMBATFS` project already contains the analyzed retail
executable. To initialize it on another checkout, create `analysis/` and use
`-import` with the original executable path instead of `-process` and
`-noanalysis`. Reuse this project for subsequent analysis. Ghidra's inferred
signatures and function boundaries need checking against disassembly and
callers, especially for callbacks and exception handlers.

For focused x86 disassembly or raw-data inspection without rerunning Ghidra:

```powershell
.venv/Scripts/python.exe scripts/analysis/inspect_image.py `
  'original/Combat Flight Simulator/COMBATFS.EXE' 0x412a20 0x412da0
.venv/Scripts/python.exe scripts/analysis/inspect_image.py `
  'original/Combat Flight Simulator/COMBATFS.EXE' 0x41c5b0 0x41c5cc --data
```

The start is inclusive and the end exclusive. The script reuses the pinned
reccmp image reader and Capstone dependency, and labels direct IAT operands
with the imported API names.

`disassemble_module.py` writes a listing of all code of a module and the list of its
entries, which it finds through Linkage, calls and pointers. `match_object.py` reads the
list to find the ends of functions. `--functions` adds the entries of a Ghidra export:

```powershell
.venv/Scripts/python.exe scripts/analysis/disassemble_module.py `
  'original/Combat Flight Simulator/modules/UTIL.DLL' analysis/UTIL --functions analysis/UTIL.c
```

`draft_assembler.py` writes a MASM draft of one assembler object. The draft assembles to the
retail bytes and is only the starting point for readable source. It takes the names from the
annotations of the module and the headers. `match_assembler.py` checks the source after each step:

```powershell
.venv/Scripts/python.exe scripts/analysis/draft_assembler.py MAIN `
  --code 0x20942ff0-0x209431b0 --data 0x20950a30-0x20950a80
```
