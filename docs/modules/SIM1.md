# SIM1 flight dynamics

> References to fixtures and behavioral checks below describe earlier builds.
> Those tools have been retired. Use the [build and comparison workflow](../building.md) for current results.

The retail module is an x86 PE DLL based at `0x22000000` with data exports
`ImportTable` and `Linkage`. Its 24-byte variable records starting at
`0x22020180` pair names with storage. The following x87 stores connect
the names to numerical updates in the module.

| Variable | Storage VA | Store VA |
| --- | --- | --- |
| DynPres | 0x22021878 | 0x22017E86 |
| XAccBodyAxis | 0x220215E8 | 0x220032DE |
| PAccBodyAxis | 0x22021618 | 0x2200353C |

Engine variables include Thrust, Torque and AbsorbedTorque. The fixed-wing
branch at `0x220011A0` now calls the twelve recovered routines in retail order.
The frame loop at `0x22004CB0` dispatches both fixed-wing and rotor dynamics.
Aircraft activation connects the runtime records. The periodic event
dispatches separate fixed-point piston and turbine models.

The comparison DLL exports the 104-byte `ImportTable` and 152-byte
`Linkage`. The loader fills the second import pointer with the shared
simulator state. Retail `Linkage` starts at `0x2201D068` with module ID 25.
All 32 entries following the standard FS6LINK header have corresponding
targets, including the indicated pitch and bank data pointers. The tests
check each target against an independent address list and the linker map.
The header points to ModuleInit and ModuleDeinit. Startup restores motion,
activates the aircraft, registers event groups 12, 1, 5 and 20 in that
order and saves a flight snapshot. If AIR loading fails, it requests
resource 0x2350 and displays a message through module 20. Shutdown
removes groups 1, 5 and 20, saves motion, restores automatic coordination
for category 1 and removes group 12. The lifecycle tests call both
exported pointers with emulated host services.

### Function inventory

The comparison currently associates 309 original entries with source
definitions. A control flow walk from the annotated entries through
0x2201B12F accounts for the direct calls and switch destinations. The
remaining bytes include padding, switch indices and skipped instructions
at 0x2200E986, 0x22011458 and 0x220126CF. Import thunks and compiler
runtime helpers are separate. This inventory cannot prove that every
original function boundary is known. The FrontUI PDB describes shared
types and does not provide SIM1 private function symbols.

### Matching with VC5

The ordering of declarations in `dynamics/units.h` follows the addresses
of the retail conversion factors. VC5 can reorder commutative expressions
even when the source operands are swapped. Declaring the conversion
factors before runtime variables reproduced the x87 operand order in
the motion handoff and instrument calculations.

The shared 16-bit AIR parameters in `aircraft/parameters.h` have their
definitions in `aircraft/transfers.cpp`. Moving them out of the consuming
translation units reproduced the retail word loads for rated RPM,
airspeed calibration and brake strength.

The AIR readers use explicit field assignments where the retail code
uses fixed offsets. For example, `ReadStation` at 0x22010AE0 copies
fourteen 32-bit fields into the first 56 bytes of an 80-byte runtime
record. `ReadEnginePositions` at 0x2200FF20 stores all twelve coordinates
in feet before converting the stored values back to integer positions.
The transfer table identifies the four XYZ triples at offsets 0x2378
and 0x2390.

A 100% reccmp result can still contain different addresses. Compare
the raw function bodies separately when evaluating byte identity.
For example, the station reader matches byte for byte, while its caller
has relative calls whose displacements depend on link order.

### Earlier comparison findings

An earlier comparison exposed a different order of contact setup in
`ReadBodyContacts`. The two passes now follow the retail order for
stiffness and initialization. The final AIR records already agreed.
For `sopwithcamel.air`, both speed thresholds and both bank limits
are zero. The resulting bank limit slope has the same NaN encoding
(`0xfff8000000000000`) in both images.

### Numerical regression cases

