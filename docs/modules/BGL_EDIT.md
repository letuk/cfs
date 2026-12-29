# BGL_EDIT scenery layout module

BGL_EDIT.DLL is the layout tool. With it the user places library objects, runways and buildings in a
scenery file while the simulator runs. The retail module is an x86 PE DLL based at `0x206a0000` with
module ID 41. Its COFF timestamp is 1998-10-02 22:23:44 UTC. It exports the 72-byte `ImportTable`
(0x206ab000) and the 32-byte `Linkage` (0x206ab0a8). Its resources are seven dialogs and the version
block. The module consists of C only.

It imports FS6API, GLOBAL, CHAIN, the module 18 (FE) for the library objects, the module 14 (G3D) for
drawing, NUMERIC, UTIL and the module 10 (WINDOW). `Linkage` has one function, `Unused18`, which is empty.

| Directory | Contents |
| --- | --- |
| module | Entry point, tables, interfaces of other modules, constants |
| tool | Start and end of editing, library objects, writing of new objects |
| dialogs | Dialogs and the list of the objects in the file |
| scenery | Commands of scenery files and the templates of new objects |
| export | Scenery source, object groups, radii |
| resources | Dialog scripts and version information |

## Activation

The tool is off in the retail configuration. `Scenery_Edit_Enable=1` in the section `LAYOUT_TOOL` of
the configuration adds it to the World menu.

| Key | Purpose |
| --- | --- |
| `Scenery_Edit_Enable` | Adds the menu item |
| `Scenery_Edit_Add`, `Scenery_Edit_Delete` | Confirmations |
| `Scenery_Categories` | Categories in the list of objects. -1 selects all |
| `Scenery_Edit_File` | File of the last session. Missing if the tool starts without a file |

`SCENERY\Layout_Tool_Group.CFG` contains the groups. A group has a title and up to 1000 objects
relative to its origin.

## Scenery files

The tool edits only the object part of a file, which the header addresses at +0x3a. Objects are
grouped by bands of latitude. Each object is a record of up to 255 bytes with a position and commands.
`ReadPlacedObjects` finds the objects by the pattern of commands that the tool itself writes. Other
objects stay in the file, but do not appear in the list.

Before the first change of a file and before new radii are set, the tool copies the file to a backup
with another extension. `WriteScenerySource` writes the object part as assembler source.

## Current comparison

The report of 2026-12-29 covers all 80 functions. 78 have 100%. The other two do the same as retail:

| Function | Match | Difference |
| --- | --- | --- |
| `ReadPlacedObjects` (0x206a6540) | 91.7% | VC5 joins the equal ends of two cases, which are separate in retail. The function is 80 bytes shorter |
| `ShowPosition` (0x206a1560) | 98.2% | Retail reserves 4 more bytes on the stack, which it never uses |

`ReadPlacedObjects` gets the retail size if one of the two cases stores the offsets in another order,
but retail stores them in the same order in all cases. The source therefore keeps the common order.

The build also links the objects without the debug directory into `build/tests/BGL_EDIT`. This image
has the retail size of 64512 bytes. `.data` and `.idata` are equal, and `.rdata` and `.rsrc` differ
only in timestamps. All variables have the retail addresses. The functions behind `ReadPlacedObjects`
lie 80 bytes lower, which changes the calls to them and `.reloc`.

```powershell
.venv/Scripts/python scripts/comparison/compare_bytes.py "original/Combat Flight Simulator/modules/BGL_EDIT.DLL" build/tests/BGL_EDIT/BGL_EDIT.DLL build/reports/BGL_EDIT.json --symbols-from build/BGL_EDIT/BGL_EDIT.DLL --file --differences
```

Evidence for the source structure:

- Many literals have a second zero at the end in retail, for example `"ADD\0"`. The length of the
  copies and the gaps between the strings show it.
- The variables from 0x206ae64c have no initial value in the source. `shared_state.c` defines them and
  `BGL_EDIT.common` sets their order. The variables in front of them are set to zero explicitly.
- Nothing refers to the 8 bytes at 0x206ae644. Two unused variables stand for them.
- `scenery_source.c` only matches with more declarations in front of the functions. It includes
  `<io.h>` for this. The original header is unknown.

The module was compared with retail, but not tried in the simulator.

## Retail defects

The reconstruction keeps them.

- `EditObjectDialogProc` has no `break` after the deletion of an object.
- `BuildingDialogProc` reads the height of the top twice.
- `FillGroupList` and `FindFreeGroup` ignore the result of `memory_compare`.
- `DeletePlacedObject` copies to the record instead of the band if it removes a band.
- A library object without rotation clears the wrong word at +0x3c and leaves +0x30 uninitialized.
- A building with rotation takes the position and the values of the previous one, unless it comes from a group.
- `AddObjectsToTemplates` shifts a 16-bit fraction by 16 and thus loses it. It also compares the wrong
  values for the borrow of the longitude.
- `AddGroupToScenery` places an object even if it did not find it in the library.
- `WriteScenerySource` never ends on an unknown command or record and uses the number of bands before
  it is set. Its search for object codes reads one entry behind the table.
- `UpdateRadii` leaves the file open if nothing changes.
