# UTIL utility module

UTIL.DLL offers services that the other modules share: 48-bit fixed-point and
floating-point positions, transfer between dialogs and variables, variables in profile
files, file searches, messages, checksums and compression. The retail module is an x86
PE DLL based at `0x20aa0000` with module ID 20. Its COFF timestamp is 1998-10-02 22:23:45
UTC. It exports the 32-byte `ImportTable` (0x20aa8000) and the 284-byte `Linkage`
(0x20aa8020). It uses the modules 1 (FS6API), 2 (GLOBAL) and 17 (NUMERIC).

| Linkage | Purpose |
| --- | --- |
| +0x18 to +0x74 | Fixed-point arithmetic, angles, positions and random numbers |
| +0x78 to +0x80 | Transfer between packed records, dialogs and variables |
| +0x84 to +0x90 | File and flight lists, longer of two texts, check for a directory |
| +0x94 to +0x9c | Messages and progress messages |
| +0xa0 to +0xe8 | Rounding, random fraction, floating-point conversions, positions, rotations, distances |
| +0xec to +0x104 | Variables in profile files |
| +0x108 to +0x118 | Checksum and compression |

[linkage.h](../../src/modules/UTIL/module/linkage.h) lists all slots.

The module consists of assembler and C:

| Directory | Language | Contents |
| --- | --- | --- |
| module | C, assembler | Entry point, tables, interfaces, common assembler includes |
| variables | C | Values of a section in a profile file |
| files | C | CRC-32, file and flight lists |
| dialogs | Assembler | Dialog fields and packed records |
| messages | C | Message boxes and progress messages |
| compression | C | MRCI compression |
| positions | C | Positions, rotations and distances with `double` |
| fixedpoint | Assembler | The same with integers, startup |
| resources | RC | Version information |
| reference | C++ | [Readable version](#readable-reference) of the assembler. Not part of UTIL.DLL |

## Current comparison

The report of 2026-12-29 covers all 163 known entries. Four of them are import
jumps, the others are functions.

| Kind | Entries | reccmp 100% |
| --- | ---: | ---: |
| Compiled by VC5 | 62 | 57 |
| Assembled by MASM | 97 | 97 |
| Import jumps | 4 | not scored |

The overall accuracy is 99.81%. The code and the initialized data of the four
assembler objects are identical to retail apart from the addresses.

Remaining differences:

- `BuildMessage`, `RotateByMatrix` and `GetGreatCircle` evaluate two operands in the other
  order or use other stack slots. Each becomes identical if other headers or
  declarations precede it, so the original included other headers.
- The two compressors differ in the operand order of a few additions. reccmp counts them
  as equal.
- `InitializeChecksum` and `DirectoryExists` differ only in the name that reccmp gives to an
  address.
- MASM 6.11 aligns its sections to 4 bytes, retail to 16, see [FE.DLL](FE.md#assembler-part).
  Therefore some objects start up to 20 bytes earlier than in retail.

## Source layout

- The constants in .rdata show that `positions.c` was one source file. VC5 creates them
  per object, and functions from 0x20aa4c80 to 0x20aa585f share them.
- The table of the CRC (0x20ab4de0) lies behind the variables of all objects. It was a
  global variable without `static`, which the linker places last.
- `WriteValue`, `LongerText` and `RotateByInverse` get the retail registers only with the
  declarations of the whole module. The original sources probably included one common
  header, here `module/functions.h`.

File and directory names are reconstructions.

## Assembler part

Four objects were assembler in the original:

| Source in src/modules/UTIL | Code | Contents |
| --- | --- | --- |
| dialogs/read_fields.asm | 0x20aa28d0 | Dialog to variables |
| dialogs/write_fields.asm | 0x20aa2f50 | Variables to dialog |
| dialogs/transfer_fields.asm | 0x20aa36b0 | Packed records to variables |
| fixedpoint/fixedpoint.asm | 0x20aa5860 | Fixed-point functions, startup |

The evidence:

- The objects start at multiples of 16 behind a fill of `int3`, and so do their variables.
- Helpers take and return values in registers.
- Jump tables of the dialog fields lie in the code segment in front of the procedures.
- Calls of other modules use the same stack alignment as the assembler of
  [FE.DLL](FE.md#assembler-part). The macros are shared in
  [module_calls.inc](../../include/fs6/module_calls.inc).
- Prologues have the form that MASM generates for `PROC USES` and `LOCAL`. 16-bit
  arguments are pushed as MASM does it for `INVOKE`, with `sub esp, 2` and a push of
  the word.
- The arithmetic uses carry chains over 48 bits, 64-bit products and `shld`.

`fixedpoint.asm` includes its `.inc` files in address order. File names, the split into
includes, macros, labels and comments are reconstructions.

### Readable reference

The directory reference contains a C++ version of the assembler. It documents the
behavior and does not belong to the rebuilt UTIL.DLL. `build.cmd UTIL_reference` links it
with the compiled part to `build/UTIL_reference/UTIL.DLL`.

An x86 emulator ran retail and this version with random and extreme arguments and
compared results, output buffers and global state. About 389,000 calls gave no
difference and executed 99% of the retail instructions of the four objects. The rest is
unreachable. The only exception is the undefined result of `WriteDialogFields` for an
empty list. The functions of other modules were substitutes.

## Numbers

- Latitudes and altitudes are 32.16 meters (SIF48), longitudes 48-bit fractions of a turn
  (ANGL48). 10,001,750 m is the distance between the equator and a pole.
- Angles have 16 bits for a full turn, sines and factors 15 fraction bits.
- The floating-point functions use radians. A `Vector` has x to the east, y up and z to
  the north in meters. Rotations are pitch, bank and heading.
- `GetGreatCircle` returns nautical miles and a bearing in radians.
- The earth radius is 6,367,390.12 m for the conversion between meters and radians.

## Variables in profile files

A `FlightVariable` names a value and gives its storage, format and conversion.
[variables.h](../../src/modules/UTIL/variables/variables.h) lists the 22 formats: text,
numbers, booleans, flags, hexadecimal numbers, names from a table, arrays and the
formats of [NUMERIC.DLL](NUMERIC.md#formats). [FLIGHT.DLL](FLIGHT.md) loads and saves
flights with these tables.

## Compression

The code from 0x20aa3e10 to 0x20aa4bff is the Microsoft Realtime Compression Interface
(MRCI). Type 1 has the signature "DS" of DoubleSpace, type 2 the signature "JM" of
DriveSpace. Both use LZ77 with distances up to 4414 bytes, blocks of 512 bytes and a bit stream
with the lowest bit first. An overflow of the output leaves the functions with `longjmp`.
The Linkage offers both through the wrappers `Compress1` to `Decompress2`. All functions
return the size of the result or -1.

## Retail defects

The source keeps these defects. Comments at the functions give the details.

Dialogs and variables:

- `ReadDialogFields` stores single bits and copies plain texts even if it should only check.
- `ReadValue` truncates a hexadecimal 16-bit value to 8 bits.
- `WriteValue` formats into 512 bytes without a limit.
- `FindFlights` passes a buffer of 256 bytes to readers that write up to `MAX_PATH` bytes.
- `BuildMessage` does not initialize the text if the first part is missing.

Positions:

- `MovePosition` checks the origin a second time instead of the new position.
- `MetersToLongitude` applies a borrow to the remainder instead of the higher word.
- `ComparePositions` should double small differences for a better angle, but leaves the loop
  for exactly these.
- `RotateVector` ignores a carry between two products.
- `ArcSine` returns a wrong angle for the sine -8000h.

Compression:

- The compressors read one byte behind the input for the hash of the last byte.
- The decompressors do not check distances and check the size of the output only between
  blocks. Damaged data can write outside of the buffer.