The autothrottle converts the PID result directly from ST(0) with FISTP
at 0x22011DB6. With a target of 156 knots and an actual speed of 178 knots,
the regression case produces a command of -175. An intermediate double
store rounded the result to -175.5 and changed the command to -176.
Speed hold also writes all eight bytes of the shared conversion buffer
at 0x22021A00. The compass test compares the heading at GLOBAL + 0x2CC
byte for byte after reproducing the two double stores at 0x220164E7
and 0x2201650C.

### Periodic updates

Group 5 updates the ammeter even during pause or clamp. Normal operation
updates turbulence every sixth eligible call and selects the engine path
by engine_type. When sim_disabled is set, the callback updates controls
and terrain using a fixed step. At 0x2200F442 the original subtracts
aircraft clearance from EDX:BX and uses the sign to determine ground
contact. BX survives the terrain call. EDX retains the value left by
the G3D callback at slot +0x58, which makes no guarantee about EDX.
The reconstruction captures that value through the upper half of the
VC5 EDX:EAX return. Seven emulated cases vary the registers while
holding height and clearance fixed to check the flag and the borrow
across the fractional boundary.

The piston path at 0x2200E210 handles ignition, mixture and carburetor
icing even with local engines enabled. The alternate path adds engine
temperature, governor and propeller grid calculations. The C47 replay
uses synthetic values for the older mixture and propeller tables. The
induced velocity comparison allows a small rounding difference because
the original uses FLDPI. The turbine replay uses synthetic AIR parameters
and compares the 122-byte scratch area, shared ENG records and private
runtime engines. Turbine combustion is written as a float at +0x80,
where the piston routine writes an integer. The legacy piston handoff
copies an unaligned qword at +0x0C between different record layouts.
The tests cover ordinary finite values for this copy.

### State persistence

The module uses `GLOBAL::sim_state_ptr` for a 192-byte motion snapshot.
`LoadSimulatorState` restores and releases this block or loads defaults
through module 44. `SaveSimulatorState` releases an existing block, then
allocates a replacement unless event 0x37 suppressed the handoff. Events
0x25 and 0x26 load and save SimVars, Engine.1 through Engine.4 and Fuel.
The three variable tables contain 25, 23 and 12 entries respectively.
Both EPRBug and EGTBug address ENG offset 0x28 in the original.
The 44-byte snapshot returned by linkage slot 0x18 is a separate record.

### Aircraft data

Slot 0x68 reads a TYPE_AIRCRAFT file through FS6API. The 160 sorted
descriptors at `0x2201D9E8` determine how to populate a 0x3540-byte block.
The first occurrence of each record wins. Fifteen handlers unpack fields,
convert units or calculate contact geometry. The in-memory output is
distinct from the active simulation globals. The differential tests use
real aircraft files and compare the entire block and the FS6API call order.

The activation path starts at LoadCurrentAircraft (0x22010B40). The table
at 0x2201E3E8 transfers 435 ranges from the decoded AIR block. It uses
56 offsets into GLOBAL and 379 private destinations. The latter include
members of the four runtime engine records. Unidentified private fields
use the source offset in the decoded block as a provisional name.

ActivateAircraft resets unavailable systems, propagates controls to new
engines and configures steering. StartAircraft registers event group 12,
initializes bank limits, connects the engine and actuator records, reads
attitude and selects the installed engines. A nonzero private tank
capacity selects the extended tank format. The legacy format mirrors
the lateral coordinates of three pairs of tanks and clears the second
and third center tanks and both external tanks.

The activation tests compare the transfer descriptors and copied bytes,
engine and actuator pointers, tank formats, gear fractions, lift slope,
trim sensitivity and propeller settings. The full load replay uses every
installed AIR file and compares the first 0x1300 bytes of shared state,
steering limit and event arguments. File, memory and event services are
emulated. This replay does not run the simulator's module loader.

The reconstruction checks input bounds and uses a half-open search range.
It rejects truncated input where the original could read beyond the file.
For legacy 28-byte tank records the original reads 44 bytes from the file
buffer, including following bytes. This is preserved when the bytes exist.
The speed estimator at `0x22017370` returns zero for unsupported aircraft
and engine combinations where the original reads an uninitialized local.

