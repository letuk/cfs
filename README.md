# Combat Flight Simulator reconstruction

This project reconstructs Microsoft Combat Flight Simulator 1.0.5020
with the Visual C++ 5.0 toolchain. The comparison binaries are incomplete.
Keep the retail installation under `original/Combat Flight Simulator/`.

## Quick start

Complete the [toolchain setup](docs/toolchain.md), then run these commands
from the repository root in PowerShell.

```powershell
.\build.cmd
if ($LASTEXITCODE -eq 0) { .\report.ps1 }
```

Open `build/reports/<target>.html` to inspect function matches and assembly
differences. The targets are COMBATFS, SIM1, MAIN, FE,
NUMERIC, FLIGHT, UTIL and BF109E.

## Project guide

- [Builds and reports](docs/building.md)
- [Project layout and shared FS6 SDK](docs/architecture.md)
- [Source reconstruction and Ghidra](docs/reconstruction.md)
- [COMBATFS host and module services](docs/modules/COMBATFS.md)
- [SIM1 flight dynamics](docs/modules/SIM1.md)
- [MAIN command and dialog module](docs/modules/MAIN.md)
- [FE scenery database and library module](docs/modules/FE.md)
- [NUMERIC text conversion module](docs/modules/NUMERIC.md)
- [FLIGHT saved flight module](docs/modules/FLIGHT.md)
- [UTIL utility module](docs/modules/UTIL.md)
- [BF109E gauge module](docs/modules/BF109E.md)
