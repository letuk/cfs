# Project layout

Each retail binary owns one source tree, a makefile, an output directory
and a reccmp target. Source groups follow subsystem ownership. The file
and directory names are reconstructions unless supported by build evidence.

| Area | Responsibility |
| --- | --- |
| [include/fs6](../include/fs6) | Shared x86 data layouts, callback signatures and compile-time ABI checks |
| [src/COMBATFS](../src/COMBATFS) | Host application, built-in API implementation, loader and private services |
| [src/sim/SIM1](../src/sim/SIM1) | Simulation module, flight dynamics, engine and fuel models |
| [src/modules/MAIN](../src/modules/MAIN) | Menu commands, settings dialogs, clock, weather, logbook and navigation radios |
| [src/modules/FE](../src/modules/FE) | Scenery database, station and facility search, boosters, texture files and the scenery library dialogs. MASM and C source |
| [src/modules/NUMERIC](../src/modules/NUMERIC) | Conversion between values and text. MASM and C source |
| [src/modules/FLIGHT](../src/modules/FLIGHT) | Flight files, their dialogs and the conversion of old situation files |
| [src/modules/UTIL](../src/modules/UTIL) | Positions, dialog fields, profile variables, file lists, messages and compression. MASM and C source |
| [src/modules/BOOSTER](../src/modules/BOOSTER) | Hard disk cache for the scenery files of a CD-ROM |
| [src/modules/CHAIN](../src/modules/CHAIN) | Event chains and asynchronous calls. C and C++ source |
| [src/modules/WINMSG](../src/modules/WINMSG) | Window with text messages. C source |
| [src/modules/ACONTAIN](../src/modules/ACONTAIN) | Installed aircraft, their visual models and the preview in dialogs. C source |
| [src/modules/ADVDRV](../src/modules/ADVDRV) | Interpreter for adventures, lessons and challenges. C source |
| [src/modules/ANALYSIS](../src/modules/ANALYSIS) | Recording and graphs of landings, courses and maneuvers. MASM and C source |
| [src/modules/BGL_EDIT](../src/modules/BGL_EDIT) | Layout tool for objects, runways and buildings in scenery files |
| [src/modules/FACILITIES](../src/modules/FACILITIES) | Database of airports and radio stations and the dialogs for it. C and C++ source |
| [src/modules/SYM_MAPPER](../src/modules/SYM_MAPPER) | Map window with grid and airports. C and MASM source |
| [src/modules/GLOBAL](../src/modules/GLOBAL) | Shared state of all modules with its initial values. C source |
| [src/modules/LANDME](../src/modules/LANDME) | Automatic landing. MASM and C source |
| [src/modules/SLEW](../src/modules/SLEW) | Slew mode. MASM and C source |
| [src/modules/REALITY](../src/modules/REALITY) | Crashes, failures of instruments and the crash dialog. MASM and C source |
| [src/modules/WEATHERM](../src/modules/WEATHERM) | Global and local weather, weather blocks and the weather parts of flight files. MASM and C source |
| [src/gauges/BF109e](../src/gauges/BF109e) | Instruments of the Bf 109 E panel |
| [src/gauges/FW190a](../src/gauges/FW190a) | Instruments of the Fw 190 A panel |
| [src/gauges/P47d](../src/gauges/P47d) | Instruments of the P-47 D panel |
| [src/gauges/P51d](../src/gauges/P51d) | Instruments of the P-51 D panel |
| [src/gauges/common](../src/gauges/common) | Parts that all gauge modules share |
| [scripts/build](../scripts/build) | VC5 environment, module makefiles and dependency scanning |
| [scripts/analysis](../scripts/analysis) | Ghidra export, PDB extraction, PE inspection and library identification |
| [scripts/comparison](../scripts/comparison) | Annotation audits, byte comparison and single-unit matching |

## ABI boundary

Include `<fs6/fs6link.h>` for the six-word FS6LINK prefix, DLGTBL and
ModuleImport. Include `<fs6/fs6api.h>` for the complete 864-byte FS6API
table. The host supplies the function pointers at runtime. The SDK has
no library or startup code. Compile clients for x86 with VC5 /Gz. Public
headers can depend on the platform SDK and other public headers only.

The host owns the [table initializer](../src/COMBATFS/modules/builtin_api.cpp)
and the [module registry](../src/COMBATFS/modules/modules.h). RecordArray
and loader bookkeeping remain private. Provider headers retain declaration
sets where they affect VC5 scheduling. SIM1 uses the PDB-derived GLOBAL
layout to check the offsets of its partial state view.

`<fs6/module_calls.inc>` has the MASM macros for calls of other modules, which FE,
NUMERIC, UTIL, ANALYSIS, SYM_MAPPER, LANDME, SLEW and REALITY share.

`<fs6/gauges.h>` describes the elements, headers and services that gauge modules share with
PANELS.DLL.

Place private headers next to their sources. Use quoted local includes within
a subsystem and module-relative includes such as `"memory/record_array.h"`
across subsystems. Never reach into another binary's private source tree.

## Adding a module

1. Place the original under `original/Combat Flight Simulator/` in its
   installation location. Record the filename, SHA-256 and module source
   root in [reccmp-project.yml](../reccmp-project.yml).
2. Add sources under `src/` in the corresponding module directory.
   Retain path evidence in the module notes. Share only verified interfaces.
3. Create a makefile in `scripts/build/` following SIM1.mak. Set SOURCE
   relative to the module output directory. List one object per line in
   link order. Each compiled unit needs a unique stem within its module.
4. Register the target in [build.cmd](../build.cmd). The report takes it from
   reccmp-project.yml. Document results in `docs/modules/`.
5. Check the focused build, the default build and the before/after scores
   of all existing modules. Verify shared ABI changes in both C and C++.