The PE entry point calls DisableThreadLibraryCalls on process
attach. Link directly to DllMain and use VC5's `_KERNEL32_` declaration
mode to reproduce the indirect import through a linker thunk. AddAngles
at `0x22008680` adds two angles in radians and corrects by at most one turn.

For focused iterations use the following commands from the repository root.

```powershell
.\build.cmd SIM1
.\report.ps1 -Target SIM1
```

The emulator runs the retail and rebuilt routines with the same test data.
The fixed-wing test calls the complete branch and compares intermediate
variables and outputs. A separate twelve-step replay connects air data,
ice, mass properties, angles, primary controls, force feedback, spoilers,
flaps, landing gear and automatic brakes. The piston and propeller routines
supply thrust to the aerodynamic loads, accelerations and attitude update.
The replay also runs the load factor, terrain query, ground forces and
flight limit checks. Two synthetic main wheels carry load and then clear the runway
as the position integrator advances altitude. The FS6API copy callback saves 36 bytes of position and attitude.
After the motion calculations the replay updates the instruments, fuel
levels and actuator sources. It compares all eleven shared tanks and two
actuator records after each step.
The test uses synthetic aircraft tables, changing control inputs, emulated
CRT math, fixed samples and isolated module notifications. It does not load
an aircraft or validate a live simulator flight. Run the default build and
report commands to include COMBATFS.

