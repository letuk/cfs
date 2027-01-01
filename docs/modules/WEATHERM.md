# WEATHERM weather module

WEATHERM.DLL blends the global weather with the two local weather areas, computes
the ambient wind, clouds, temperature and pressure at the current position and
manages the weather blocks that the flight file stores. The retail module is an
x86 PE DLL based at `0x20ac0000` with module ID 27. Its COFF timestamp is
`0x36155271` (1998-10-02 22:23:45 UTC). It exports the 64-byte `ImportTable`
at `0x20ac5000` and the 92-byte `Linkage` at `0x20ac5040`.

The only PE import is `KERNEL32!DisableThreadLibraryCalls`; the other services
come through the module import tables. The only resource is the version block
with version 1.0.5020.

## Imports and exports

`ImportTable` records module IDs 1 FS6API, 2 GLOBAL, 4 CHAIN, 44 FLIGHT, 14 G3D,
3 MAIN and 20 UTIL. FLIGHT is used for the weather variable tables, G3D for the
ground elevation below the current position, MAIN for the cloud texture update
and CHAIN for the one-second tick and the flight-load/save notifications. The
callbacks are described in [services.h](../../src/modules/WEATHERM/module/services.h).

`Linkage` has the FS6 module header and 17 function slots:

| Offset | Function | Address |
| --- | --- | --- |
| +0x18 | `UpdateWeatherAt` | 0x20ac10e2 |
| +0x1c | `UpdateWeather` | 0x20ac110e |
| +0x20 | `CreateWeather` | 0x20ac201b |
| +0x24 | `ApplyWeatherEffect` | 0x20ac246e |
| +0x28 | `AllocateWeatherObject` | 0x20ac2aa0 |
| +0x2c | `FreeWeatherBlock` | 0x20ac2ac0 |
| +0x30 | `CreateWeatherBlock` | 0x20ac2ae0 |
| +0x34 | `RemoveWeatherBlock` | 0x20ac2b60 |
| +0x38 | `CopyWeatherBlock` | 0x20ac2c30 |
| +0x3c | `NextWeatherBlock` | 0x20ac2c90 |
| +0x40 | `AppendWeatherBlock` | 0x20ac2cb0 |
| +0x44 | `CountWeatherBlocks` | 0x20ac2ce0 |
| +0x48 | `CreateWeatherItem` | 0x20ac2d10 |
| +0x4c | `RemoveWeatherItem` | 0x20ac2ec0 |
| +0x50 | `ApplyWeatherItems` | 0x20ac3020 |
| +0x54 | `NextWeatherItem` | 0x20ac3190 |
| +0x58 | `AppendWeatherItem` | 0x20ac31f0 |

`GetWeatherList` (0x20ac3230) is an internal helper and is not exported.

## Source layout

