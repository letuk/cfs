# FACILITIES airport and navigation database module

FACILITIES.DLL keeps a database of the airports and radio stations in the scenery files. Its dialogs
search this database and move the aircraft to an airport or a position. The retail module is an x86 PE
DLL based at `0x20720000` with module ID 37. Its COFF timestamp is 1998-10-02 22:23:44 UTC. It exports
the 72-byte `ImportTable` (0x20728000) and the 56-byte `Linkage` (0x20728048). Its only resource is the
version block. The module consists of C and one C++ file.

It imports FS6API, GLOBAL, CHAIN, FE (module 18) for the scenery files, FLIGHT, MAIN, NUMERIC and UTIL.

| Directory | Contents |
| --- | --- |
| module | Entry point, tables, interfaces of other modules |
| database | Construction of the database file (`database_builder.c`) and searches in it (`facility_query.cpp`) |
| dialogs | Facility directory, position dialog and airport dialog |
| resources | Version information |

## Interface

| Linkage | Function | Purpose |
| --- | --- | --- |
| +0x18 | `FindFacilities` | Finds all nodes that match a type and a name below or above given names |
| +0x1c | `GetFacilityPath` | Returns the names above a node |
| +0x20 | `ReadFacilityNode` | Returns a copy of a node with its references to the scenery files |
| +0x24 | `ShowAirportDialog` | Selects an airport and a runway |
| +0x28 | `ShowPositionDialog` | Edits the position of the aircraft and the tower, heading and speed |
| +0x2c | `UpdateFacilityDatabase` | Builds the file again if the scenery files have changed |
| +0x30 | `ShowFacilityDirectory` | Lists airports, VORs and NDBs with their data |
| +0x34 | `MoveToPosition` | Moves the aircraft |

The dialogs themselves belong to the dialog module. FACILITIES passes it blocks with values and callbacks.

## Database file

The string 0x9101 of the language resources contains the file name. The file starts with this header:

| Offset | Value |
| --- | --- |
| +0x00 | Size of the file |
| +0x04 | Position of the first node. Equal to the size if there are no nodes |
| +0x08 | Number of scenery files |
| +0x0c | GUIDs of the scenery files, sorted |

The nodes follow. They form a tree of regions, countries, states, cities and facilities. A node has the
positions of its parent, of the next node on the same level and of its first child. Behind the name are
references to all scenery files that contain the facility. Empty names stand for missing levels. Each
airport has a second node beside it, whose name is the airport ID.

`UpdateFacilityDatabase` compares the GUIDs in the file with those of the current scenery files. If they
differ, it collects the names in a tree in memory, writes a temporary file and replaces the database
with it. The progress stays visible for at least four seconds.

Searches use the file through a memory mapping. A priority queue sorts the matches by name.

## Settings

The section `FACILITIES` of the configuration keeps the last selection:

| Key | Purpose |
| --- | --- |
| `REGION`, `COUNTRY`, `STATE`, `CITY` | Last names in the airport dialog |
| `GTL_BUTTON` | Search mode: 0x1000 by name, 0x1001 by ID, 0x1002 by scenery area |
| `ALLOW_GRAY_ERROR_DIALOGS` | Read, but not used |

## Current comparison

The report of 2026-12-31 covers all 132 functions, including the stack probe of the C runtime. 126 have
100% and the average is 98.8%. The three import thunks at 0x207269e0, 0x20726a20 and 0x20726a26 come from
the linker and are not in the report. The other six functions have these differences:

| Function | Match | Difference |
| --- | --- | --- |
| `CollectMatches` (0x20725af0) | 41.1% | Inlined members of the priority queue. Retail keeps the addresses of its members in registers |
| `DeleteMatchQueue` (0x20725930) | 62.8% | The same |
| `QueueMatch` (0x207259b0) | 73.5% | The same |
| `PlaceTowerAtRunway` (0x207238c0) | 87.2% | Order of the floating point additions and the pushes for the next call |
| `HasAncestors` (0x20725ee0) | 90.5% | VC5 keeps another variable on the stack |
| `WriteNodeTable` (0x20724de0) | 98.3% | Order of the operands in one address |

[BOOSTER](BOOSTER.md) has the same priority queue and the same differences. No tested form of the class
gives the retail code.

The build also links the objects without the debug directory into `build/tests/FACILITIES`. This image has
the retail size of 30208 bytes, and 25882 of them are equal. `.idata` is equal. All variables have the
retail addresses. VC5 puts `SiftDown` of the queue directly behind `CollectMatches`, while retail has it
behind `IsStationAhead`. The functions between them therefore lie 96 bytes higher.

```powershell
.venv/Scripts/python scripts/comparison/compare_bytes.py "original/Combat Flight Simulator/modules/FACILITIES.DLL" build/tests/FACILITIES/FACILITIES.DLL build/reports/FACILITIES.json --symbols-from build/FACILITIES/FACILITIES.DLL --file --differences
```

Evidence for the source structure:

- `facility_query.cpp` is C++: it uses `operator new`, an exception frame and a class template. The rest
  shows no sign of C++.
- Nothing refers to some variables between the others. Variables with `unused` in their name stand for them.
- Retail has the string `"FACILITIES"` in front of the other names of the settings. The build has it
  behind `"COUNTRY"`. An array for the name gives the order, but moves `g_searchMode`.
- The order of the two calls in `IsInScope` depends on the declarations in front of it, not on the
  order in the expression.

The module was compared with retail, but not tried in the simulator.

## Retail defects

The reconstruction keeps them.

- `OpenDatabase` goes on without a view of the file and then reads from address 0.
- `UpdateFacilityDatabase` and most searches do not free their lists after an error.
- `RemoveDuplicateFileIds` removes only one of several copies in a row.
- `AddNames` ignores errors of `AddFacility`.
- `GetFacilityPath` sorts a copy of the criteria, but uses the unsorted ones.
- `CopyNamedCriteria` replaces the sorted criteria by the unsorted ones.
- `FindOnPath` loses the name of the previous match if a second one follows.
- `IsStationAhead` converts distances as if they were angles for longitudes near the date line.
- `ReadTowerPosition` tests an uninitialized pointer if the airport has no references.
- `ReadAirportFrequency` does not free the records if it finds the frequency.
- The functions for the text of frequencies write no terminator.
- `ConvertAreaPosition` takes the fraction of the latitude from the wrong bits.
- `PlaceTowerAtRunway` keeps the fraction of the previous latitude of the tower.
- `AcceptAirport` copies an uninitialized position for an unknown search mode.
- Of the four range checks of the position dialog, only the one for the speed rejects the input.