| Source | Reconstructed behavior |
| --- | --- |
| aircraft/transfers.cpp | AIR field destinations and shared state offsets |
| aircraft/activation.cpp | Aircraft selection and control initialization |
| aircraft/systems.cpp | Engine, actuator, gear and aircraft state initialization |
| module/lifecycle.cpp | Module initialization, error reporting and shutdown |
| module/periodic.cpp | Engine event dispatch and disabled simulation controls |
| dynamics/turbulence.cpp | Cloud and weather turbulence |
| engine/electrical.cpp | Starter current and charging decay |
| engine/turbine.cpp | Fixed-point turbine model, start and output transfer |
| engine/legacy_piston.cpp | Fixed-point piston, governor and propeller calculations |
| engine/legacy.cpp | Legacy piston start and output transfer |
| module/events.cpp | Control registration, dispatch and frame event notification |
| aircraft/air_file.cpp | AIR file loading, defaults and record lookup |
| aircraft/records.cpp | Aircraft, tank, engine, propeller and geometry records |
| aircraft/contact_records.cpp | Wheel and body contact geometry, mirroring and suspension |
| module/linkage.cpp | Module 25 data export and function pointers |
| module/persistence.cpp | State handoff, angle refresh and flight events |
| module/variables.cpp | Flight, engine and fuel descriptors and file callbacks |
| module/reset.cpp | Ground position reset and immediate simulator events |
| autopilot/autopilot.cpp | Autopilot and landing dispatch, manual fallback and disconnect notifications |
| autopilot/controller.cpp | Proportional, dual integral and derivative terms with separate error thresholds |
| autopilot/modes.cpp | Landing entry, simulation rate cap, beam distance, receiver and mode selection |
| autopilot/lateral.cpp | Heading, bank, yaw damping, roll rate and weighted pilot input |
| autopilot/vertical.cpp | Altitude capture, vertical speed, trim, pitch rate and landing attitude limits |
| autopilot/throttle.cpp | Speed and Mach targets, RPM control and takeoff power |
| autopilot/guidance.cpp | VOR course capture, beam intercept, glide slope and wind correction |
| autopilot/landing.cpp | Landing configuration, flare, braking and control restoration |
| ground/ground.cpp | Load factor, terrain orientation, surface offsets, brakes, contact dispatch and repair request |
| ground/contact.cpp | Ground clearance, steering, slip, suspension, touchdown and resultant forces and moments |
| ground/friction.cpp | Surface and gear coefficients, lateral slip curve, rolling resistance and differential braking |
| ground/limits.cpp | First impact, overload and overspeed exposure, gear inhibition and last flight state |
| dynamics/timestep.cpp | Accumulate short frames, cap the rate and subdivide long frames |
| dynamics/airdata.cpp | Wind transformation, density, Mach, dynamic pressure, overspeed and instrument updates |
| dynamics/airspeed.cpp | True and indicated airspeed conversions, pitot heat and icing |
| dynamics/airflow.cpp | Angles of attack and sideslip, their rates and the stall warning |
| dynamics/mass.cpp | Airframe ice, eleven tank positions, payload, inertia and gravity |
| dynamics/flight_instruments.cpp | Vacuum supply, attitude gyro drift and recovery, heading flag, magnetic compass and turn ball |
| controls/actuators.cpp | Electric and engine-driven output, loss, leakage and cutoff |
| controls/controls.cpp | Input response, weighted channels and overrides, trim, pressure-dependent deflections, actuator travel, indicators and saved inputs |
| controls/gear.cpp | Leg targets, failure selection, emergency pump, travel, warnings and automatic brakes |
| controls/feedback.cpp | Input force mixing and filtered output through module 16 |
| controls/surfaces.cpp | Actuator supply, automatic and differential spoilers, independent flap limits, locks and motion notifications |
| dynamics/configuration.cpp | Gear, flap and reference callbacks |
| dynamics/aerodynamics.cpp | Fixed-wing call order, drag, side force, total engine thrust and body resolution |
| dynamics/coefficients.cpp | Mach interpolation, angle tables, stall fraction and realism adjustments |
| dynamics/scales.cpp | Dynamic pressure, geometry, rate and surface factors |
| dynamics/lift.cpp | Four local wing angles, induced tail pressure and lift |
| dynamics/moments.cpp | Pitch, bank and heading moments including engine and off-centre load contributions |
| engine/piston.cpp | Per-engine update order, automatic start sequence and engine condition sampling |
| engine/combustion.cpp | Manifold pressure, boost, cylinder cycle, torque, shaft power and starter torque |
| engine/instruments.cpp | Control conversion, cylinder head, exhaust, oil, coolant, fuel pressure and instrument updates |
| engine/propeller.cpp | Blade angle control, absorbed power, shaft acceleration, static and forward thrust, induced velocity |
| engine/thrust.cpp | Engine type 4 centre tank consumption and thrust |
| dynamics/dynamics.cpp | Force and moment sums, body accelerations and velocity integration |
| dynamics/attitude.cpp | Quaternion integration, rotation matrix and world velocities |
| dynamics/position.cpp | Fixed-point coordinates and ground drift suppression |
| module/frame.cpp | Frame scheduling, both aircraft branches, integration and suspended updates |
| module/notifications.cpp | Ground alignment, crash model transitions, air data, wheel events and engine summaries |
| rotor/rotor.cpp | Rotor dispatcher, drive regulation, fuel and engine indications |
| rotor/main_rotor.cpp | Main rotor inflow, flapping, thrust, torque and in-plane forces |
| rotor/tail_rotor.cpp | Tail rotor blade motion, thrust, torque and drag |
| rotor/rotor_controls.cpp | Cyclic, collective and pedal inputs, fuel cutoff and engine state |
| rotor/rotor_forces.cpp | Stabilizer, fin and fuselage loads, rotor force projection and ground effect |
| module/state.cpp | Module imports and the upper 48 bits of each position coordinate |
| dynamics/velocity.cpp | Forward speed in knots, elapsed time and world/body rate callbacks |
| dynamics/tables.cpp | Binary search with linear interpolation and a two-axis grid lookup |
| engine/engine_controls.cpp | Engine snapshots, presets, ignition selection, starter timer, resets and reference RPM |
| engine/engine.cpp | Mach-dependent ram ratios and two engine fuel flow calculations |
| fuel/fuel.cpp | Feed availability for up to four engines in either record layout |
| fuel/supply.cpp | Shared and local engine feeds, automatic tank priority, crossfeed, flow estimate and leaks |
| fuel/tanks.cpp | Eleven tank masks, fuel level conversion, consumption and external tank state |

