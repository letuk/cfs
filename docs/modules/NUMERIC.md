# NUMERIC text conversion module

NUMERIC.DLL converts values of the simulator to text and back: frequencies,
headings, coordinates, heights, weather and plain numbers. Dialogs name the
conversion by a format number. The retail module is an x86 PE DLL based at
`0x20a20000` with module ID 17. Its COFF timestamp is 1998-10-02 22:23:45 UTC. It
exports the 32-byte `ImportTable` (0x20a27000) and the 40-byte `Linkage` (0x20a27020).
It uses the modules 1 (FS6API), 2 (GLOBAL) and 20 (UTIL).

| Linkage | Function | Purpose |
| --- | --- | --- |
| +0x18 | `FormatValue` | Value to text |
| +0x1c | `ParseValue` | Text to value |
| +0x20 | `PrintText` | `sprintf` with `%S` and `%ws` for wide strings, at most 1024 characters |
| +0x24 | `ParseValueInRange` | Text to value with a lower and an upper limit |

The module consists of assembler and C:

| Directory | Language | Contents |
| --- | --- | --- |
| module | C, assembler | Entry point, tables, startup, common assembler includes |
| parsing | Assembler | Text to value |
| formatting | Assembler | Value to text |
| coordinates | C | Latitude and longitude with fractional minutes |
| text | C | `PrintText` |
| resources | RC | Resource script |
| reference | C++ | [Readable version](#readable-reference) of the assembler. Not part of NUMERIC.DLL |

## Current comparison

The report of 2026-12-29 covers all 264 known entries. Two of them are import
jumps, the others are functions.

| Kind | Entries | reccmp 100% |
| --- | ---: | ---: |
| Compiled by VC5 | 10 | 10 |
| Assembled by MASM | 252 | 252 |
| Import jumps | 2 | not scored |

The code and the initialized data of the two assembler objects are identical to
retail apart from the addresses. Run `match_assembler.py` to check this for one unit,
see [comparing single units](../building.md#comparing-single-units).

Differences outside the functions:

- Retail has the format strings of the coordinates in front of the parser data. The
  data of the assembler objects and some variables have other addresses here.
- Two constants at 0x20a26000 and 0x20a26008, 111130.555 and 1/90, have no reference
  in retail. The source omits them.

## Assembler part

The code from 0x20a21020 to 0x20a24b17 was assembler in the original. The evidence:

- The formats pass the value in EBX, the state in ESI and the text cursor in EDI.
  Digit writers return the remainder in EAX.
- `WriteDigits9` to `WriteLastDigit` fall through into each other. Formats and digit
  writers jump into other procedures.
- Calls of other modules use the same stack alignment as the assembler of
  [FE.DLL](FE.md#assembler-part). The macros are shared in
  [module_calls.inc](../../include/fs6/module_calls.inc).
- Prologues have the form that MASM generates for `PROC USES` and `LOCAL`.
- Tables lie in the code segment and the variables are packed without alignment.

| Source in src/modules/NUMERIC | Code | Contents |
| --- | --- | --- |
| parsing/value_parser.asm | 0x20a21020 | 118 procedures |
| formatting/value_formatter.asm | 0x20a23c60 | 134 procedures |

Each source includes its `.inc` files in address order. The definitions files hold
format numbers, constants, structures and macros. File names, the split into includes,
macros, labels and comments are reconstructions.

Nine parser procedures have no reference in retail (`UnusedParser1` to
`UnusedParser9`), and neither have some of the digit writers.

### Readable reference

The directory reference contains a C++ version of the assembler. It documents the
behavior and does not belong to the rebuilt NUMERIC.DLL. `build.cmd NUMERIC_reference`
links it with the compiled part to `build/NUMERIC_reference/NUMERIC.DLL`.

An x86 emulator ran retail and this version with random texts, values, limits, unit
settings and preferences and compared result, output buffer and error code. More than
600,000 calls gave no difference. They executed about 98% of the retail instructions of
both objects. The rest is mostly unreferenced code. The imported C library and UTIL
functions were substitutes, so the emulator does not check their results. The same
comparison of the rebuilt NUMERIC.DLL, including `PrintText`, gave no difference either.

## Formats

There are 94 format numbers from 0x00 to 0x5d. [formats.h](../../src/modules/NUMERIC/reference/formats.h)
lists them. Bit 0x10000 removes leading zeros of the output.

- `ParseValue` reads all numbers as signed 48.16 fixed point and converts these.
  Limits are two values of the destination type.
- Heights are 24.8 meters, distances 16.16 meters, angles 16-bit fractions of a turn.
  Positions are 48-bit numbers behind a 16-bit pad (SIF48, ANGL48).
- `units_of_measure` 2 selects meters. Setting 0 selects inches of mercury and
  Fahrenheit, the others millibars and Celsius.
- The preferences `DISPLAY_FRACTIONAL_MINUTES` and `FRACTIONAL_MINUTE_DIGITS` in the
  section MAIN select coordinates like `N47* 25.89'`. Otherwise and in the formats 0x5c
  and 0x5d they have seconds. The parser accepts both.
- Nautical miles, kilometers, the signed fixed-point formats and format 0x37 have no
  parser.

Error codes of the parsers:

| Code | Meaning |
| ---: | --- |
| 0 | Success |
| 1 | Format unknown or without a parser |
| 2 | No destination |
| 4 | Invalid character |
| 5, 6 | Below the minimum, above the maximum |
| 8 | Sign or decimal point misplaced |
| 9 | No digits |
| 10 | Decimal point not allowed |
| 11, 12 | Too large, too small for the format |
| 13 | Value stored, but further decimals were dropped |
| 14 | Minus not allowed, or unknown symbol in a coordinate |
| 15 | Invalid transponder code |
| 16 | Invalid hemisphere |

## Retail defects

The source keeps these defects. Comments at the functions give the details.

Values to text:

- Headings and coordinates should keep their leading zeros, but the list is compared
  with a format that still contains the trim flag. They are trimmed as well.
- Format 0x58, a percentage with 31 bits, always prints 100. The limit is compared as a
  signed number.
- Altitudes in meters are wrong if the height above ground is negative. The sign of the
  value before the addition remains in the top byte.
- The rounding of Fahrenheit adds a leftover register with the value 18.
- `FormatComFrequency` advances only the lower half of the text pointer for the last
  digit.

Text to values:

- The formats 0x28 to 0x31 are read as decimal multiples and written as binary
  fractions. 1.5 becomes 15 in format 0x28, which prints as 0.9.
- Altitudes in feet subtract the ground altitude with the wrong scale.
- A second minus sign and a minus after a plus are accepted before the first digit.
- The conversion of decimals always expects a period, the syntax check uses the
  variable `g_decimalPoint`.
- The upper limit of positions is exclusive, those of the other formats are inclusive.
- The limits of latitudes and longitudes compare the fraction partly as signed.

`PrintText`:

- Output of exactly 1024 characters needs a buffer of 1025 bytes.
- An empty wide string skips the release of the conversion buffer.
- The prefix `0x` does not count for the field width.
