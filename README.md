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

Open `build/reports/index.html` for an overview of all targets. It links to the
function matches and assembly differences of each one.
The targets are COMBATFS, SIM1, MAIN, FE, NUMERIC, FLIGHT, UTIL, BOOSTER,
CHAIN, WINMSG, ACONTAIN, ADVDRV, ANALYSIS, BGL_EDIT, FACILITIES, SYM_MAPPER, GLOBAL, LANDME, SLEW, REALITY, WEATHERM, BF109E, FW190A, P47D and P51D.

## Project guide

- [Builds and reports](docs/building.md)
- [Project layout and shared FS6 SDK](docs/architecture.md)
- [Source reconstruction and Ghidra](docs/reconstruction.md)
- [Source forms that match VC5 output](docs/matching-idioms.md)
- [COMBATFS host and module services](docs/modules/COMBATFS.md)
- [SIM1 flight dynamics](docs/modules/SIM1.md)
- [MAIN command and dialog module](docs/modules/MAIN.md)
- [FE scenery database and library module](docs/modules/FE.md)
- [NUMERIC text conversion module](docs/modules/NUMERIC.md)
- [FLIGHT saved flight module](docs/modules/FLIGHT.md)
- [UTIL utility module](docs/modules/UTIL.md)
- [BOOSTER scenery cache module](docs/modules/BOOSTER.md)
- [CHAIN event module](docs/modules/CHAIN.md)
- [WINMSG message window module](docs/modules/WINMSG.md)
- [ACONTAIN aircraft container module](docs/modules/ACONTAIN.md)
- [ADVDRV adventure module](docs/modules/ADVDRV.md)
- [ANALYSIS flight analysis module](docs/modules/ANALYSIS.md)
- [BGL_EDIT scenery layout module](docs/modules/BGL_EDIT.md)
- [FACILITIES airport and navigation database module](docs/modules/FACILITIES.md)
- [SYM_MAPPER map module](docs/modules/SYM_MAPPER.md)
- [GLOBAL shared state module](docs/modules/GLOBAL.md)
- [LANDME automatic landing module](docs/modules/LANDME.md)
- [SLEW slew mode module](docs/modules/SLEW.md)
- [REALITY crash and failure module](docs/modules/REALITY.md)
- [WEATHERM weather module](docs/modules/WEATHERM.md)
- [Gauge modules](docs/modules/GAUGES.md)