The grid uses row and column zero for coordinates. Retail selects the
following interval on an exact interior knot. At the final exact knot
it still reads the next sample with zero interpolation weight. Tests
provide readable padding for those accesses. The packed curve reader
assumes a nonempty sorted table. Names and units are inferred from the
descriptor tables, callers and conversion constants. The two lookup
routines pass the sampled numerical tests but still differ in code generation.

## Evidence and limits

The category 1 and 3 dispatcher at `0x2201A1D0` uses the first engine's
throttle lever for collective pitch and the propeller lever for rotor throttle.
The main rotor works through the pointer at `0x22020FD0` to a 20-double
state block at `0x22020F30`. Both rotors use the preceding step's coning
and flapping coefficients before updating the harmonics. The main rotor
switches its induced speed formula at a signed lateral velocity of 1.47.
With zero advance and zero inflow the internal induced angle can be NaN.
The original leaves that division unguarded. Rotor variable names and
the meaning of aircraft coefficients are inferred.

The drive controller at `0x2201A480` selects governed operation when
throttle is at least 0.95 and angular speed exceeds 39.5. Four six-point
curves relate power, fuel flow, turbine RPM and temperature. Tests replay
both sides of these thresholds and compare the entire first engine record.
The dispatcher test computes both rotors from synthetic aircraft parameters.
A separate force-resolution test supplies known thrust and drag inputs.

The direct frame replay runs both PE images from `0x22004CB0` with synthetic
aircraft, terrain and external module callbacks. It covers carried and split
frames, piston and rotor aircraft, pause, disabled simulation, clamp and
crash handling. During suspended demo playback only category 1 runs the
rotor dispatcher. The tests compare the previous position passed to the
frame callback, air data, contact events and the integrated motion. Control
feedback is compared numerically because the x87 results can differ by a
few units in the last place. These tests do not exercise loader startup.

Frame callbacks receive a 28-byte engine summary and a pointer to the previous
position and attitude. Local engine mode takes the highest power fraction and
system loss independently. The other mode divides the maximum RPM by rated
RPM. Wheel event 9 carries four words during contact. Only the first word is
defined when reporting loss of contact.

The simulation loop calls `PrepareTimeSteps` at `0x22004F30`. A frame below
1/31 second carries forward, a frame up to 1/16 second runs once, and longer
frames split into equal substeps. The rate multiplier is capped at four.

For aircraft categories 0 and 2, the call at `0x220011A0` computes the
induced tail pressure and four wing angles before refreshing aerodynamic
coefficients. The lift calculation uses all four wing angles at realism 100.
Lower settings use one curve with a modified post-stall falloff.
The replay calls the control dispatcher at `0x22001500` directly. Its first
call is the autopilot entry at `0x22010E27`. The
three axis routines share the nine-point response curve at `0x2201D118`.
The mixer at `0x2200683B` walks eight-byte records until mode zero. Mode
-1 skips a record and mode 2 overrides the weighted average unless its
value is 32767. The original computes the division even for an override.
The default second record supplies a nonzero weight. The mixer still
differs substantially in machine code. The comparison tests cover signed
inputs, weighted combinations and overrides with valid weights.

The actuator at `0x22002DC0` stops at a factor of 10 or above. The supply
routine reads up to four source pointers in the observed initialization
layout. Their physical type remains uncertain. The tests populate them
directly and intercept the flap motion notification at import offset
+0x4C, slot +0x44. The replay enters these routines through the control dispatcher.

The callback at Linkage +0x50 returns the private aircraft state at
`0x220267E0`. It includes the aircraft data pointer at +4, surface states
at +0xBB0, a control enable flag at +0xBC0 and station states at +0xBC8.
When controls are disabled, the three input axes are zeroed. Throttles
and the gear handle are restored. The retail code writes the gear handle
twice and does not restore the flap handle.

