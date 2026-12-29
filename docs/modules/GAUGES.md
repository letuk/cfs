# Gauge modules

A gauge module contains the instruments and controls of one aircraft panel. It is an ordinary
DLL with module ID 19 that PANELS.DLL (module 15) loads. It exports `Linkage`, whose header is
followed by a zero-terminated list of gauges, and `ImportTable`, which only asks for PANELS.

| Target | Retail file | Base | COFF timestamp (UTC) | Gauges | Functions | Bitmaps |
| --- | --- | --- | --- | --- | --- | --- |
| BF109E | BF109e.gau | `0x20b00000` | 1998-10-02 22:23:46 | 19 | 45 | 196 |
| FW190A | FW190a.gau | `0x20cb0000` | 1998-10-02 22:23:48 | 17 | 39 | 102 |
| P47D | P47d.gau | `0x20ec0000` | 1998-10-02 22:23:48 | 18 | 49 | 118 |
| P51D | P51d.gau | `0x20fc0000` | 1998-10-02 22:23:49 | 18 | 46 | 118 |

The build extracts the bitmaps from the local retail images. They are not part of the sources.

## Current comparison

All functions of the four modules reach 100% in the reports of 2026-12-29. The initialized data
is identical to retail, apart from the address of one uninitialized list in P47D and P51D. The
content and order of the resources are identical as well. The code differs only in addresses.
Remaining differences, the same in all four modules:

- .rdata of retail has the constant 360/999, which no code uses. The constants behind it are
  therefore 8 bytes lower here.
- Retail has 8 more bytes of uninitialized data, which no code uses, and another order of these
  variables. The order depends on their original names.
- The code section of retail is 10 bytes longer. They are padding behind the last import jump.

## Source layout

Each module has a directory in `src/gauges` with the name of its retail file.

| File | Contents |
| --- | --- |
| `<target>.c` | `Linkage`, includes of all gauges |
| gauges | One file per gauge |
| imports.c | `ImportTable` |
| resources | Resource script and bitmap IDs |

`src/gauges/common` contains what is the same in all modules: the entry point, the module
functions, the routines in the headers of the gauges, the tooltips, the events and the version
information. Many callbacks also occur in several modules. They stay with their gauges, because
their limits and units belong to the instrument.

The gauges of a module share floating-point constants in .rdata, which VC5 only does within one
object. They were therefore one translation unit. `ImportTable` comes after the strings of this
object, so it was in a second one.

[gauges.h](../../include/fs6/gauges.h) describes the interface to the panel system. Its layouts
are verified against the data of the modules. The names of types, variables, events and tooltips
follow the public panel SDK. Header version 650 marks gauges of this simulator. Names of
functions, objects, bitmaps and files are reconstructions.

## Gauges

A gauge is a header with a tree of elements: a background and needles, sliders, icons, moving
images or sprites above it. The panel system reads the simulator variable of an element, and an
optional callback converts or limits it. Mouse areas send events or call a function.

| Gauge | BF109E | FW190A | P47D | P51D |
| --- | --- | --- | --- | --- |
| Airspeed | 750 km/h | 900 km/h | 700 mph | 600 mph |
| Altimeter | Needle and scale, meters | Needle and scale, meters | Three needles, feet | Three needles, feet |
| Attitude | With ball | With ball | Yes | Yes |
| Boost_Pressure | 0.6 to 1.8 kg/cm² | 0.6 to 1.8 kg/cm² | 10 to 75 inHg | 10 to 75 inHg |
| Clock | Yes | Yes | Yes | Yes |
| Engine_Temperature | 40 to 140 °C | | 0 to 350 °C | -500 to 1500 °C |
| Flaps | 5 positions | 4 positions | In Gear | 5 positions |
| Fuel | 400 l | 300 l | 185 and 80 US gallons | 92 US gallons |
| Fuel_Selector | | 3 positions | 2 positions | 3 positions |
| Fuel_Warning | Below 80 l | Below 80 l | Below 40 US gallons | |
| Gear | Left, right | One indicator | Left, right, tail, flaps | One indicator |
| Heading_Indicator | Scale | Card and bug | Scale | Scale |
| Directional_Gyro | Card and bug | | | |
| Magneto | Yes | | Yes | Yes |
| Oil_Pressure | Oil and fuel, 10 kg/cm² | Oil 100, fuel 10 kg/cm² | Oil 200, fuel 25 psi, oil temperature | As P47D |
| Oil_Temperature | 0 to 160 °C | 0 to 200 °C | In Oil_Pressure | In Oil_Pressure |
| Starter | Yes | Yes | Yes | Yes |
| Tachometer | 3600 rpm | 3500 rpm | 4500 rpm | 4500 rpm |
| Turn_Indicator | Yes | | Yes | Yes |
| Vertical_Speed | | 30 m/s | 6000 ft/min | 6000 ft/min |
| thrust_controls | Throttle, propeller | Throttle | Throttle, propeller, mixture | Throttle, propeller, mixture |

## Behavior kept from retail

All modules:

- The routines in the gauge headers always process the elements of the first gauge.
- The parameter `BACKGROUND` of Boost_Pressure selects the bitmap 26080, which no module contains.
- The hour hand gets the minutes from `user_data`, where the minute hand stores them.
- The levers of thrust_controls scale to 16390 and limit the result to 16383.
- One area of Magneto does nothing when both magnetos are on.

BF109E and FW190A:

- The bug of the heading card always points to 0, because nothing changes its heading.
- `thrust_unused_levers` repeats the element list of the throttle. No element uses it.

Single modules:

- BF109E: Oil_Temperature fails together with the fuel indicators. The bitmaps 25000 to 25035
  and 25500 to 25535 are not used by any element.
- FW190A: The oil pressure scale runs to 100 with the same conversion as the fuel pressure, whose
  scale ends at 10.
- P47D: The flaps needle in Gear uses the failure records of Fuel, so it fails with the fuel
  indicators.
- P51D: The width of the mixture lever is initialized with 20, but its mouse area is 11 wide.

## Further gauge modules

`scripts/analysis/dump_gauges.py <file>` lists the gauges of a retail module with the names of
gauges.h. `scripts/analysis/check_gauges.py <target> [<gauge> ...]` builds the given gauges alone
and compares every annotated function and object with retail.
