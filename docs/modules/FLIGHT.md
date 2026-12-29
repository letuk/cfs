# FLIGHT saved flight module

FLIGHT.DLL loads and saves flights, shows the dialogs for creating, saving and
selecting them and converts the binary situation files of earlier versions. The
retail module is an x86 PE DLL based at `0x20750000` with module ID 44. Its COFF
timestamp is 1998-10-02 22:23:44 UTC. It has no resources. It exports the 88-byte
`ImportTable` (0x2075b000) and the 96-byte `Linkage` (0x2075b058).

| Import | Module | Used for |
| --- | --- | --- |
| 1 | FS6API | Files, strings, dialogs, events |
| 2 | GLOBAL | Simulator state, the storage of most variables |
| 23 | ACONTAIN | Loading an aircraft by title and reading its title |
| 4 | CHAIN | Events while loading and after saving |
| 16 | CONTROLS | Updates after the control positions and frequencies were loaded |
| 37 | FACILITIES | Airport selection |
| 3 | MAIN | Clock, weather and aircraft dialogs, time zone |
| 17 | NUMERIC | Values as text |
| 20 | UTIL | Tables of variables in private profile files, flight lists, messages |
| 27 | WEATHER | Creating the weather after a flight was loaded |

`Linkage` offers the dialogs from +0x18, loading and saving of flights from +0x28 and
the transfer of variables from +0x44. [linkage.h](../../src/modules/FLIGHT/module/linkage.h)
lists all slots.

## Current comparison

The report of 2026-12-29 covers all 101 functions, each with 100%. The only other known
entry is the import jump `_ftol` at 0x207592d0.

The code has the same size as retail and differs only in addresses. The initialized
data up to 0x2075d880 is identical except for the addresses of four variables, and the
relocation entries are identical. Remaining differences:

- The linker places the uninitialized variables from 0x2075d880 in another order. It
  depends on their original names.
- The constants in .rdata and the import table are ordered differently.

| Directory | Contents |
| --- | --- |
| module | Entry point, tables, startup, interfaces of the imported modules |
| dialogs | Create, save and select dialogs |
| conversion | Situation files of earlier versions |
| flights | Flight files, their sections and titles |

File and directory names are reconstructions.

## Source layout

The order of the data shows some limits of the original objects:

- The name tables of the converter (0x2075b0d8) are followed by all strings of the
  functions from 0x207525b0 to 0x20758310 in the order of their use. The converter was
  one source file. `ConvertAdfFrequency` also gets the retail registers only together
  with the declarations of the converter.
- The tables of the flight sections (0x2075ca90) come after the format string of
  `ConvertApplicationVersion`. They are in an object after the functions,
  `flight_variables.c`.
- `FlightOverride` (0x2075d868) comes after the strings of `flight_titles.c`, so the
  last object defines it.

## Flight files

A flight is a private profile file. Each section has a table of `FlightVariable`
entries with the name, storage, format and conversion of a value. UTIL reads and
writes them. `LoadVariables` takes a section from the file `FlightOverride` if it
exists there, and values missing in it from the flight.

`LoadFlight` and `SaveFlight` process the sections in
[flight_sections.c](../../src/modules/FLIGHT/flights/flight_sections.c) and post events
so that other modules can transfer sections of their own. The section [Plane] stores pitch,
bank and heading in degrees. The simulator keeps them as fractions of a turn in 32 bits.

## Situation files

At startup the module searches the folders for situations, challenges,
adventures, lessons and pilots and converts each situation that has no flight file yet. A
situation is a sequence of records with a type and a size, see
[situation_file.h](../../src/modules/FLIGHT/conversion/situation_file.h). The names of
the record types are derived from the entries that the converter writes.

## Behavior kept from retail

- `ConvertPanels` compares the size of the whole situation with the size of one panel
  record. Panels are therefore not converted.
- The converter looks up the records 0x25, 0x5a and 0x384 without using the result.
- `RenameFlightTitle` and `UpdateFlightDescription` are stubs. They do not write the new
  title or description to the flight file.
- `CreateFlightDialog::time` is not initialized before the dialog is shown.
- Some meanings are open, among them the arguments of the CONTROLS functions and the
  last argument of the UTIL message function. Such members are named after their offset.