The gear routine uses `0x22021978` for three target positions. Its first
failure selection uses module 20 slot +0xA8. Tests supply samples at the
four decision boundaries and below the first threshold. They compare
the sequence of leg and warning notifications as well as positions.
The feedback test provides status flags for event 1 and captures two
filtered doubles for event 3. The conversion at `0x22021A00` uses the
current x87 rounding mode. Mach interpolation shares its low word.
The original force routine uses hand-written x87 and register operations.
Its machine code differs substantially from the C++ reconstruction.

For engine type zero, the frame loop calls `0x2200BEC0` and `0x2200DC10`
in that order. Each has a separate enable flag. The first samples engine condition,
reads the shared ENG records, updates the controls, calculates shaft
power and publishes instrument values. The second reads the scaled N2
speed and writes RPM, thrust, blade angle and induced velocity back to ENG.
The diameter at `0x220262F8` also enters the asymmetric yaw moment.

The cycle initializer at `0x2200D520` derives volumes and compression
factors from the cylinder data. The tests call it explicitly. A sixteen-step
comparison runs four engines, interrupts one fuel feed halfway through
and checks both private results and shared indications. Other cases cover
boost transitions, starter timeouts, cooling modes and stationary and
reverse airflow. The auto-start test sets the running flags explicitly to
isolate the sequencing logic. Curve capacities and physical field names
remain inferred. Cooling modes zero and one are the observed cases.

The engine thrust sum at `0x22007350` feeds the forward body force through
`0x22007D20`. The separate force and lever arm calculation at `0x22007D80`
has a distinct input block. Its physical source remains unidentified.

The shared fields use the FrontUI PDB layouts for GLOBAL, ENG and TANK.
Private names, coefficient meanings, curve capacities and source boundaries
are inferred. The private engine copy at Linkage +0x54 calls
FS6API.memory_copy with exactly 0x134 bytes. Each record has thrust at
+0xA4 and a 24-byte fuel feed at +0x11C. The copy index starts at zero.
The preset callback at +0x88 uses one-based engine numbers. Ignition
selection at +0x8C uses the engine mask from GLOBAL. Tests cover both
numbering schemes, the full copied record and the starter countdown.
The engine control names are inferred from the state transitions. The table at
`0x220228E0` selects the engine records in a different order from their
addresses. Focused engine tests seed these pointers explicitly. The
activation tests check their assignment against the original. The short interpolation routine at `0x2200F248` uses
register-based assembly helpers in retail. Its C++ reconstruction preserves
signed fixed-point arithmetic and differs in machine code.

The retail Linkage slots at +0x40, +0x44, +0x5C, +0x6C, +0x70, +0x90 and
+0x94 point to the indicated speed, initial pitch, reference speed, gear,
flap, angular reset and linear reset routines. These are individually
compared. The reconstructed DLL does not yet publish a usable Linkage table.

## Ground contact comparison

The dispatcher at `0x220086D0` updates nine records and conditionally a
tenth. The names of the contact points are inferred from their consumers.
The record covers fields through +0xBB. AIR contact records supply the initial
geometry and suspension parameters. The surface lookup tests cover all 17
codes and two out-of-range values for six combinations of gear and contact
type. The rolling and side force limits apply to all reverse speeds.

The repair path calls the module service before refilling oil and nine
installed tank slots. Empty slots and both external tank levels stay intact.
The reconstructed refill routine at `0x2200F040` uses C++ field accesses.
Its generated register allocation, addressing and branch lengths differ
from retail. The emulator compares all eleven tank records, oil, the
request and the counter across the speed and counter thresholds.

## Instrument and supply behavior

The vacuum pump at `0x220084E0` scales the first N2 value by multiplication
and uses integer division for the remaining engines. The comparison covers
both paths, the 300 RPM threshold, zero scale and gyro recovery. The turn
ball and magnetic compass use the shared GLOBAL fields named by FrontUI.

