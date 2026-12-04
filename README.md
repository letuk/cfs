# Combat Flight Simulator decompilation project

The first target is `COMBATFS.EXE` from Microsoft Combat Flight Simulator version
1.0.5020. The expected retail executable hash is recorded in
`reccmp-project.yml`. Keep the original installation under
`original/Combat Flight Simulator/` and put reconstructed C and C++ in `src/`.

## Toolchain

The original is an x86 PE32 GUI executable with PE linker version 5.0, image base
`0x00400000`, subsystem version 4.0, and a COFF timestamp of 1998-10-02 22:03:46
UTC. Its imports include `MSVCRT.dll` and `MFC42.DLL`. It has no Rich header or
PE debug directory. The supplied `VCPP-5.00.iso` contains Visual C++ 5.0
compiler `11.00.7022` and linker `5.00.7022`. A build with these tools reproduces
the PE linker version and gives reccmp a comparable CRT startup routine at
original VA `0x004188D0`. Visual C++ 5.0 is the working toolchain. The exact
original compiler and service pack revision remain unverified.

`build.cmd` uses `/MD` for the DLL CRT, `/Z7` and `/DEBUG` to produce the PDB
used by reccmp, and `/O2` as a starting optimization setting. The initial
`WinMain` is a scaffold. In the original, the CRT startup call at `0x00418A21`
targets the likely game `WinMain` at `0x00418AD0`.

## Local setup

From the project directory, create the virtual environment and install the
pinned reccmp release. This setup was verified with Python 3.14 and `uv`.

```powershell
uv venv --python 3.14
uv pip install -r requirements.txt
```

With the supplied ISO at `tools/VCPP-5.00.iso`, extract the compiler, linker,
headers, libraries, and their runtime dependencies. The media layout is
preserved under `tools/vc5/`.

```powershell
New-Item -ItemType Directory -Force tools/vc5 | Out-Null
tar -xf tools/VCPP-5.00.iso -C tools/vc5 DEVSTUDIO/VC/BIN DEVSTUDIO/VC/INCLUDE DEVSTUDIO/VC/LIB DEVSTUDIO/SHAREDIDE/BIN/MSPDB50.DLL DEVSTUDIO/SHAREDIDE/BIN/MSDIS100.DLL DEVSTUDIO/VC/REDIST/MSVCP50.DLL
```

## Build and compare

```powershell
.\build.cmd
if ($LASTEXITCODE -eq 0) { .\report.ps1 }
```

The build produces `build/COMBATFS.EXE`, `build/COMBATFS.pdb`, and a linker map.
The report command discovers the original and the build artifacts and writes
`build/COMBATFS.html` and `build/COMBATFS.json`. Open the HTML report to inspect
function matches and assembly diffs. The initial report has one automatic match,
`_WinMainCRTStartup`, at 87.22% similarity. The percentages describe the
comparison set accumulated so far. Overall coverage requires a verified count
of original functions.

For each reconstructed function, add the verified original address comment
required by `AGENTS.md` and the adjacent reccmp marker with the same virtual
address. Add any new translation units to the compile and link commands in
`build.cmd`. Ghidra headless analysis
is available through `G:\Apps\ghidra_12.1.4_PUBLIC\support\analyzeHeadless.bat`.
Use `analysis/` for local analysis databases.
