# ACONTAIN aircraft container module

ACONTAIN.DLL finds the installed aircraft, loads their visual models and draws them. The retail
module is an x86 PE DLL based at `0x20600000` with module ID 23 and the priority 0. Its COFF
timestamp is 1998-10-02 22:23:44 UTC. It exports the 72-byte `ImportTable` (0x20605000) and the
80-byte `Linkage` (0x20605048). Its only resource is the version block. It imports FS6API, GLOBAL,
CHAIN, G2D, G3D, PANELS, UTIL and WINDOW.

| Offset | `Linkage` | Purpose |
| --- | --- | --- |
| +0x18 | `QueueAircraft` | Adds the model to the sorted drawing list of G3D |
| +0x1c | `DrawAircraft` | Draws the model at once |
| +0x20 | `ListAircraft` | Allocates a sorted list of the aircraft within a range of categories |
| +0x24 | `OpenAircraft` | Finds an aircraft by its title or the name of its directory |
| +0x28 | `CloseAircraft` | Frees the model and the data of a container |
| +0x2c | `LoadUserAircraft` | Loads the user's aircraft with its flight model, visual model and panels |
| +0x30 | `UnloadUserAircraft` | Unloads all of these |
| +0x34 | `GetAircraftEntry` | Returns the title, a directory or a file of an aircraft |
| +0x38 | `LoadModel` | Loads the normal or the crashed visual model |
| +0x3c | `UnloadModel` | Unloads the visual model |
| +0x40 | `GetModelState` | Tells which model is loaded |
| +0x44 | `GetModelDrawing` | Returns the scenery commands of the model |
| +0x48 | `ControlPreview` | Opens, updates or closes the rotating aircraft in a dialog |
| +0x4c | `CopyAircraft` | Makes a second container for the same model |

## Aircraft

Each directory below `AIRCRAFT` holds an `aircraft.cfg`. Its sections `[fltsim.0]`, `[fltsim.1]` and
so on describe variations of the aircraft. The names of files, sections and keys are string
resources of the language file.

The values of `model`, `panel`, `sound` and `texture` extend the name of a directory: `model=x`
selects `model.x`, and an empty value selects `model`. The configuration file in this directory can
redirect to another aircraft with the key `Alias` in `[fltsim]`. An aircraft is complete if its .air
file and these four directories exist.

If `LoadUserAircraft` does not find a title, it looks it up in the section `AIRtoCONTAINER` of the main
configuration. This maps the .air files of older versions to titles.

An .air file is a sequence of records, each with an ID, a size and data. The module reads the
records 2 and 3 (description), 0x100 (name of the simulation module) and 0x105 (category).

## Visual models

Models are modules with the extension .mdl. The section `[models]` of `model.cfg` names those for
`NORMAL` and `CRASH`. The model sets the header in the container, which needs the size 0x24 and one of
the IDs `FSIM`, `AAF5` and `CBFS`. The section `[colors]` assigns names such as `DARK_RED` to the colors
`00` to `15`.

## Preview

The preview draws one frame per call. While the drawing reaches the border of the window, the
aircraft moves away. The model computes its parameters from the state of the user's aircraft, so the
module sets a neutral state with extended gear for this call and restores it afterwards.

Dragging with the left button turns the aircraft. The arrow keys and the numeric keypad change its
rotation, 5 stops it, 0 or space resets the attitude, and Del lets the aircraft approach.

## Current comparison

The report of 2026-12-29 covers 34 functions, 33 of them with 100%. `FindColor` differs only in the
address behind the color table, which the debug directory moves by 0x58 bytes.

The build also links the objects without the debug directory into `build/tests/ACONTAIN`. In this
image all 34 functions have the retail bytes at the retail addresses. The sections `.text`, `.data`,
`.idata` and `.reloc` are equal. In the whole file 24 of 15360 bytes differ: the timestamps, the
checksum and the virtual size of `.data`.

```powershell
.venv/Scripts/python scripts/comparison/compare_bytes.py "original/Combat Flight Simulator/modules/ACONTAIN.DLL" build/tests/ACONTAIN/ACONTAIN.DLL build/reports/ACONTAIN.json --symbols-from build/ACONTAIN/ACONTAIN.DLL --file
```

Evidence for the source structure:

- `model_colors.c` is a unit of its own. The color table follows the floating-point constants of
  `aircraft.c`, and the names of the colors follow its last string.
- The empty string behind the variables of `aircraft.c` belongs to `string_list.c`.
- `g_savedBrightness` is volatile. Without this, `ControlPreview` loads it after the pointer to
  GLOBAL. The preview dialogs of MAIN save the time of day in the same way.
- The import order needs the libraries in the order KERNEL32, USER32, GDI32 and MSVCRT, and LINK with
  the CRT from the VC5 CD, as for [COMBATFS](../toolchain.md#linker-runtime).
- The retail `.data` is 11 bytes longer. No code uses this space, so its variables are unknown.

## Retail defects

The reconstruction keeps them.

- `ReadAirRecord` treats a record as large as the buffer as too long. It therefore reads only three
  bytes of the category. This has no effect below 0x1000000.
- `AddAircraftToList` does not reset the category between the variations it skips. A variation without
  this record inherits the category of the one before.
- `LoadUserAircraft` passes the size 0x104 for a buffer of 0x100 bytes.
- If the flight model or the visual model does not load, `LoadUserAircraft` returns without the
  previous aircraft.
- `ControlPreview` keeps the full brightness and the view block if the window does not open.
- `CopyAircraft` copies 0x6c bytes of parameters, whatever size the header of the model states.