The fuel dispatcher at `0x220052B0` updates engine feeds in order. External
fuel overrides the selector. Crossfeed modes 12 and 13 compare pointers
against the shared engine records, even when private records are active.
The tests compare both layouts, including the estimate mode and the
quantity remaining in each internal tank after a leak.

At `0x2200AD9F` the original actuator routine loads an unwritten stack local
when an active source has an unknown drive or an electrical drive loses
power. The reconstruction uses a zero target for these undefined paths.
The actuator comparisons cover normal electrical power, the engine-driven
curve, leakage, a stopped source and the 700 RPM cutoff. The source update
runs after fuel consumption and affects the next step's actuator supply.

## Autopilot comparison

In the reconstructed autopilot block (`0x22010E00` through `0x22013206`),
`UpdateAutopilot` loads the shared state into EDI for `BeginLanding`,
`LimitAutopilotRate` and `UpdateGuidance`. The guidance routines inherit
EDI. Short assembly blocks preserve private calling conventions where
VC5 cannot express the inputs or outputs in C++. The integer limiters
operate on AX or EAX, the receiver lookup also sets ZF, and the 64-bit
distance helper returns EDX:EAX. `LimitCommand` takes the limit in ST(0)
and the command in ST(1). The guidance dispatcher scores 100% in reccmp
with differences in embedded addresses.

All 16 PID calls in the 14 caller functions select the controller in ESI
and pass the live error in ST(0). The two integrators reset at their
respective range boundaries. The derivative still contributes at its
boundary. Each integral is stored as a double, but the current command
uses the unrounded x87 value. The next step uses the stored value.
The heading loop keeps the command on the stack while `BankLimit`
reads EDI and pushes the limit. The vertical loop uses FISTP on the
speed difference before passing the integer error to the controller.

`EvaluateController` (117 bytes) and `BankLimit` (92 bytes) match in
reccmp. The only differing operands are absolute addresses of module
data, including three references to `g_stepSeconds` in the PID routine.
The surrounding C++ loops still differ in their generated code.
`UpdateCaptureLimit` also uses typed arguments.
The build enables `/Ob1` throughout SIM1 to inline explicit helpers.

The bank loop limits the angle contribution in EAX before adding the
roll rate contribution and limiting the sum. The pitch loop limits AX
after the bank correction and again after pitch rate feedback. The trim
callback gets a four-byte aligned stack for all four incoming alignments.
Earlier builds used `/Os` for the lateral unit. Compiler-generated frames and branch
layout still differ from the original in all three outer loops.

Altitude capture reads `plane0time.alt` from the GLOBAL passed in EDI.
The two unsigned altitude conversions take different slices of the
fixed-point product. The signed capture gain uses the full product before
the right shift. The inactive path clears both integrators and keeps the
previous error. Tests cover a separate import pointer, the 20,000-foot
pitch threshold and large selected altitudes.

The shared receiver definitions in `include/fs6/navigation.h` come from
FrontUI PDB types 0x10BC, 0x10E1 and 0x1215. The shared GLOBAL record holds
a pointer at +0x370. The receiver's signal strength, magnetic variation and
code are read at +0x18, +0x1A and +0x1C. Private controller names and
source boundaries remain inferred. The controller coefficients are
synthetic in the focused tests. Aircraft activation loads the controller
records and computes the bank limit slope.

The isolated tests supply the same EDI value in both images for entries
using that convention. Heading and bank logic read only the low byte of
`g_trackCourse`. Focused cases check that a nonzero high byte alone does
not trigger tracking. Other cases check x87 precision near half-unit
boundaries in heading and altitude commands and FISTP rounding of the
throttle during flare. The approach and automatic landing
replays enter both images at UpdateAutopilot and compare modes, commands,
engine controls, fixed-point results and callback arguments. The tests
supply longitude conversion, trigonometric results, bearing and course
deviation through emulated services. They exercise valid values for
nonzero step ticks, forward speed, beam distance and glide cosine where
the original divides by those quantities. They do not establish fidelity
of the external services or handling of invalid aircraft data.