| Directory | Language | Contents |
| --- | --- | --- |
| module | C, assembler | Entry point, import and linkage tables, shared types |
| weather | C, assembler | Weather engine, weather blocks and items |
| flights | C | Flight-file notifications, weather variables and file load/save |
| resources | RC | Version information |
| reference | C | [Readable version](#readable-reference) of the assembler engine; not part of WEATHERM.DLL |

`DllMain` (0x20ac1000) calls `DisableThreadLibraryCalls` and calls `ModuleInit`
when the process is attached. `ModuleInit` adds `WeatherTick` to chain 1 and
`HandleNotification` to chain 20 of CHAIN, points the three pressure-area slots
at the global, local1 and local2 temperature structures and clears `local_active`
of both local areas.

## Weather engine

The engine at `0x20ac1020` through `0x20ac2a9f` is an assembler object. Its
functions use registers for parameters and results that compiled C would put on
the stack: `InterpolateWords` takes the count in ECX, the weight in AX, the
pointers in ESI, EBX and EDI and advances those pointers for its caller;
`BlendWeather` takes the selected area in ESI and the mixing weight in AX; the
fixed-point helpers pass their results in DX:AX, EDX and ECX. The engine data
object (0x20ac509c through 0x20ac51d5) contains its private state next to the
linkage data. This is the evidence for the separate MASM source. The assembled
engine is byte-identical to retail: 6784 code bytes at 0x20ac1020 to 0x20ac2a9f
and 313 data bytes at 0x20ac509c to 0x20ac51d5.

| Address | Function | Purpose |
| --- | --- | --- |
| 0x20ac1020 | `ModuleInit` | Adds the tick and notification handlers, sets up the pressure areas and clears the local areas |
| 0x20ac10b2 | `ModuleDeinit` | Removes the one-second tick |
| 0x20ac10e2 | `UpdateWeatherAt` | Sets the position to the supplied value, updates the weather and restores the aircraft position |
| 0x20ac110e | `UpdateWeather` | Updates the weather at `plane0time.llapbh` and asks MAIN to refresh the cloud textures |
| 0x20ac114e | `UpdateWeatherCore` | Copies the global weather or blends the selected local area with it, then updates wind, clouds and temperature |
| 0x20ac1212 | `BlendWeather` | Merges clouds, temperature/pressure, winds, cloud characteristics and visibility |
| 0x20ac132a | `MixCloudTypeThree` | Entry point that sets the count of three for `MixCloudType` |
| 0x20ac132f | `MixCloudType` | Mixes one six-word wind layer; the direction uses the difference formula |
| 0x20ac134f | `InterpolateArrayAt` | Interpolates one element at a byte offset in two arrays |
| 0x20ac136e | `InterpolateWords` | Weighted interpolation of 16-bit values with zero handling, signed/unsigned multiply and a difference mode |
| 0x20ac143d | `MergeCloudLayer` | Merges top, bottom and coverage of one cloud layer, including the zero-limit cases |
| 0x20ac14b4 | `MergeTemperature` | Merges the temperature layers, selects the half layer for small weights and clamps the barometric pressure |
| 0x20ac1531 | `PrepareLocalArea` | Computes the area centre, relative position, orientation, local angle and rotated north extent |
| 0x20ac15ba | `MeasureAreaDistance` | Returns the absolute east and north distance from the area centre |
| 0x20ac15f2 | `ComputeAreaWeight` | Takes the larger of the east and north distances as the local/global mixing weight |
| 0x20ac162d | `ScaleAreaDistance` | Converts a distance and the area extent/transition into a 14-bit weight |
| 0x20ac165f | `GetRelativePosition` | Subtracts the area centre and converts the longitude difference to meters at the centre latitude |
| 0x20ac16b9 | `GetLocalOffset` | Rotates the relative position by the area angle using UTIL `sinCos` and `rotatePoint` |
| 0x20ac173f | `UpdateClouds` | Selects the in-cloud type, icing and turbulence by altitude and derives the two cloud layers and the cumulus layer |
| 0x20ac1915 | `UpdateTemperature` | Selects the atmosphere layer, interpolates the temperature and pressure and computes the ambient values |
| 0x20ac1cbd | `UpdatePressureDrift` | Advances the slow barometric pressure drift of one area |
| 0x20ac1ddc | `UpdateTemperatureVariation` | Adds the diurnal sine variation to a base temperature |
| 0x20ac1e82 | `UpdateWind` | Computes the ambient wind at the current altitude above the ground |
| 0x20ac1ec6 | `UpdateWindAtAltitude` | Selects the surface, low, mid or upper wind layer and computes the wind components, updraft and turbulence |
| 0x20ac201b | `CreateWeather` | Fills the default cloud, wind and temperature layers when the automatic-weather flags are set |
| 0x20ac23ea | `CopyGlobalWeather` | Copies global clouds, temperature, wind, cloud characteristics and visibility into the average weather |
| 0x20ac246e | `ApplyWeatherEffect` | Dispatches a weather effect message (updraft, turbulence or hourly updraft) |
| 0x20ac24c6 | `SetUpdraft` | Stores the updraft component of a wind effect |
| 0x20ac24de | `SetTurbulence` | Clamps the turbulence component to 0 through 10 and scales it by 25 |
| 0x20ac2507 | `ComputeWindFactor` | Computes the surface wind component for a requested direction, including the type 3 half-turn case |
| 0x20ac25a0 | `SetUpdraftByHour` | Derives the updraft from the clock hour (6 to 18) |
| 0x20ac25cd | `InterpolateTemperature` | Linearly interpolates a temperature between two layer altitudes and stores the factor and span |
| 0x20ac2616 | `ComputePressure` | Computes the pressure from the temperature layer and the pressure curve, using the 32.16 fixed-point helpers |
| 0x20ac27aa | `TemperatureCurve` | Applies the 33-entry temperature curve to a 16.16 layer/angle value |
| 0x20ac27ff | `PressureCurve` | Applies the 33-entry pressure curve and the altitude pressure table |
| 0x20ac2864 | `MultiplyFixed` | Retail name of the fixed-point division helper that forms the 32-bit integer and fractional quotient used by `ComputePressure` |
| 0x20ac28a6 | `DivideFixed` | 32-step restoring division helper used by `MultiplyFixed` |
| 0x20ac28d2 | `LookupCurve` | Linear interpolation in a 33-entry 16-bit curve for an angle of 65536 steps |
| 0x20ac292a | `WeatherTick` | One-second tick: clears the updraft, releases `weather_ptr`, drifts both local areas and updates the three pressures |
| 0x20ac29ca | `DriftClouds` | Moves both latitude/longitude bounds of a local area by its course and speed |

### Weather model

`BlendWeather` receives the selected local area in ESI and the mixing weight in
AX. The weight is the smaller `local_global_mix` of the two areas. Each cloud
layer is three words (top, bottom, coverage); the deviation word that follows
each layer is skipped. `MergeTemperature` merges the 12-word temperature
structure and then clamps `average_temp_pres.barom_pressure` to the range
0x34f1 through 0x4a0f, replacing values outside it with 0x3f80. The winds are
three six-word layers followed by the five-word surface layer.
`MixCloudType` interpolates the limit words normally, the direction with the
difference formula and turbulence/type with the unsigned formula.

`UpdateTemperature` walks the surface, low, mid and upper temperature layers.
The layer altitude `-9999` (0xd8f1) marks an unused layer. A layer at or below
its altitude interpolates up to the next layer; otherwise the function computes
the boundary value and continues upward. Above the highest valid layer the
temperature uses the last boundary and the 0xfe56 lapse rate up to 0x2af8
(11000); above 0x2af8 the pressure uses the zero-factor branch. The three
`ComputePressure` helper paths use the internal 32.16 division to obtain the
integer and fractional parts of the curve index.

The private data layout is documented in
[weather_engine.asm](../../src/modules/WEATHERM/weather/weather_engine.asm); the
state values start at 0x20ac50a8 with `g_offsetEast` and end with the
`g_loopCounter` word at 0x20ac51d3. The two `g_linkPadding`/`g_padding` items at
0x20ac509c and 0x20ac50a0 align the data to the retail layout.

## Weather blocks and items

`weather_object.c` reconstructs 15 C functions at 0x20ac2aa0 through 0x20ac3230.

| Address | Function | Purpose |
| --- | --- | --- |
| 0x20ac2aa0 | `AllocateWeatherObject` | Allocates the four-byte pointer slot for a block list |
| 0x20ac2ac0 | `FreeWeatherBlock` | Removes every block and frees the pointer slot |
| 0x20ac2ae0 | `CreateWeatherBlock` | Allocates a 0xc0-byte block, creates item types 4, 5 and 6 and appends it |
| 0x20ac2b60 | `RemoveWeatherBlock` | Removes one block or all blocks and frees their items |
| 0x20ac2c30 | `CopyWeatherBlock` | Copies the 0xc0-byte state and rebuilds the item lists, preserving the next link |
| 0x20ac2c90 | `NextWeatherBlock` | Returns the next block or the previous one when walking with a given block |
| 0x20ac2cb0 | `AppendWeatherBlock` | Appends a block to the list |
| 0x20ac2ce0 | `CountWeatherBlocks` | Counts the blocks of the list |
| 0x20ac2d10 | `CreateWeatherItem` | Allocates and initializes an item of type 1 through 6 and appends it |
| 0x20ac2ec0 | `RemoveWeatherItem` | Removes one item, all items of a type or all items, depending on the arguments |
| 0x20ac3020 | `ApplyWeatherItems` | Creates items for all six types or copies items from a source block or item |
| 0x20ac3120 | `CloneWeatherItem` | Copies the type-specific payload, preserving the next link |
| 0x20ac3190 | `NextWeatherItem` | Returns the next item of a list; the type is used to choose the list |
| 0x20ac31f0 | `AppendWeatherItem` | Appends an item to the list selected by its type |
| 0x20ac3230 | `GetWeatherList` | Returns the list head for a type; types 4, 5 and 6 share the fourth list |

A block is 0xc0 bytes: a next pointer, a word set to one by the creator, 0xaa
bytes of weather state and four item-list heads at +0xb0. An item is 0x14 bytes:
the next pointer, the type and value words and six data words.

**Retail defect.** The item creator writes `type` and `value` as two 16-bit
fields at +4 and +6, while the lookups (`RemoveWeatherItem` and the type test in
`NextWeatherItem`) compare the whole 32-bit dword at +4 with the type. The
value word therefore becomes part of the comparison; `ITEM_HEADER` in
[weather_object.h](../../src/modules/WEATHERM/weather/weather_object.h)
reproduces the width mismatch. This is preserved from retail.

## Weather files and variables

`weather_file.c` reconstructs the five C functions at 0x20ac32a0 through
0x20ac37ca and the ten variable/name tables.

| Address | Function | Purpose |
| --- | --- | --- |
| 0x20ac32a0 | `HandleNotification` | Dispatches the flight-load and flight-save notifications |
| 0x20ac32d0 | `LoadWeather` | Loads the weather sections from the flight file |
| 0x20ac3510 | `SaveWeather` | Saves the weather sections to the flight file |
| 0x20ac3750 | `ConvertCloudCoverage` | Converts cloud coverage between the 0 to 8 index and its name |
| 0x20ac3790 | `ConvertThunderCoverage` | Converts thunder coverage between the index and its name |

The data tables are:

| Address | Name | Size |
| --- | --- | --- |
| 0x20ac51d8 | `g_cloudCoverages` | 80 bytes |
| 0x20ac5228 | `g_thunderCoverages` | 32 bytes |
| 0x20ac5248 | `g_cloudTypes` | 96 bytes |
| 0x20ac52a8 | `g_globalVariables` | 168 bytes |
| 0x20ac5350 | `g_areaVariables` | 480 bytes |
| 0x20ac5530 | `g_cloudVariables` | 312 bytes |
| 0x20ac5668 | `g_cloud51Variables` | 240 bytes |
| 0x20ac5758 | `g_visibilityVariables` | 48 bytes |
| 0x20ac5788 | `g_temperatureVariables` | 312 bytes |
| 0x20ac58c0 | `g_windVariables` | 576 bytes |

The variable tables use FLIGHT's `FlightVariable` layout and the storage types in
`services.h`: `VARIABLE_GLOBAL` 2 for the global flags and the global
temperature variance/deviation, `VARIABLE_RECORD` 3 for the local area and
weather records, `VARIABLE_SHORT` 4, `VARIABLE_BOOL_CHAR` 6 for the four global
automatic-weather flags and the area auto flags, `VARIABLE_BOOL_SHORT` 7,
`VARIABLE_NAME_SHORT` 16 and `VARIABLE_NUMBER` 21 with the numeric formats of
NUMERIC. The string literals used by the tables and section names occupy
0x20ac5b00 through 0x20ac62f3.

## Readable reference

[weather_engine_reference.c](../../src/modules/WEATHERM/reference/weather_engine_reference.c)
is the readable C version of the 40 assembler functions. It documents the
register arguments and the fixed-point helpers and is built as the separate
`WEATHERM_reference` image with `build.cmd WEATHERM_reference`; it is not linked
into the reconstructed WEATHERM.DLL.

## Verification

The reccmp report gives 57 of 61 functions exact with an average of 99.1%.
Every function entry address is the retail address. All 40 assembler functions,
all 5 weather-file functions and all data items match; the four remaining
differences are in the 15 weather-object functions:

| Address | Function | Match | Difference |
| --- | --- | --- | --- |
| 0x20ac2c30 | `CopyWeatherBlock` | 97.3% | One SIB byte: the index/base order of `[eax+ecx]` in the copy loop |
| 0x20ac2ec0 | `RemoveWeatherItem` | 99.26% | The `mov edi,eax` is scheduled after the zero test instead of before it |
| 0x20ac3020 | `ApplyWeatherItems` | 58.62% | Register allocation and control-flow scheduling differ; code size is the same |
| 0x20ac3120 | `CloneWeatherItem` | 90.24% | The offset calculation is placed differently and one SIB byte is reversed |

The whole-image comparison is 19699 of 19968 identical bytes. `.text` is
9993/10240, `.rdata` 508/512, `.data` 5120/5120, `.idata` 512/512, `.rsrc`
1012/1024 and `.reloc` 1536/1536. The `.text` difference is the four functions
above; the `.rdata` difference is the four-byte export-directory timestamp and
the `.rsrc` difference is the build timestamps in the version resource. The
`.data`, `.idata` and `.reloc` sections are fully identical, and all 61 function
entry addresses equal the retail addresses.
