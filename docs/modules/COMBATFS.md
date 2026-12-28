# COMBATFS

> References to fixtures and behavioral checks below describe earlier builds.
> Those tools have been retired. Use the [build and comparison workflow](../building.md) for current results.

These subsystem notes record successive reconstruction milestones. Historical scores, test results and intermediate object names describe the revision under discussion. For current results use [the build and report commands](../building.md).

## Byte comparison checkpoint (2026-12-20)

All 494 functions in the reccmp report start at their original addresses.
484 have a JSON score of 1, and all 41 application vtable entries match in
reccmp. Raw comparison finds 458 identical spans out of 489 with PDB sizes.
Five entries lack a size. All 329 import slots retain the original DLL and
symbol at the original VA. The entire initialized range from 0x0041b000 to
0x0041c7a8 (exclusive) matches, including all 864 bytes of FS6API.
The previous checkpoint had 381/488 identical spans and 430 aligned entries.

The [comparison link without the debug directory](../building.md) reaches
481/489 identical spans and 96,822/97,106 identical bytes across the retail
code range [0x00401000, 0x00418b52). Its code map agrees with the PDB link.
Counting through the next entry or the end of `.text` gives 486/494
identical ranges. All five entries without a PDB size match by this measure.
The 284 differing bytes lie in eight functions.
All 6,376 bytes of `.rdata` match in [0x00419000, 0x0041a8e8). The
[DirectX GUID table](../toolchain.md#directx-6-sdk-library) ends at the
CRT scope table at 0x0041a8a0. `GUID_NULL` follows at 0x0041a8b0.
Correcting these addresses also makes all 15,942 bytes in
[0x00414a70, 0x004188b6) match, including the DirectPlay and hardware
selection functions. Both links now match all 7,758 bytes of `.idata`.

The following steps explain the import layout. Using the VC5 CRT for LINK and
adjusting the import requests raises the match in [0x00421000, 0x00422e4e)
from 2,342 to 4,865 of 7,758 bytes. Explicitly requesting the KERNEL32,
USER32 and GDI32 null thunks in the [linker response file](../../scripts/build/COMBATFS.imports.rsp)
raises this to 5,277 bytes. Requesting the MSVCRT null thunk before
`bsearch` and the CRT descriptor after `_adjust_fdiv` brings the count to
5,320. Both links retain all 329 IAT slots and their respective code
sections are unchanged. The hint/name records for `qsort` and `_XcptFilter`
now match at RVAs 0x22d06 and 0x22d6a. The `MSVCRT.dll` name moves from
0x00422d54 to 0x00422db8, 98 bytes past its retail address of 0x00422d56.
The [DirectDraw import library](../toolchain.md#directdraw-import-library)
brings the total to 5,322 of 7,758 bytes in both builds.
`DirectDrawCreate` and `DirectDrawEnumerateA` use hints 5 and 7. The
stock VC5 library gave 6 and 8, and the July 1998 DirectX 6 import
library gave 7 and 9.

[Ordering the import names](../toolchain.md#ordering-import-names) for
62 KERNEL32, 67 USER32 and 22 GDI32 entries increases the count to
7,278 of 7,758 bytes. Ordering 28 direct MSVCRT imports in seven groups
then restores the remaining 480 bytes, including the original position of
`MSVCRT.dll` at 0x00422d56. All 329 slots, 283 hints and 283 hint/name
RVAs match. The physical section including file alignment matches all
8,192 bytes. The two shared stub entries at 0x0040e2d0 and 0x00415f10
map to the source lines for `AddDialogPage` and `GetMemorySize` in the PDB.

Both links reproduce all 15 German resource payloads byte for byte, including
the cursor hotspots, all five icon images, both string blocks and the version
record. All 15 RVAs and code pages match. The [resource object builder](../toolchain.md#win32-resources)
reproduces all 880 directory bytes. The trailer after string block 1
uses the original 104-byte data asset and a generated length header.
All 12,368 bytes in [0x00423000, 0x00426050) match, as do all 12,800
bytes of the physical resource section including the final alignment fill.

The comparison link has the retail file size of 132,096 bytes and matches
131,802 bytes in the measured build. The PE header accounts for seven
differences across the initialized data size, checksum and two resource
size fields, plus three of the four timestamp bytes in this build.
The timestamp varies with each link. A VC5 `/release` test
produced a valid checksum but moved the first section from file offset
0x400 to 0x1000 and displaced every subsequent section. Explicit
`/align:4096` retained that displacement. VC5 ignored `/filealign:512`
with warning LNK4044.

The comparison link matches all 22,752 bytes in [0x00407190, 0x0040ca70).
`RouteAppWindowInput` scales the original point coordinates and applies the
ten-pixel hit-test margin directly to the local window rectangle.
Moving the two rectangles into an inline helper for drawing a single fixed
window reproduces the loads and stores in `CompositeFixedWindows`.

`RemoveTrailingPathSeparator` starts the last-character pointer at the
input, so an empty path goes straight to the comparison. The inline helper
uses `CharNextA` to skip DBCS trail bytes. All 16 local tests passed,
including four simulated DBCS cases. The tests checked the entire buffer
and one call each to the length and comparison routines. The comparison
call now starts at the retail address 0x0040caa1. Matching bytes in the
80-byte range increased from 25 to 32. VC5 saves an extra register and
emits 66 bytes for the 65-byte retail body. The normalized reccmp score
fell from 80.77% to 50% for this function and from 99.87% to 99.81% overall.

All 15,472 bytes in [0x0040cac0, 0x00410730) match, including all 1,612
bytes of `GetWindowPaletteConversion`. The two true-color loops extract
the dither column before expanding the channels. VC5 combines the three
inlined threshold reads into one. Sharing the RGB locals across the lookup
builders reproduces the stack offsets in both the cube and indexed loops.
The PDB link differs in four bytes across three references to the threshold
tables, which move by 0x58 bytes with the debug directory.

The 5,040 bytes in [0x004109e0, 0x00411d90) also match. `CreateSoundDevice`
uses a common status assignment after the DirectSound checks, and
`InitializeSound` reads the adjusted sample rate before setting block alignment.

`UnregisterSound` matches through the first 132 bytes. The reconstruction
tracks the address of the link to update, whereas retail keeps the previous
record in EAX. Both start at the root and preserve its next pointer on a
root match. Tracking the link restores the original position of the mutex
release and reduces differences from 119 to 36 bytes, all within
[0x00411e14, 0x00411e3c). All 6,004 bytes in [0x00411e3c, 0x004135b0)
match. The overall normalized reccmp score is now 99.80%. A local VC5
test with a recording allocator stub passed 28 checks covering list
positions, root and invalid handles, reference counts, disabled sound,
and recursive releases of shared and handle-backed sounds.

`CanUseHardwareBlit` matches all 192 bytes in [0x00414fc0, 0x00415080).
Explicit success and failure returns for the final `DDCAPS_BLT` test
reproduce the low-byte mask and shift in the retail code.
All 9,392 bytes in [0x00415600, 0x00417ab0) match in the comparison link.
The cursor and window paths use a shared inline helper to clip damage to
the display and update the overlay region. It saves the destination handle
before `SetRectRgn` and reads the source again for `CombineRgn`. VC5 emits
the retail register allocation for `ConvertCursorPalette` with a loop that
clears the fallback table, and for `GetAppWindowConvertedPalette` with one
loop index shared by all three formats. Declaring the destination coordinates
and dimensions before the source coordinates reproduces the address calculations
in `CompositeAppWindowImage`.

Declaring the font height, character set and weight before the scale and
object handle reproduces all 640 bytes from `GetApplicationFont` to the
next entry, including alignment padding. With the unused graphics surface
header removed and the color selection expressed as an inline function,
the standard `/Ob1` build matches 1,038/1,152 bytes for `PrintAppWindowText`.
Passing the packed color by const reference and using separate returns for
indexed and direct colors reproduces the order of the palette reads.
The remaining differences are 91 bytes in the lower text positions and
23 bytes in the direct color conversion at 0x0041395b.
Initializing the draw flags to zero and declaring the shadow rectangle in
its own branch reproduce the register reload order after `GdiFlush` in
`PrintAppWindowTextClipped`. All 800 bytes match, including padding.

`JoystickStringToCode` matches all 224 bytes when the input cursor is
initialized after loading the localized labels. `MergeDirtyRectangle`
matches all 144 bytes when each axis has a separate 16-pixel proximity
check before the rectangle is expanded.

The intervals ending at the next function entry now match in full for
`Dialog3DWindowProcedure` (1,008 bytes), `DispatchKeyboardInput` (272) and
`BuildMenuTree` (288). The keyboard release path checks the translated
event before dispatching it. Indexed menu access reproduces the reload of
the child pointer on the recursive path.

The palette cube uses an integer index. All 1,616 bytes including padding
in [0x00410090, 0x004106e0) match the comparison link.
A native check with simulated palette and allocation calls
compared 147,456 table entries with a scalar reference. It also checked
allocation failure, retry and cache reuse for each format.

All five CRT symbols without PDB lengths match in separate range checks
through the next entry, including alignment bytes. These spans are
`__setargv` (16 bytes), `__onexit` (48), `_atexit` (32),
`WinMainCRTStartup` (432) and `__setdefaultprecision` (32).

The module order pointer, two fixed-window counters and two input repeat
timings now use C COMMON storage. This also places three keyboard labels
at their retail addresses. The previous locations have no direct address
references in the checked retail code and data. Four reconstruction-only
reservations retain the unexplained zero-filled ranges at 0x0041c8b0,
0x0041c8c8, 0x0041c9e4 and 0x0041e540 (4, 4, 4 and 8 bytes respectively).
Their original purpose and object ownership are unknown.

`RegisterMouseSense`, `CreateMouseRectangleStates`,
`ValidateMouseRectangleChildren` and `PlayOpeningMovie` now match 192, 467,
109 and 707 bytes respectively. In the movie player the library handle
guards both assignment and use of the function pointer. Declaring the
rectangle and display dimensions before loading the library also matches
the register choices for centering the movie.

`InitializeApplicationRuntime` matches all 1,344 bytes through the next
entry. Separate physical and available memory checks share an inlined
failure path. Reading the preferred drive directly in the search helper
reproduces the byte load into CL. Including `application.h` before
`ui/window_classes.h` reproduces the order of the two device capability
queries with VC5. The comparison link now matches all 23,344 bytes in
[0x00401000, 0x00406b30).

`LockAppWindowImage` matches all 304 bytes. Handling flag 0x4000 separately
from the surface lock and assigning the pitch before the pixel pointer and
format reproduce the register choices. All 5,920 bytes in
[0x00411e90, 0x004135b0) match in the comparison link.

The build orders the DirectPlay storage object as a unit, placing its four
local helpers at 0x00415e30 through 0x00415e60. LINK folds identical service
stubs and the CRT math handler (see [toolchain](../toolchain.md)).
The inline startup dialog callback remains distinct from DumpScreen.
The [CRT archive order](../building.md#combatfs-link-order) places
`_ftol` at 0x004188c0 and `_except_handler3` at 0x004188c6. This fixes
the last differing operand in `PlayRegisteredSound`, `SetSoundRate` and
`RunWithArithmeticRecovery` in the comparison link. Their PDB counterparts
still reference shifted read-only data. All 4,368 bytes in
[0x00411e90, 0x00412fa0) and all 18,770 bytes in
[0x00414200, 0x00418b52) now match the comparison link.
Letting the MFC startup object pull in AfxWinMain places
its jump at 0x00418b34. WinMain now matches byte for byte in both links.
All 130 bytes in [0x00418ad0, 0x00418b52) match in the comparison link.

`LockGraphicsSurface` matches all 313 bytes. Assigning the Restore result
to the HRESULT used for Lock reproduces the register choices for the
surface vtable and the retry call.

The indexed converter now advances the source using row offsets and reuses
the horizontal coordinate. Its normalized score rose from 31.15% to 72.13%.
The isolated native pixel comparison passed 4,224 cases. The converter
still has instruction differences.

## Current build and report

The build produces `build/COMBATFS/COMBATFS.EXE`, `build/COMBATFS/COMBATFS.pdb`, and a linker map.
The report command discovers the original and the build artifacts and writes
`build/reports/COMBATFS.html` and `build/reports/COMBATFS.json`. Open the HTML report to inspect
function matches and assembly diffs. `_WinMainCRTStartup` scores 98.50%.
`__setargv`, `__matherr`, `__onexit`, `_atexit`, and `__setdefaultprecision` each
score 100% in reccmp, as do the linked MFC `WinMain`, `AfxInitialize`, and
termination-state constructor. CRT startup differs in the addresses of the
structured exception handling scope table and the _except_handler3 thunk.
The build links the
reconstructed memory, events, strings, DirectPlay, files, resources, record
arrays, module bookkeeping, graphics and window-mode subsystems alongside the
CRT and MFC library objects. All compiled production objects now link,
including the application lifecycle (`application.cpp`), central startup
(`application_startup.cpp`) and both window procedures (`main_window.cpp`,
`app_window_procedure.cpp`). `EstimateProcessorSpeed` (`0x004021D0`) keeps the
retail `CPUID`/`RDTSC` inline assembly under the project's inline assembly
exception; the VC5 inline assembler lacks both mnemonics, so they are emitted
with `_emit`. It scores 100%.
The link line lists `mfcs42.lib` and `mfc42.lib` before the local MSVCRT archive so that
global `operator delete` binds to MFC42 ordinal 825, as in retail.
All sources compile with the STRICT SDK handle types that MFC requires, so
the module uses `/D_AFXDLL` and addresses inherited g_app members directly.
Module-wide `/Ob1` expands MFC's inline AfxGetInstanceHandle in startup.
The checkpoint above includes library functions and compiler initializers.
The application vtable starts 88 bytes late in the PDB build because of
the debug directory in `.rdata`.

All 662 bytes of `GetJoystickData` match at the respective entry points
0x0040cef0 in both images. Earlier differing bytes in
`GetFileNameLength`, five in `ShowDialog` and one in
`CreateStreamingSoundBuffer` all fall within COFF relocation fields.

`ApplicationWindowProcedure`, `HandleApplicationCommand` and
`ChildWindowProcedure` now match the original starts and aligned sizes.
All three aligned spans match byte for byte, including relocations.
VC5 merges the separate key-down
and key-up dispatch paths in the main window. The child window compares
`wParam` with 2 at 0x004054ca and dispatches menu initialization on
`WM_INITMENU` (0x116) at 0x00405613.

VC5 LINK orders public functions using `COMBATFS.order`. The two MFC startup
groups use a merged code section because the compiler-generated local
initializers cannot be named by /ORDER. These groups reproduce the window
and application initialization sequence at 0x00401000 and 0x004010b0.
The section names and linker directives are reconstruction choices.

All 329 import slots resolve to the original DLL and name or ordinal at the
original VA. Import name offsets still differ. All 6,056 bytes in
[0x0041b000, 0x0041c7a8) match, including the CRT initializer table and FS6API.

The shared C storage in `application_storage.c`, `palette_cache.c` and
`window_state.c` uses the [COMMON object order](../building.md#combatfs-link-order).
The virtual end of `.data` matches at 0x00420a0c. In the comparison link
without the debug directory all 205 annotated `g_` symbols found in the map
have their original VA. The two dither matrices and display mode format
are local constants absent from the public map. The byte comparison of the
first 368 bytes of read-only data covers all three.
The third palette cache at 0x0041fe70 is inferred from the release sequence
and alignment. Only its lookup pointer is directly observed.

The [DirectX 6 SDK library](../toolchain.md#directx-6-sdk-library) contains
379 GUIDs. Of the 371 consecutive 16-byte slots in the original range
[0x00419170, 0x0041a8a0), 366 have a value in this library. The generated
table preserves all five interface IDs used by the application at their
verified addresses in the link without the debug directory.

| SDK symbol | Original VA | Comparison VA |
| --- | --- | --- |
| IID_IDirectDraw4 | 0x004191b0 | 0x004191b0 |
| IID_IDirect3D3 | 0x004194c0 | 0x004194c0 |
| IID_IDirect3DHALDevice | 0x004194f0 | 0x004194f0 |
| IID_IDirectPlay4A | 0x00419d10 | 0x00419d10 |
| IID_IDirectPlayLobby3A | 0x00419dd0 | 0x00419dd0 |

The comparison set includes CRT data annotations. Executable-wide coverage
requires a verified count of original functions: reccmp's current percentage
uses the annotated/discovered comparison set, not all retail executable code.

## Memory subsystem

`src/COMBATFS/memory/memory.cpp` reconstructs fourteen routines with verified entry
addresses and reccmp annotations. Names are inferred. The stack cleanup at
each parameterized entry establishes an x86 `__stdcall` interface. The CRT
sort/search adapter is `__cdecl` and invokes the supplied `__stdcall`
comparator. The shared comparator pointer deliberately preserves the original
non-reentrant behavior.

With VC5 `/O2 /Ob0`, thirteen routines score 100% in reccmp: heap creation,
heap destruction, block release, block move, block comparison, sorting,
the comparator adapter, binary search, process-heap validation, and memory
initialization/termination, allocation and block exchange. `FillMemoryBlock`
scores 73.68%; the code VC5 generates for its ordinary `memset` call differs
in argument narrowing and instruction scheduling.
These are normalized function comparison scores, not whole-file byte identity.
The linker uses `/OPT:NOREF` to retain reconstructed functions before their
application callers are available. `/Ob0` preserves the separate helper calls
observed in the retail executable.

Allocation at `0x0040E700` retries after dispatching event `0x20012`. Policy 4
returns failure immediately; other policies show string resource 9 and call
`ExitProcess(0)` if the retry fails. Block exchange at `0x0040E940` uses a
temporary allocation and three moves. Application instance and shared text
storage are defined in `application_state.cpp` with their verified addresses.

`memory_reallocation.cpp` reconstructs `0x0040E7A0` and now links against the
real `CloseApplication` at `0x00409950`, scoring 100% in the main report. Policy 4 restores the original pointer
on failure; other policies retry using the current output pointer after the
recovery event. Without callback intervention that pointer is null. A second
failure displays the error and requests application shutdown, then returns
zero. The tests preserve this asymmetry rather than substituting the allocation
routine's immediate process exit. Its behavioral tests substitute shutdown so allocation-failure cases do not
close a real application window.

Heap validation preserves the retail fixed array of twenty handles and its
unchecked returned count. It is not a hardened replacement for the original.

## Record arrays

`record_array.cpp` reconstructs all twelve entries from `0x00412A20` through
`0x00412D40`. All twelve now link in the normal build and score 100% in both
the main and separate instrumented test-image comparisons.

This subsystem is a verified C ABI, represented by `RecordArray`: every
routine receives the state pointer on the stack, removes its stdcall arguments,
and operates on seven fields initialized directly in the retail data section.
Its layout is count, capacity, growth increment, record size, iteration depth,
pending-removal flag, and storage pointer, at successive four-byte offsets.
It has no observed constructor, destructor, or vtable. Growth adds the configured
increment; appending clears the new record; count reset retains the storage.
Lookup supports either inline bytes or bytes reached through a pointer field.

Callbacks receive a record and context and may stop either traversal direction
by returning a non-null opaque pointer. The pointer return types are independently
verified by the `FS6API` procedure records in the shipped `FrontUI.pdb`; earlier
integer reconstructions of the callbacks and iterators have been corrected.
Deletion during traversal records the array and index in
the shared queue at `0x0041C5B0`. On traversal exit, matching queued entries are
processed from the back. The reconstructed code deliberately retains the
original unchecked indices, forward copying, and nested-iteration quirk:
an inner traversal can requeue a deletion while clearing the array's pending
flag, leaving that deletion queued after the outer traversal ends.

The memory test injects OS allocation failures and checks retry arguments,
pointer preservation, recovery callbacks, error display, exit versus shutdown,
and block exchange. Successful allocation uses actual Windows heap operations.
Record tests cover growth, zeroing, both lookup modes, invalid access indices,
both iteration directions, stopping callbacks, deferred removal, count reset,
storage release and the nested-iteration behavior.

## Event and string services

### Library provenance check

The shipped `english/FrontUI.pdb` contains the complete `FS6API` type: 216
members occupying 864 bytes. Its field offsets map to the provider table at
retail VA `0x0041BC80`. This independently identifies the string routines as
the following simulator API providers. The API field names are verified;
the reconstruction's local function names are still inferred.

| FS6API field | Table VA | Provider VA |
| --- | --- | --- |
| `string_copy` | `0x0041BF28` | `0x00410DD0` |
| `string_copy_n` | `0x0041BF2C` | `0x00410E00` |
| `string_concatenate` | `0x0041BF30` | `0x00410E20` |
| `string_length` | `0x0041BF38` | `0x00410EA0` |
| `string_compare` | `0x0041BF3C` | `0x00410EC0` |
| `string_compare_ignore_case` | `0x0041BF40` | `0x00410F00` |
| `string_strip_char` | `0x0041BF48` | `0x00410F20` |
| `string_char_next` | `0x0041BFB8` | `0x00411070` |
| `string_char_previous` | `0x0041BFBC` | `0x00411080` |

The check scanned all 112 available VC5, MFC and installation `.lib` archives,
including their 32,493 executable COFF sections. None contains the nine wrapper
bodies at a defined code entry. A positive control finds retail `__onexit`
in `MSVCRT.LIB`'s `build\intel\dll_obj\atonexit.obj`. `FrontUI.lib` is an import
library for `FrontUI.dll` and supplies no corresponding static implementations.
The PDB also references `simsui.lib`; that archive is not present locally, and
its mention in FrontUI's module list does not establish ownership of EXE code.

The underlying string operations already use the supplied CRT or Windows APIs.
The EXE imports `MSVCRT.dll`; bounded copy and case-insensitive comparison call
that DLL directly. The ordinary copy/append/compare/length source calls compile
to the observed code with VC5 optimization. The FS6API entry points have their
own stdcall ABI, and some add behavior, such as null handling for string length.
Replacing them with the standard cdecl CRT entries would not preserve that ABI.
Known CRT startup and MFC support objects are already linked from their supplied
libraries. No new static implementation archive was identified by this check.

This establishes the wrappers' API roles, not which original object files or
internal library supplied them. Different builds or unavailable simulator SDK
archives remain outside the archive-body search. Before reconstructing further
groups, check imports, available archive symbols/bodies and the shipped PDB's
API types; use an identified library when it supplies the required implementation.

The provenance evidence is reproducible with the general-purpose tools:

```powershell
.venv/Scripts/python.exe scripts/analysis/export_api_table.py `
  'original/Combat Flight Simulator/COMBATFS.EXE' `
  'original/Combat Flight Simulator/english/FrontUI.pdb' `
  FS6API 0x41bc80 --output analysis/api_table.json
.venv/Scripts/python.exe scripts/analysis/find_library_functions.py `
  'original/Combat Flight Simulator/COMBATFS.EXE' `
  tools/vc5/DEVSTUDIO/VC/LIB tools/vc5/DEVSTUDIO/VC/MFC/LIB original `
  --function 0x410dd0:0x410e00 --function 0x418860:0x418890 `
  --symbol _strcpy --output analysis/library_matches.json
```

The archive tool supports repeated `--function START:END` and `--symbol`
arguments. It ignores relocated addresses/call targets and trims trailing
alignment padding, but otherwise requires the instruction bytes to match at
a defined code symbol. Matches are candidates to inspect; an absent match
does not exclude a differently compiled library version. `export_api_table.py`
retains the PDB's procedure and argument-list records alongside each mapped
field, so future signatures can be checked against actual interface evidence.

### Reconstructed providers

`events.cpp` implements the two-argument stdcall callback dispatcher at
`0x00401AE0`, idle suspension/resumption, command posting/sending, and posting
the exit command. The dispatcher returns zero without an installed callback.
Resumption dispatches event `0x20013` before clearing the suspension flag.
Command wrappers deliberately discard the Windows return value. All six
functions score 100% in reccmp.

`strings.cpp` implements all eleven `string_*` FS6API providers: VC5 CRT string
operations, Windows `CharNextA`/`CharPrevA`, duplication, character removal and
middle elision. Ten score 100%; `ShrinkString` currently scores 80.51%. Null
input is accepted by the length and duplication wrappers, as in the original.
Character removal is reconstructed with an ordinary `strcpy` call. VC5's
generated forward-copy code matches the retail instructions, including the
overlapping-buffer case. This supports the reconstruction but does not prove
the spelling of the original source. Duplication allocates `length + 1` bytes
through the recovered memory API and copies with the imported `lstrcpyA`.

Middle elision at `0x00410F60` alternates suffix and prefix characters around
the `...` marker, counting the terminator in the destination capacity. The
reconstruction preserves its surprising copy-result check: normal non-null
destinations cause the shortened-string path to return failure and leak its
temporary allocation. Tests check the produced text and error result, then
explicitly release that allocation in the fixture. The remaining assembly
differences concern local storage and loop code generation.

## Resource strings

`resources.cpp` reconstructs eight routines at `0x00410B60` through `0x00410DB0`:
file-based registration, registration of a loaded module's own resources, unregistration, buffered and
allocated string lookup, registry traversal, registry release and the lookup
callback. All eight now link in the normal build and score 100% in the main
and test-image comparisons.

The registry at `0x0041C510` is a record array of module handles with growth 32.
Registration of a module's own resources finds its active module record by
`Linkage` address, rejects missing or zero-reference records, and copies the
loaded handle into the resource registry and caller's output.
File-based registration starts with the executable directory at `0x004200E0`,
appends resource string `0x9052`, combines the requested base name, and appends
the observed `.fll` extension before `LoadLibraryA`. A failed load removes its
new registry entry and nulls the caller's result. The test's code-free FLL has
the same PE resource layout as its resource-DLL fixture and is released explicitly
after unregistering, because registry removal does not unload it.
Lookup visits it in reverse order, so the latest provider with the requested
resource wins, then falls back to the language module at `0x0041C8EC`. The
callback returns the Windows character count through the generic table API's
opaque pointer result. The allocated variant uses a 1024-byte local buffer,
sets its output to null first and allocates only when lookup returns a nonzero
length. Registry deletion and release do not call `FreeLibrary`.

The tests build two code-free resource DLLs with the supplied VC5 resource
compiler and use the actual Windows resource loader. They check precedence,
fallback, truncation, missing IDs, allocated output, traversal, unregistration,
registry cleanup and that DLLs remain loaded after registry removal.

If the VC5 resource compiler has not yet been extracted:

```powershell
tar -xf tools/VCPP-5.00.iso -C tools/vc5 `
  DEVSTUDIO/SHAREDIDE/BIN/RC.EXE DEVSTUDIO/SHAREDIDE/BIN/RCDLL.DLL
```

Before reconstruction, the six resource bodies and both added string bodies
were checked against all 112 available libraries. No corresponding code entry
matched; the known CRT positive control continued to match. The PDB's API table
also establishes the public resource service roles and callback conventions.

## Module loader and dialog definitions

`modules.cpp` reconstructs 25 routines covering the core module registry,
registration, name/ID/Linkage lookup, reference counting, recursive import
binding, prioritized initialization, remaining initialization, and global
teardown, directory scanning and configuration-driven startup. Twenty-four score
100% in the isolated test-image comparison; `BindBuiltinImports` scores 100%.
They now link in the normal build with the same matching scores. Internal FS6API
registration at `0x00408CE0` and discovery orchestration at `0x00408A00` are
reconstructed but await the actual internal service table for linking. The subsequent runtime
startup at `0x00408A90` is reconstructed and tested.

The module ABI uses exported writable data named `Linkage` and optionally
`ImportTable`. The original `FS6LINK` and `DLGTBL` names and layouts are recovered
from `english/FrontUI.pdb`, rather than treating those tables as virtual classes.
`FS6LINK` is 24 bytes: ModuleID, a no-argument initialization callback, a
no-argument deinitialization callback, flags, priority, and a dialog-table pointer.
The callbacks use the verified stdcall convention. `DLGTBL` is 12 bytes: dialog
ID, a two-pointer callback returning an opaque pointer, and flags. Import
records contain an ID and linkage pointer and end at ID zero. The internal
20-byte module registry records contain name, ID, DLL handle, linkage pointer
and reference count; these local record names are reconstructed.

File registration probes `Linkage`, copies the file name and ID, and registers
dialog metadata. It either retains one DLL reference or immediately releases
the probe handle. Re-registering the exact same name leaves the record unchanged.
Lazy acquisition marks a record referenced before binding its dependencies,
calls its initializer and clears that callback. Final release calls its
deinitializer, releases dependencies and clears the handle and linkage.
Import release preserves the retail behavior of leaving cached pointers intact.
Error checks remain those observed in the executable; lazy acquisition assumes
the registered DLL will load and export valid linkage.

Startup import binding caches linkages for already loaded records without
incrementing their reference counts. Nonzero priorities are sorted descending,
preserving registration order for ties. Those initializers run first; remaining
initializers then run in registry order. Teardown runs zero-priority callbacks,
then the priority list in reverse, clears consumed callbacks, releases DLL
references, frees names and destroys the registry. The priority-list allocation
is freed, while the retail count is left unchanged.

Runtime startup first binds the executable's built-in import records for module
IDs 2 and 4, loads `[AutoInitModules]` from the configuration file, binds the
loaded imports, and runs initialization. The section buffer grows in 1024-byte
steps when the Windows profile API reports truncation. Entries are uppercased;
keys beginning with `MODULE` register the text after `=` with `keepLoaded` set.
Directory scanning uses `FindFirstFileA`/`FindNextFileA`, skips directories and
registers each remaining match. Both scanning and the INI loader score 100%.
The built-in binding helper retains a normal array loop; its remaining diff
includes a retail check against the known non-null table address and different
loop code generation.

`dialog_registry.cpp` reconstructs `0x0040B150`, also at 100%. It copies each
nonzero-ID `DLGTBL` entry into the registry at `0x0041C000`, retaining module ID,
source-table index and flags. Modeless message dispatch is now implemented;
dialog creation and the modal dispatcher remain unfinished.
Together with module-owned resource registration, these changes add 23 fully
matching entries to the test report.

The tests build two code-bearing fixture DLLs exporting the actual C data ABI.
They exercise missing DLLs and missing Linkage exports, exact-name lookup,
duplicate registration, ID lookup, dialog metadata, recursive dependencies,
reference retention, initialization exactly once, imported linkage values,
module-owned resource registration, descending priority insertion, zero-priority
initialization, reverse deinitialization and global cleanup. Observer handles
keep the fixture DLL counters readable until assertions finish; all fixture
references are then released.

Both groups were checked against the 112 available libraries before source
reconstruction; no corresponding body was found, while the CRT positive control
matched. Windows loader operations use the existing system import libraries.

## Path assembly and file types

`paths.cpp` reconstructs the `file_path_make` provider at `0x0040BA40` and its
trailing-separator helper at `0x0040CA70`. It combines optional drive, directory
and file components in a 520-byte local buffer, supplies `:` for a one-character
drive, inserts separators where observed, removes one trailing directory
separator, and rejects output lengths of 260 or greater. Building in place is
supported by the temporary buffer. This is a simulator-specific four-argument
operation, not the CRT's five-argument `_makepath`.

The path builder scores 100% in both reports. The separator helper scores
57.89%; it preserves DBCS-aware traversal via `CharNextA` and case-insensitive
comparison but omits an observed unused `StringLength("\\")` call. No dummy
operation was added to force that code shape. Tests cover drive punctuation,
separator insertion, empty components, missing output, single-separator
removal, and the output-length limit. FLL tests exercise in-place assembly.

Additional startup tests use an isolated INI file larger than 1 KiB, verify
growth to a 2 KiB section buffer, binding of built-in IDs 2/4, single initialization
of dependencies, teardown, and a real fixture-directory scan. These seven new function bodies were
checked against the available libraries first; none matched, while the known
CRT positive control did.

Seven further path/type routines are reconstructed at `0x0040B9C0`,
`0x0040BB90`, `0x0040BCC0`, `0x0040BD60`, `0x0040BE50`, `0x0040C8F0`, and
`0x0040C9D0`. Their bodies had no matches in the same 112-library scan; the
`__onexit` positive control still matched. The component splitter explicitly
imports `_splitpath` from `MSVCRT.dll` in the retail executable, so its CRT
implementation is reused through `msvcrt.lib`. It is not reimplemented or
replaced with a static CRT build: the original uses the DLL runtime.

`file_types.h` recovers all 48 original `FILETYPE` enumerators from
`FrontUI.pdb`, including `TYPE_ADDON_BASE = 45`, `TYPE_ALL = -1`, and
`TYPE_DIRECTORY = -2`. The 45 built-in extension strings and their ordering are
verified directly against the executable. Registration uppercases its writable
input, reuses existing IDs, and grows the array for new extensions. Splitting
registers an unknown extension only when the caller requests a type output.
The UNC special case returns `\\server` as the drive and keeps the share in
the directory output; it walks characters with `CharNextA`.

Six of these seven routines score 100% in the test report. `FindFileType`
scores 98.98% because reccmp labels the end-of-table pointer comparison as a
string reference: the retail table ends exactly where the `.CDP` string
begins, while the rebuilt table has a different neighbor. Its instruction
sequence otherwise matches. No layout padding or dummy operation was added
to alter that result. The three independent helpers in `paths.cpp` also score
100% in the main report. `file_types.cpp` and `path_split.cpp` now also link
in the main image, where FindFileType reaches 100% with the real neighboring
tables available to reccmp. Tests cover null/empty inputs, optional outputs, UNC
splitting, known and unknown extensions, duplicate registration, registry
growth, invalid addon IDs, and explicit cleanup of test-owned allocations.

## File records and native I/O

`files.cpp` reconstructs fourteen functions: existence, creation, directory
creation, opening, closing, reading, writing, attribute get/set, position
get/set, size get/set (`0x0040B410` through `0x0040B970`), and typed-path
allocation (`0x0040C830`). Each body was checked against the 112 available
libraries before reconstruction. None matched; the CRT `__onexit` positive
control did. Native operations are calls to the imported Win32 APIs, and
ordinary CRT string operations remain compiler-supported library calls.

The original API uses an opaque `AFILE*`, not a C++ stream interface. The PDB
contains its forward declaration and stdcall service signatures, but no
complete `AFILE` layout. Its 16-byte implementation record is recovered from
EXE allocations and accesses: native handle at offset 0, owned path at 4,
`FILEMODE` at 8, and `FILETYPE` at 12. Member names are inferred. `files.h`
keeps that layout private and recovers the original `FILEMODE` and
`FILEPOSITION` enumerators from the PDB. A compile-time layout check verifies
the four fields against the retail ABI.

Open modes use exclusive access, with append seeking to the end of an existing
file. Closing frees both the owned path and the record even if `CloseHandle`
fails. Reads record an OS error, while writes do not. Position setting checks
the unsigned distance against file size even for relative origins. Size setting
restores the original position and does not check the native operation results.
Directory creation retains the observed path allocation leak on failure;
tests reclaim that allocation explicitly without changing production behavior.

Thirteen routines score 100% in the test report; `CloseFileRecord` matches
once CloseHandle's result is kept in a local. `AllocateTypedFilePath` scores 94.29%
(the compiler orders the two string-length calculations differently). These
functions now also link in the main image with those matching scores. Tests exercise
real isolated files, all four open modes, exclusive
sharing, append/EOF, nullable transfer counts, read/write access errors,
attribute conversion, seek limits, truncation with position restoration,
missing files, invalid types, and allocation cleanup.

## File search, transfers, and disk space

Seven additional services implement search open/next/close at `0x0040BE80`,
`0x0040C040`, and `0x0040C170`, delete/copy/move at `0x0040C190`,
`0x0040C1E0`, and `0x0040C270`, and free-space queries at `0x0040BD80`.
No bodies matched the 112 available libraries; the CRT positive control did.
Win32 implements the native operations, and search results use the imported
CRT `_splitpath` rather than a replacement parser.

`file_search.h` recovers the complete original `FINDDATA` result: 260-byte
`filename`, `FILETYPE filetype`, `ULONG filesize`, and `int file_writable`,
272 bytes in total. The private 332-byte search state holds a Win32 find
handle, `WIN32_FIND_DATAA`, type, and prefetch flag; its layout and the public
result offsets have compile-time checks. Searches prefetch the first result,
skip `.` and `..`, strip extensions from file names, and preserve complete
directory names. Directory results do not set `file_writable`. Unregistered
file extensions leave the result's previous `filetype` unchanged and are not
automatically registered. A typed pattern can still return a directory with
that extension. Failed opens leave the caller's search output unchanged.
As in retail, a non-null directory argument is assumed to be nonempty.

Copy and move take the destination name/type pair first and the source pair
second; this is verified by the native API argument order. Both refuse to
overwrite existing destinations. The free-space API uses the original
`UINT64` two-`ULONG` structure (`lo`, `hi`), recovered from the PDB and checked
for size and offsets. It selects the application's drive when no path is
supplied, zeros the output on native failure, and preserves the 32-bit
cluster-size multiplication before the 64-bit free-cluster multiplication.

Five new functions score 100% in the test report, search opening 99.38%, and
the free-space routine 54.70%. The remaining differences concern instruction
scheduling in opening and stack-frame/64-bit arithmetic code generation in
the disk query. These services now also link in the main image with those
matching scores. Tests use an
isolated directory, verify full and filtered enumeration, directory metadata,
unknown extensions, end-of-search, missing/invalid searches, copy collision,
move collision, destination-first argument order, file contents, read-only
deletion failure, missing files, invalid types, and successful/failed drive
space queries. All temporary files and directories are removed.

## Name validation and temporary names

Four further services implement temporary-name generation (`0x0040B320`),
filename validation (`0x0040C300`), path validation (`0x0040C3F0`), and filename
length calculation (`0x0040C4D0`). Their bodies had no matches in the same
112-library scan, with the CRT control still matching. The length routine
calls the retail-imported `_fullpath` implementation through `msvcrt.lib`.

`validation.h` recovers the original 39-value `MD_ERROR_TYPE` enum from
`FrontUI.pdb`. Both validators return `MD_ERROR_EMPTY_STRING` (4099) for an
empty string, -1 for null or disallowed characters, and 0 otherwise. They
walk characters through `CharNextA`. Filename validation rejects
`" & * / : < > ? \\ |`; path validation allows colon and backslash but rejects
the other eight characters. These lists do not reject spaces; spacing here
only separates the listed characters. The simulator's rules accept control
characters, reserved device names, and trailing dots/spaces that a native
filesystem validator might treat differently.

Temporary-name generation reconstructs a directory from the optional input
path, or uses the application's directory when none is provided. It calls
`GetTempFileNameA` with an empty prefix, deletes the created file, and removes
the final four extension characters. The returned name is consequently not
reserved by an open file or an existing placeholder. Intermediate path helper
results and deletion errors remain unchecked, as in retail.

Filename length includes the extension corresponding to the requested type.
A drive-qualified input is measured directly without normalization. Relative
inputs rebuild the directory through an `a.x` placeholder and `_fullpath`,
then append the original basename and the requested type's extension. That
branch drops any extension already present in the input, unlike the direct
branch. The helper frees its allocated path and writes -1 to the length
output on failure. Repeated cleanup blocks express the retail error handling
without `goto`.

Both validators and temporary-name generation score 100%; the length routine
scores 75.54% with different error-branch layout. The validators are linked
into the main comparison executable; name generation and length calculation
are test-linked with their file/type dependencies. Tests cover every non-NUL
ASCII character, empty/null inputs, relative and drive-qualified lengths,
extension handling, invalid types, overlong assembled names, explicit/default
temporary directories, native failure, and removal of the temporary files.

## Aborting file services

`files_abort.cpp` reconstructs the original `file_open_abort`, `file_read_abort`,
`file_position_set_abort`, and `file_close_abort` services at `0x0040C6F0`,
`0x0040C720`, `0x0040C770`, and `0x0040C7B0`. All four have the PDB-verified
void return type and score 100% in the test report. Their shared helper at
`0x0040C680` is reconstructed in `file_errors.cpp`. No bodies matched any of
the 112 available libraries; the CRT control did. These are simulator-specific
wrappers around the reconstructed file services and imported Win32 operations.

The helper loads resource IDs `0xF520` (close), `0xF521` (open), `0xF522` (seek),
or `0xF523` (read), appends a newline and filename when the pointer is non-null,
shows an `MB_OK` message using the application's 256-byte title buffer at
`0x004207C0`, and calls `ExitProcess(1)`. It preserves the unchecked resource
load and fixed 1 KiB message buffer. Open failure supplies the caller's name;
read and seek failures supply the record's owned path, or a null name for a
null record. Close failure copies the name before freeing the path and record;
null close supplies an empty non-null name, preserving a trailing newline.

The verified private `AFILE` layout now lives in `files_internal.h` because
both file translation units access it. This is a reconstructed internal header;
the public header retains the original opaque contract. Production error and
abort objects now link in the main image, including a 100% comparison of the
native ReportFatalFileError body. Tests include the real
message-helper source with only `MessageBoxA` and `ExitProcess` substituted;
that helper is explicitly excluded from byte-match claims in the test report.
The four measured wrappers link as ordinary production objects. Test resource
strings distinguish the four IDs, message/caption checks verify composition,
and a caught test-only exception verifies exit code 1 without displaying a
window or terminating the test process. Success paths, missing opens, null and
access-denied reads, oversized/null seeks, null closes, and forced native close
failures are exercised. Adding the real neighboring helper address also gives
the filename-length comparison its proper original function boundary.

## Read-only file mappings

`files_mapping.cpp` reconstructs `file_memory_map` at `0x0040CAC0` and
`file_memory_unmap` at `0x0040CBB0`. Both score 100% in the test report. No
bodies matched the available libraries; the CRT control did. The services use
the imported Win32 file-mapping implementation, accept only `OPEN_READ`, and
close the file and section handles after creating the view. A non-null size
output receives the low 32 bits of native file size before mapping is tried.
Mode/output-pointer rejection preserves the outputs; later failures clear the
view, while failures before size retrieval preserve the size output.

The retail code compares `CreateFileMappingA`'s result to -1 rather than NULL;
this behavior is preserved. An empty file consequently proceeds with a null
section handle through the failed view operation and native handle-close call.
Unmapping ignores the native result, clears a supplied view, and returns zero
even for null inputs. Tests verify mapped bytes, file size, simultaneous read
views, optional size output, repeated/null unmaps, rejected writable mode,
invalid types, missing files, and empty files, then remove the fixture. The
objects remain test-linked with the other file/type dependencies.

## Structure evidence from FrontUI.pdb

The PDB's module list describes the FrontUI DLL build, including
`TrainMissions.obj`, `Settings.obj`, `PilotLog.obj`, `FrontUI.obj`, and
`..\include\release\dlgglob.obj`. It also lists import libraries for
`SIMSUI.DLL`, MFC, and the CRT. These paths establish FrontUI's translation
units and a shared include component; they do not establish COMBATFS's
original source filenames or prove static ownership of its services.

Shared interface types are stronger cross-module evidence: `FRONTUIIMPORT`
contains typed entries for `FS6API`, `GLOBAL`, and `FS6LINK`; the DLL exports
`ImportTable` and `Linkage`. The reconstruction therefore preserves the
verified C module contracts and public enum names in headers, keeps opaque
implementation state private where the evidence supports that, and keeps
COMBATFS implementation files under `src/COMBATFS/`. FrontUI UI classes and
its object-file names are not used to invent an EXE class hierarchy or source
tree. Current COMBATFS translation-unit filenames remain reconstructed names.

## Display settings

`display_settings.cpp` reconstructs the display-change worker, its synchronous
thread wrapper, fullscreen/desktop settings and default window geometry.
All five routines score 100% in the main comparison image. The worker preserves
the first `ChangeDisplaySettingsA` result even if its width/height-only fallback
succeeds. The caller waits for the worker and closes its handle; its second
stdcall parameter is present in the retail ABI but unused. Display dimensions,
mode state and the shared profile path have verified data annotations.
The broader window-mode transition and graphics lifecycle remain incomplete.

`window_notifications.cpp` now supplies the original window visitor
(`0x00408550`), floating-window adapter (`0x004085B0`), and graphics-message
callback (`0x00415600`). All three are linked into the main comparison image
and score 100%. Their bodies had no matches in the library scan. The visitor
enumerates children of a valid parent, then all current-thread top-level
windows with class `MSCFSFLOAT`. Child enumeration honors the supplied
callback's FALSE result; the floating-window adapter always continues after
calling it. Graphics message `0x46C` is posted asynchronously, while other
messages are sent synchronously, with the current DirectDraw pointer as LPARAM.
The VC5 SDK leaves WNDENUMPROC's parameters unspecified; the subsystem uses
the verified two-argument callback type and casts only at those SDK
boundaries.

`window_test.cpp` creates only hidden windows in its own process and tests
class filtering, child enumeration, callback stopping behavior, null/invalid
parents, synchronous delivery, queued delivery, and the graphics pointer
payload. It never creates a DirectDraw device or changes display settings.
The new visitor/callback remove dependencies of the graphics surface lifecycle;
surface/device creation remains required by window-mode restoration
at `0x00404200`, and hence by the real application shutdown path.

`graphics_clipping.cpp` reconstructs clipper attachment (`0x00417660`),
detachment (`0x00417700`), and the requested-window service (`0x00417760`).
All three are linked into the main executable and score 100%. The available
libraries contain no matching bodies, while the CRT positive control matches.
The implementation uses the supplied `ddraw.h` COM interfaces directly:
`IDirectDraw::CreateClipper` and `FlipToGDISurface` occupy slots 4 and 10;
`IDirectDrawClipper::Release` and `SetHWnd` occupy slots 2 and 8. Retail
argument pushes verify the signatures separately from those slot offsets.

Attachment requires an active flip chain, records the requested active window,
and switches away from a different active window first. On the native clipper
path it clears `WS_CLIPCHILDREN` on the main window, creates a clipper, binds
that clipper to the main window (not the supplied window), and flips to the GDI
surface. Detachment restores the style bit, releases the owned clipper, clears
the active window, and sets a three-frame overlay redraw count. Capability bit
4 bypasses the native clipper operations while retaining the window state.
Native HRESULTs remain unchecked, as in retail. Changing the requested window
while the previous requested window is active first detaches it; a subsequent
call attaches the new request. External active-window state is preserved when
it does not equal the prior requested window.

The hidden-window test now derives mock objects from the SDK's complete
abstract COM interfaces. It checks creation/binding/flip counts, exact reference
ownership, repeated attachment, replacement, repeated detachment, capability
fallback, style restoration, main-window binding, and delayed window requests.
`graphics_abi_test.cpp` separately compiles the SDK's C vtables and checks the
four offsets and function pointer signatures, independently of those mock
classes. No real DirectDraw device is created. The fullscreen cleanup and its
bitmap ownership record are now supplied by the release group described below.

## DirectDraw adapter selection

`graphics_adapters.cpp` reconstructs eight functions at `0x00414C40`,
`0x00414C60`, `0x00414D20`, `0x00414D40`, `0x00414DB0`, `0x00414E00`,
`0x00414E40`, and `0x00414F20`. All are linked into the main executable and
score 100%. No bodies matched the 112 available libraries; the CRT control
did. The available VC5 `ddraw.lib` supplies the original-style import thunks
for native `DirectDrawCreate` and `DirectDrawEnumerateA`; these DLL services
are not reconstructed.

Enumeration dynamically prefers `DirectDrawEnumerateExA` with flags 7 and
falls back to `DirectDrawEnumerateA`. Both adapters preserve the caller's
callback result. For a primary device with at most one reported monitor, the
code temporarily creates DirectDraw, queries `IDirectDraw4`, gets its device
identifier, and substitutes a nonempty native description during the callback.
It releases both temporary interfaces. Monitor count starts at -1; nonzero
values trigger a fresh `GetSystemMetrics(SM_CMONITORS)` call, while zero
disables subsequent queries. API failure, unavailable interface, empty
identifier data, and multi-monitor state preserve the enumeration description.

Selection compares names case-insensitively against the native device name
and the composed display name. A `\\.\` device name is displayed as
`description (device name)`. Null/empty selection creates the primary device
directly. Successful primary creation returns flags 3; GUID-bearing `display`
or `\\.\` devices return flag 1, and other named devices flag 4. Enumeration
continues after creation failure and stops on success. Failed/missing selections
clear the output pointer and return zero. The fixed 128-byte name buffers and
unchecked copies remain as observed. Context field layouts are compile-checked.

The retail IID at `0x004191B0` identifies `IDirectDraw4`, absent from the bundled
VC5 headers. `directdraw_compat.h` supplies its complete 28-method public
interface declarations, the extended enumeration callback, and the 1064-byte
`DDDEVICEIDENTIFIER`, checked against installed Windows SDK 10.0.26100.0
`um/ddraw.h`. Pointer-only newer surface/description types are forward-declared;
no unobserved implementation or vtable placeholders are supplied. The build
does not require the installed newer SDK. Its IID bytes, identifier offsets,
and the retail `GetDeviceIdentifier` call agree with these declarations.
The independent C-interface compile check verifies slot 27, total slot count,
descriptor size, and the method signature.

`adapter_test.cpp` compiles the production source with loader, enumeration,
monitor, and device creation calls substituted. Complete SDK-derived mock
interfaces verify IID requests, zeroed identifier input, temporary and returned
reference ownership, extended/legacy enumeration, callback cancellation,
fallbacks, single/multi-monitor behavior, case-insensitive raw/composed names,
all three success flags, invalid output pointers, missing matches, and failed
creation. No real device is created in the tests. The broader graphics
initializer at `0x004151F0` is now reconstructed as described below; adapter
creation alone does not establish an initialized renderer.

## Hardware settings, automatic selection and surface operations

`hardware_settings.h` recovers the complete shared `HARDWARE_SETTINGS` C ABI
from FrontUI.pdb type `0x134c`, field list `0x134b`. Original members are
`Device[128]`, `const GUID* DriverID`, `Mode[40]`, ULONG fields `Options`,
`ModeW`, `ModeH`, `ModeC`, `ModeZ`, `Memory`, and `char** List`. Compile-time
checks verify its 200-byte size and all nonzero member offsets. The retail
object at `0x0041E558` now uses this type; the former separate selected-driver
and option globals are its fields. Global names and file organization remain
reconstructions.

`hardware_selection.cpp` reconstructs `0x00417AB0`, `0x00417B30`, `0x00417C00`
and `0x00417C20`, all at 100%. Selection requires the HAL GUID, a valid hardware
description, and perspective/linear texture support. It retains the static HAL
GUID pointer, copies the 252-byte descriptor and masks render depths to `0x500`.
It ignores software descriptions and continues enumeration after a match.
Adapter selection retains the first successful name while searching for
suitable 3D hardware; a hardware match replaces it. With 3D disabled it stops
after the first callback, even on creation failure. Failed named-adapter
creation in the 3D lookup clears the name and retries the primary adapter.
Temporary COM references are released; returned pointers are used regardless
of QueryInterface/EnumDevices HRESULTs.

`hardware_options.cpp` reconstructs individual HARDWARE-section option writes
(`0x00417CC0`) and reads (`0x00417D40`), both at 100%, using native Windows
profile APIs. Values matching defaults remove the key; overrides store `1`
or `0`. Reads preserve unrelated flag bits. The complete settings loader and
central renderer initializer are described below.

`graphics_surfaces.cpp` adds palette application (`0x00415770`, 100%) and
surface filling (`0x00415C90`, 76.92%). Palette application requires an 8-bit
fullscreen primary surface and adapter flags containing bit 1 but not bit 2.
It creates or updates the palette and attaches it even after creation/update
failure. Fill calls native Blt with COLORFILL and WAIT, initializes only the
effect size/color consumed by those flags, and returns true only for DD_OK.
It does not restore lost surfaces or retry. Its remaining diff concerns the
boolean return sequence. None of these eight bodies matched the available
112 libraries; the CRT onexit positive control matched.

New tests substitute device creation/enumeration with complete SDK COM
interfaces to verify capability filtering, name fallback, GUID pointer
identity and reference balance. The capability fixture checks palette failure
paths and full/rectangle fills, including lost-surface and nonzero-success
HRESULTs. Independent C-interface checks verify slots, signatures and DDBLTFX
layout. The option tests use an isolated native INI file under build/tests
to verify defaults, deletion, nonzero reads and preservation of other flags
and sections. No test creates a native renderer or changes the display mode.

## 3D device descriptions and graphics capabilities

`graphics_capabilities.cpp` reconstructs device-description enumeration
(`0x00415080`, `0x004150D0`), selected texture support (`0x00415110`), available
texture memory (`0x00415170`), display-mode reporting (`0x00415810`), and the
hardware-blit suitability check (`0x00414FC0`). All six are linked into the
main executable. Three score 100%, display-mode reporting 96.00%, memory
checking 88.31%, and blit checking 95.87%. The remaining differences concern
register selection, initialization/return scheduling and
an unnecessary byte mask in the original; no dummy mask was added. None of
the bodies matched the available libraries; the CRT control did.

The retail IID at `0x004194C0` verifies `IDirect3D3`. `direct3d_compat.h`
supplies its complete 12-method SDK interface and the 252-byte DX6
`D3DDEVICEDESC`; the corresponding legacy VC5 declaration is smaller. It reuses
the supplied `d3dtypes.h` types and copies public capability declarations from
the installed Windows SDK, with unused pointer-only interface types forward
declared. The DirectDraw compatibility header also supplies the 380-byte
`DDCAPS_DX6` and 16-byte `DDSCAPS2` used at the observed calls. Structure sizes,
texture-field offsets, vtable slots, and argument signatures are independently
compile-checked. The older GetCaps declaration receives the newer versioned
record through its common prefix and explicit dwSize, as required by that ABI.
No device implementation or guessed vtable entries are supplied.

Description lookup compares the complete GUID, prefers a hardware description
with nonzero dwFlags, otherwise copies a valid software description, and stops
on the matching GUID even if neither description is valid. The wrapper clears
only output dwFlags before enumeration. Selected-device support requires
configuration bit 4, a selected GUID, perspective texture support, and linear
texture filtering in the selected triangle capabilities. The queried global
3D pointer now has the verified `IDirect3D3*` type instead of its previous
IUnknown-only view; existing release behavior remains byte-matched.

Texture-memory checking queries `IDirectDraw4::GetAvailableVidMem` with
`DDSCAPS_TEXTURE`, initializes its outputs to zero, releases the temporary
interface, and accepts zero/unknown capacity or at least 0xC0000 bytes. Native
HRESULTs remain unchecked. Display-mode reporting queries the primary surface
or falls back to screen GetDeviceCaps, multiplying BITSPIXEL by PLANES. RGB555
masks turn reported 16 bits into 15. Blit suitability rejects bank-switched
memory unless 3D and a greater-than-8-bit mode allow that flag to be ignored;
it also rejects NOHARDWARE, nonzero free memory below 0x25800 bytes, and missing
BLT capability. It preserves zero-memory and unchecked native-error behavior.

The capability tests use complete mock COM interfaces and substituted screen
queries, without devices or display changes. They verify full descriptor
copies, hardware/software preference, absent descriptions, lookup stopping,
texture flags, mode fallback, RGB555/RGB565, failed surface/capability/memory
queries, exact memory boundaries, capability rejection, and temporary interface
release. Window restoration and the production shutdown path now link with
the file/module groups, as described below.

## Shared simulator state and graphics initialization

`global.h` recovers the complete 4888-byte `GLOBAL` C interface from FrontUI.pdb
type `0x12fe`: all 682 fields and the supporting by-value structures/enums.
The header contains 33 data definitions, with original names and types;
pointer-only dependencies remain forward declarations. Sizes and every data
member offset are checked by VC5. Four-byte packing is supported by observed
double fields at four-byte boundaries, including `_engine_fuel_vars` offset
12. Overlapping PDB members require anonymous aggregates; their nesting is a
reconstruction, not proof of the original source spelling. No unknown fields
are replaced by guessed byte padding. The generic exporter rejects unsupported
records and emits compile-time checks rather than silently accepting a layout.
Regenerate with:

```powershell
.venv/Scripts/python.exe scripts/analysis/export_data_types.py `
  analysis/frontui_symbols.txt 0x12fe include/fs6/global.h `
  --external DLGTBL --include fs6link.h
```

`hardware_settings.cpp` reconstructs loading (`0x00417D90`, 74.55%) and saving
(`0x00417FA0`, 100%). Both use the verified 13-record option table (12 options
plus terminator) at `0x0041C658`. Loading clears the entire settings record,
uses native profile APIs or table defaults, then performs adapter/3D selection.
Disabling DirectDraw suppresses automatic adapter selection but does not
independently suppress the later 3D selection. Mode parsing uses atoi and
lowercase `x` separators; zero depth defaults to 16. If either dimension is
zero, both are replaced by 320x200 when the imported GLOBAL.perf_mode is 1,
otherwise 640x480, and Mode is rewritten. Complete dimensions preserve the
original Mode text; negative atoi results remain unsigned field values.
ModeZ is retained even when dimensions are replaced. Module import ID 2 has
the verified GLOBAL ABI, whose first six fields match FS6LINK. The writable
built-in import table now resides in `module_imports.cpp` so settings can link
independently of module discovery and application lifecycle initialization. This does not initialize
the actual GLOBAL module at application startup.

Saving writes the device/mode and option overrides, or deletes the complete
HARDWARE section for defaults. It posts message 0x46f to the main window and
returns zero regardless of profile/notification failures. Isolated native INI
tests cover defaults, selection sequencing, every option, mode parsing,
perf_mode-dependent dimensions, section preservation and persistence. Selection
and notification are substituted; the profile APIs are real.

`graphics_initialization.cpp` reconstructs `0x004151F0` (76.16%) and links it
without production stubs. It preserves reentrancy handling during cooperative
level changes; existing healthy surfaces return early, while restored surfaces
receive palette application and notification. Failed restoration continues to
recreation. Newly created adapters use the configured name in fullscreen mode
and primary fallback when needed. Non-native adapters require 3D and enable
page flipping when accepted. Cooperative-level, missing-3D, display-mode and
surface-creation failures preserve the observed cleanup paths. Display mode
falls back to 640x480x16; fullscreen mode 2 uses that mode immediately while
the configured dimension globals retain their loaded values. A newly created
DirectDraw interface must provide IDirect3D3 even if 3D texture support is later
rejected and that interface released.

Flip-chain creation requires the canonical static HAL GUID pointer, not merely
an equal GUID value. It requests one or two back buffers, with a primary-only
surface fallback. The unused back-buffer-count field is retained on fallback,
as observed. Successful flip chains are filled and flipped to GDI; fill/flip
failures do not change success. Palette application and message 0x46c window
notification complete initialization. The 256-entry palette at `0x0041B22C`
is zero-initialized in the retail file. The remaining matching differences
include structured restoration flow, merged return paths and register choices.
The library scan found no matching body for the loader, saver or initializer;
the CRT positive control matched.

`graphics_initialization_test.cpp` substitutes OS/device creation and subsystem
boundaries, using complete SDK COM interfaces. It covers early returns,
primary/back-surface loss and restoration, recreation, reentrant calls,
adapter rejection/fallback, cooperative-level and QueryInterface failures,
display-mode fallback, failed surface creation, both back-buffer counts,
noncanonical GUID pointers, fullscreen mode 2 and error-mode handling. Separate
tests exercise the real reconstructed release and capability routines. Native
graphics initialization has not been run, and the executable still lacks the
application lifecycle and other routines needed for a playable simulator.

## Window-mode transitions and application close

`window_mode.cpp` reconstructs fullscreen entry (`0x00403F30`, 80.19%),
window restoration (`0x00404200`, 100%), and hardware presentation state
(`0x00416FE0`, 100%). `application_control.cpp` adds the original FS6API
application-abort entry (`0x00409950`, 100%) and fullscreen setter
(`0x00409A80`, 100%). The shared PDB confirms the latter two return types and
argument ABI. The five bodies did not match the available library scan; the
CRT positive control matched. Production uses the native Win32 and existing
DirectDraw APIs, without replacement implementations of those services.

Fullscreen entry queries event 0x2001c through a writable BOOL parameter.
The output flag, configured dimensions, application mode and compatibility
override determine fullscreen state 1 or 2. Changing between those states
with configured dimensions exactly 640x480 updates the state without repeating
the transition. A real transition remembers the active popup and, on first
entry, maximization state, window rectangle and style. It clears the extended
style, removes the normal frame/min/max controls, applies popup/system-menu
style, selects menu visibility, and sizes the window to the screen. It then
releases/reinitializes graphics and applies fullscreen display settings. These
calls retain the observed order and transition-depth counter. Depending on
adapter flags, it repeats the screen-sized window positioning. It posts
WM_QUERYNEWPALETTE, WM_SIZE and 0x472, drains queued WM_ACTIVATEAPP messages
when foreground/main windows belong to the same thread, restores a distinct
active popup, and updates hardware presentation. Renderer failure does not
abort the remaining transition.

Window restoration returns immediately when already windowed. Otherwise it
restores desktop display settings and transfers current WS_CLIPCHILDREN and
WS_DISABLED flags into the saved style while forcing WS_VISIBLE. It restores
the menu unless disabled, clears the fullscreen/saved-style state, and
releases/reinitializes graphics. Event 0x2001c then selects either a computed
default rectangle or the observed off-screen position (20000,20000), followed
by removal from the topmost band. The saved rectangle/maximization state is
not applied directly by this routine; later application message handling is
still incomplete. The three posted notifications and generation/depth updates
remain in original order. Extended style is not restored here.

Hardware presentation changes apply only to an active flip chain with a
nonzero graphics-window state and DirectDraw interface. Enabling sets state
1 and a three-frame overlay redraw count. Disabling state 1 changes it to 2,
increments the display generation, flips to GDI and redraws the main window.
Repeated disabling does nothing. Application abort sets the shutdown flag,
leaves fullscreen through the real setter, sends WM_CLOSE synchronously, and
returns TRUE regardless of the message result. This API requests closure; it
is not the complete application teardown implementation.

`window_mode_test.cpp` substitutes every native window/display operation and
observes geometry, style/menu changes, event outputs, queue draining, popup
activation, notification ordering, compatibility-mode selection, repeated
transitions, hardware presentation guards, and shutdown. It creates no native
window and changes no display mode. Existing tests still exercise the real
reconstructed resource/module/file code and hidden-window graphics release.
The completed CloseApplication dependency permits all previously test-only
production subsystem objects to link into COMBATFS.EXE. The application class
still lacks its three lifecycle definitions and remains excluded; a playable
application is not established by this expanded comparison image.

## Application timing, identity and default sizing

`application_services.cpp` reconstructs visibility (`0x00409930`), the cached
idle interval (`0x004099B0`), local date/time (`0x004099D0`), native window and
instance retrieval (`0x00409BF0`), and the application GUID (`0x00409C10`). All
five score 100% in the main report. The API names and signatures are supported
by the shared FS6API table; implementation names are inferred. Visibility is
the logical OR of the application's stored visibility flag and compatibility
display override. Timer retrieval reads the interval maintained by the message
loop, without querying a native clock. The loop itself remains unfinished.

`GetApplicationTime` (`0x004099C0`) directly returns the native timeGetTime
value through WINMM.LIB, an import library for WINMM.dll. It does not
reimplement clock behavior or link the Windows implementation statically.
VC5 emits the same six-byte indirect import jump as the retail entry. Reccmp
classifies it as an import thunk and excludes it from regular function scores;
both PE images were independently checked for the jump opcode and resolved
WINMM.dll!timeGetTime target. The library scan's many short-body matches for
this jump and other constant/global getters are not evidence of shared library
ownership. Nontrivial visibility, date conversion, window-data and sizing
bodies had no library match, and the CRT control matched.

The original `DATETIME` type comes from FrontUI.pdb type `0x1530`, field list
`0x152f`: six unsigned-short fields named year, month, day, hour, minute and
second. Its 12-byte size and all member offsets are compile-checked. Conversion
uses GetLocalTime and omits SYSTEMTIME's day-of-week and milliseconds. Window
and instance outputs retain their required non-null pointers and write order,
including aliased outputs. GUID retrieval returns the writable 16-byte retail
GUID object, whose initial bytes are verified at `0x0041BFE0`.

`SetDefaultApplicationSize` in `window_mode.cpp` (`0x00409AA0`, 100%) requests
a 640x480 client area while windowed, using the current style, actual menu
presence and extended style through native AdjustWindowRectEx. It resizes with
SWP_NOMOVE, SWP_NOZORDER and SWP_NOACTIVATE. Fullscreen skips resizing. Both
paths post WM_SIZE and return zero, regardless of adjustment/position/message
failures, as observed. The code uses an ordinary composed native API call.

`application_services_test.cpp` substitutes only clock/date APIs to verify
tick wrap-boundary values, independent cached intervals, all visibility flag
combinations, the complete date conversion with surrounding guards, output
aliasing and GUID identity/value. The window-mode fixture also checks default
sizing with/without menus, fullscreen bypass and ignored native failures. No
test changes the system clock or a native window size. The complete MFC
lifecycle remains dependent on unfinished startup and window-management code;
these services do not establish a running application.

## Modeless dialog messages and palette state

`dialog_messages.cpp` reconstructs modeless updates (`0x0040B130`), message
dispatch (`0x0040B1A0`), registry release (`0x0040B1C0`), per-dialog message
processing (`0x0040B1E0`), a null-terminated window-list filter (`0x0040B250`),
and the update callback (`0x0040B2C0`). Updates, dispatch, registry release and
the update callback score 100%; per-dialog processing scores 92.11% and the
window-list filter 73.33%. The remaining differences concern conditional
returns and iterator/register allocation. No dummy instructions are added.

The retail active-dialog array at `0x0041C020` contains verified eight-byte C
records: a borrowed pointer to registered dialog metadata and an HWND. The
records are managed by the original RecordArray ABI. Invalid windows release
their module reference, restore palette state unless metadata flag 8 is set,
and remove their record through the array's deferred-removal mechanism. Valid
windows receive synchronous message 0x464; message processing then calls native
IsDialogMessageA and returns the first consuming record. The HWND is reloaded
after the synchronous message, so a change made during that call is observed.
The update callback always returns null and visits all records. Registry
release frees active and definition arrays without destroying windows or
releasing module references itself; callers must already have handled those
lifetimes. Dialog creation and the complete modal loop remain unfinished.
The separate window-list helper tries TranslateAcceleratorA before
IsDialogMessageA for each HWND and stops at the first successful call.

`palette_state.cpp` reconstructs palette mode changes (`0x0040FD60`, 100%),
color conversion (`0x0040FE40`, 86.41%), and cache release (`0x004106E0`, 100%).
These are real application routines calling native GDI/Win32 services. None
of these nine dialog/palette bodies matched the available library scan; the
CRT positive control matched. Palette changes increment the display generation
and update hardware presentation before querying RASTERCAPS. RC_PALETTE devices
retain the requested mode and rebuild the conversion table. Returning to the
normal mode also selects/realizes the borrowed system palette. The window is
redrawn afterward. Other devices clear the palette mode and release caches.
Both paths dispatch event 0x100f8 or 0x100f9 according to the requested mode.

The base palette at `0x0041B630` uses the native LOGPALETTE header with version
0x300, 256 entries and initially zero color data. `PaletteDefinition` provides
fixed storage for that variable-length C ABI; its size and color offset are
compile-checked. The RGBQUAD output table at `0x0041FA40` changes only RGB
bytes, leaving each reserved byte untouched. Dimming produces half-luminance
grayscale using integer weights 299/587/114. In normal mode, entries 10..105
and 118..245 become a tint with red/green factors 210/255 and 53/255 of integer
luminance and zero blue; other colors are copied. Source flags are not copied.
The remaining conversion diff concerns arithmetic scheduling and registers.
Cache release frees four owned allocation pointers and deletes/nulls the
owned halftone palette; it preserves the borrowed system palette. Cache
formats remain opaque until their allocating/converting routines are recovered.

The dialog fixture uses production heap and record-array code with substituted
native dialog and module/palette boundaries. It verifies early consumption,
invalid-window cleanup, flag-8 suppression, deferred compaction, HWND reload,
accelerator precedence and registry-release behavior. The palette fixture uses
fixed expected values for primary colors, white/black and every conversion
range boundary, plus reserved-byte/source-flag checks for all 256 entries.
Its screen operations are substituted, while memory allocations and GDI
palette creation/deletion are real. Repeated cleanup preserves ownership and
the borrowed palette remains usable. No fixture changes a screen palette,
creates a visible dialog or changes the display mode. The application message
loop itself remains unfinished.

## DirectSound setup and sound lifetime

The sound module was written in C. Compiled as C++, the same source caches the
vtable pointer across COM calls and orders loads differently; retail reloads
`lpVtbl` before every call, as the C `IDirectSound*_X` macros do. All sound
functions therefore live in one C translation unit, `sound.c`, in retail address
order. The per-file names below describe the original subsystem split and now
refer to sections of `sound.c`; the percentages there may be out of date, so use
the reccmp report for current scores.

`sound_device.cpp` reconstructs availability (`0x004110A0`, 100%), device
creation (`0x004111D0`, 82.05%), initialization (`0x004112D0`, 95.48%), and
buffer-error mapping (`0x00411540`, 100%). It uses the complete IDirectSound
and IDirectSoundBuffer declarations already supplied by the VC5 SDK; no custom
COM vtables or replacement audio implementation are introduced. DSOUND.DLL is
loaded dynamically and DirectSoundCreate is resolved with its native signature.
The available 112-library scan found no matching body for these nine sound
routines, while the CRT onexit control matched.

`sound.h` recovers the original TSOUND enum, SOUND_REQUEST and SOUND_STATUS
names/fields from FrontUI.pdb, plus the stdcall two-opaque-pointer completion
callback. The public sound handle remains opaque. `sound_internal.h` models
the private 388-byte heap record using WAVEFORMATEX, DirectSound interfaces,
reference counts, streaming state, callbacks, a 260-byte filename and a next
pointer. Names are inferred; the zero-initialized field at offset 0x54 still
has an unresolved role. Sizes and all member offsets are compile-checked.
Four-byte packing places the rate double at 0x5c. No constructor, instance
vtable or C++ allocation is evidenced for this C handle ABI. The static record
at `0x0041E3A8` also stores the primary format/buffer and acts as the list
sentinel: its next member at `0x0041E528` is the sound-list head, rather than a
separate overlapping global.

Initialization reads SOUND Channels, SamplesPerSec, BitsPerSample and
AllowIdiotProofing through native profile APIs. When normalization equals 1,
channels become 1 or 2, rates below 11025 become 11025 and rates above it become
22050, and sample widths become 8 or 16. The exact equality cases are retained;
this is not a general nearest-supported-rate policy. Block alignment and byte
rate are derived afterward. Device creation uses priority cooperative level
and a primary/volume-control buffer. SetFormat, GetFormat and looping Play
results are ignored; GetFormat writes back into the stored format. Failure
statuses 3..7 distinguish missing DLL, missing export, creation failure,
cooperative-level failure and primary-buffer failure. Partial device resources
are retained for the observed later cleanup paths.

`sound_lifetime.cpp` adds shutdown (`0x00411470`, 100%), completion polling
(`0x004114E0`, 97.67%), handle validation (`0x00411CF0`, 100%), buffer release
(`0x00411D30`, 100%), and unregistering (`0x00411D90`, 55.00%). Validation
searches the sentinel and linked records without dereferencing an unknown
handle. Unregistering follows shared/handle source references recursively,
decrements counts, clears the caller's handle even when a reference remains,
and frees the record/data only at zero references. Shared data is not freed
twice. Buffer release and list removal use the original mutex calls, whose
return values are ignored. FILE_NODSB skips buffer release entirely; streaming
buffers reset stream state and the previous cursor when released.

Polling saves the next link before invoking a completion callback, so that
callback can unregister/free its own record. It clears the pending flag first
and calls only after successful GetStatus with neither PLAYING nor LOOPING.
BUFFERLOST alone does not suppress completion. Shutdown drains the list and
releases the DirectSound interface, unloads its DLL and closes the mutex.
It does not explicitly release the sentinel's primary buffer or clear the
stored DLL/mutex handles. A waveOutGetNumDevs result of zero sets the no-device
flag but initialization continues; that flag is not reset by later successful
enumeration and suppresses shutdown/unregister cleanup. These observed quirks
are retained rather than repaired. The remaining matching differences concern
descriptor setup, iteration/return structure and register allocation.

`sound_test.cpp` substitutes every audio device, loader, profile and mutex
operation using complete SDK interface mocks. Production heap code manages
actual test records/data. Tests cover each initialization failure, exact format
normalization boundaries, ignored errors, primary-buffer ownership, disabled
devices, recursive shared references, deferred final release, invalid handles,
stream state, repeated completion polling and self-unregistering callbacks.
Fixture cleanup explicitly releases resources the original leaves behind.
`sound_abi_test.cpp` independently checks C vtable counts, observed slots and
signatures, SDK record sizes, shared public types and private field offsets.
No native sound DLL/device is opened and no audio is played. The
application lifecycle and timer-startup integration remain unfinished;
this is the audio setup/lifetime part of the application-loop dependencies.

`sound_controls.cpp` reconstructs rate (`0x00412240`), volume (`0x00412320`),
panning (`0x004123B0`), and status (`0x00412450`), all at 100%, plus stopping
(`0x004124B0`, 85.45%). The shared FS6API signatures confirm opaque handles,
double rate, signed LONG volume/pan and SOUND_STATUS output. The library scan
found no matching body for these five routines and matched the CRT control.
They call the existing DirectSound interfaces and native InterlockedExchange.

A rate of zero selects the original sample rate. Other rates multiply it and
add 0.5 before the original compiler's integer conversion; no range clamp is
added. The stored ratio changes even without a DirectSound device, while the
native frequency changes only when that device exists. Volume subtracts 10000
before storage and the native call. Panning always stores the requested value,
but updates its separate native-pan field only with a DirectSound device.
Both retain their state changes when native calls fail and distinguish invalid
parameters, unavailable controls, priority requirements and other errors.

Status clears the required output first, ignores handle validity if no device
exists, and otherwise returns only DSBSTATUS_PLAYING. It does not consult the
no-device flag or reject FILE_NODSB by type. The other controls retain their
separate availability/type guards and error codes. Stop accepts null, clears
the playing flag atomically after validation, and leaves pending completion
callbacks intact. For a looping streaming sound it lets streaming drain rather
than calling Stop immediately. Other valid buffers are stopped directly, with
the observed native error result. Missing devices/buffers preserve their
successful no-op paths. The remaining stop diff concerns guard/return layout
and register allocation, not an omitted DirectSound operation.

`sound_controls_test.cpp` links the actual production control/lifetime objects
and uses complete SDK interface mocks to observe native arguments/results.
Fixed cases check half-step and negative rate conversion, zero/original rates,
volume offsets, unclamped pan, every native error mapping, positive nonzero
HRESULTs, failed calls retaining state, missing devices/buffers, type/handle
guards, status-bit filtering and streaming-stop deferral. Native interlocked
updates operate on test-owned state. Independent C-vtable checks also verify
the volume, pan, frequency and stop slots and signatures. No audio device is
opened and no audio is played.

## RIFF reader and Wave data loading

`riff_reader.cpp` reconstructs an owning C++ file-reader class: constructor
(`0x00409260`), destructor (`0x00409270`), Open (`0x00409280`), ReadHeader
(`0x004092B0`), FindChunk (`0x004092E0`), ReadChunk (`0x004093C0`) and SkipChunk
(`0x00409450`). Class/member names are inferred. Its 16-byte layout is a file
pointer, an eight-byte chunk header, a readiness bool and alignment. The
ECX-based calls, destructor and automatic lifetime in the wave loader support
a C++ class rather than a C function-table object. It uses the reconstructed
file services, which call native Win32 I/O; no MMIO library is used by this
reader. Five methods score 100%; FindChunk scores 78.72% and ReadChunk 58.54%.

The destructor closes any opened file, including after a short initial header.
Open is used once per object; repeated Open does not first close the previous
file. Container lookup consumes RIFF/LIST type IDs and reads the first child
header. Ordinary selection marks the current header consumed until ReadChunk
or SkipChunk loads another one. The implementation retains the retail flat
scan, without a stack of container boundaries or new malformed-file checks.
FindChunk skips unmatched ordinary chunks by their unrounded length, while
SkipChunk rounds to an even length. This distinction can make an odd-sized
unknown chunk interrupt a search. ReadChunk allocates even-rounded storage
and compares rounded transferred bytes, accepting a missing final padding byte
or, for even declared sizes, one missing final payload byte. Optional string
termination follows the rounded storage length. A successful chunk read remains
successful even if fetching the next header reaches EOF. These are observed
behaviors, not a replacement general-purpose RIFF parser.

`wave_data.cpp` reconstructs `0x00409480` (55.62%). It finds RIFF/WAVE, fmt and
data chunks, rejects zero source block alignment, and returns a separately
allocated PCM buffer. Existing PCM format fields/data are copied. Other formats
use the original SDK's Audio Compression Manager calls through MSACM32.LIB,
an import library for the Windows implementation. No codec is reimplemented.
The destination is PCM16 with the source channel count/sample rate. The native
stream-size result determines allocated/reported capacity; cbDstLengthUsed does
not replace it after conversion. Prepare/convert failures free the output but
retain the size value. Successfully prepared headers are unprepared before
stream closure; those cleanup results are ignored. Temporary source buffers
are freed on the normal paths. None of these eight bodies matched the available
libraries; the CRT control matched.

Sampler chunks provide optional byte-offset loop bounds. The loader uses the
first loop when loopCount is nonzero and treats samplerData as an offset before
that loop, matching the binary. It accepts forward, unlimited loops with ordered
sample indices and both byte offsets strictly inside the output. Later valid
sampler chunks can replace earlier bounds. LIST/INFO parsing optionally allocates
INAM title text when SOUND_REQUEST bit 1 is set; other INFO chunks are skipped.
A zero request leaves the title output untouched, whereas a nonzero request
finding INFO first clears it. File/format/chunk validity assumptions are retained.

The loader uses VC5 `/GX`: its retail prologue/unwind metadata establishes
automatic destruction of the reader on a C++ exception. Raw temporary/output
allocations and the codec handle have no corresponding exception cleanup, which
is retained. Remaining diffs include stack-slot layout, control flow and
register selection; no overlapping artificial storage or instruction padding
is introduced to force a match.

Native compressed conversion has not been run. The complete application
lifecycle remains incomplete.

## Sound registration and secondary buffers

`sound_registration.cpp` reconstructs RegisterSound (`0x00411950`, 55.45%).
`sound_buffers.cpp` reconstructs streaming-buffer allocation (`0x00411590`,
61.54%) and secondary-buffer creation (`0x004116E0`, 60.05%). These are behavioral
reconstructions with remaining code-generation differences, not byte matches.
The 112-library scan found no body match for these three functions across
32,493 code sections; the CRT onexit positive control matched. Buffer creation,
duplication and controls use the existing VC5 SDK DirectSound interfaces.

File registration appends `.wav` unconditionally and reuses LoadWaveData.
Partial sampler loops select streaming; a loop covering the entire sample does
not. FILE_DSBONLY becomes FILE for partial loops. PCM memory inputs transfer
their data allocation to the record. Only the accessed two-pointer descriptor
and data-prefix offsets are known; their private source names are inferred,
and the prefix is not claimed to be a complete WAVEHDR. Shared and handle
registrations reuse sample data and retain their parent. A streaming shared
record becomes HANDLE. Records are inserted under the existing mutex.

Static buffers use flags 0xE2; streaming buffers use 0xE8 and round their size
to a complete loop span after allowing for leading/trailing audio and the
50 ms service interval. Shared buffers duplicate the parent's buffer, creating
it lazily if necessary. Static uploads preserve the observed first-region-only
copy and unlock behavior. Volume, centered pan and hardware capability are
then applied/queried through the native interfaces.

Retail failure behavior is preserved: rejected request/type combinations and
invalid shared sources return zero with a null output. Registration failures
free the record's data even when it came from a memory/shared source. A failed
DSBONLY reload releases its buffer but returns zero. An unlock failure retries
unlock during cleanup. The streaming FILE reload failure assumes a buffer
already exists and releases it without a null check. Unknown source types are
not rejected, and fields that the original leaves uninitialized are not filled
with inferred defaults.

`sound_registration_test.cpp` links the actual registration, buffer, lifetime,
device and heap production objects. Its WAV provider and COM interfaces are
test substitutes; no native audio device is opened. Tests cover transferred
PCM data, files, partial loops, shared references and rejection, lazy parent
buffer creation, DSBONLY upload/reload, buffer sizing, every native setup
failure stage and cleanup. SDK slot/signature checks cover duplication,
locking, unlocking and capabilities separately. The complete VC5 build and
test suite pass without compiler warnings.

## Sound playback and streaming updates

`sound_playback.cpp` reconstructs the public playback entry (`0x00411FE0`,
57.14%). Its five-argument stdcall signature is verified by FS6API's FrontUI
PDB type 0x14D7: handle, integer looping flag, double rate, completion callback
and context. PlayRegisteredSound is an inferred name chosen to avoid the SDK's
unrelated PlaySound macro. It exchanges looping atomically, dispatches an old
pending callback before installing a new one, and invokes a supplied callback
immediately if no DirectSound device exists. Rate conversion truncates and
does not add the half-unit used by SetSoundRate. Streaming buffers are rebuilt
when looping changes. An absent static buffer is not created here.

Playback preserves native error and state behavior: status/buffer failure
returns -1, seek failure 0x9001B, Play failure 0x9001A, and invalid handle/type
0x9001C. SetFrequency errors are ignored. The playing field is set before Play
and reset on its failure. Pending callbacks survive native playback failure.
Restarting an active streaming loop in states 2, 4 or 5 stops, rewinds and
refills it under the sound mutex; states 1 and 3 do not take that restart path.

`sound_stream_data.cpp` adds PCM silence (`0x00412540`, 100%) and streaming
uploads (`0x00412570`, 49.87%). Silence is unsigned midpoint 0x80 for eight-bit
PCM and zero otherwise. The upload routine has five parameters, as verified
by callers and its 20-byte stack cleanup. Its modes copy the initial prefix
and repeated loop, continue a loop at a circular-buffer offset, or copy the
post-loop tail followed by silence. It uses actual SDK Lock/Unlock interfaces.
The existing Ghidra export inferred an incomplete signature and discarded this
data path as unreachable; the reconstruction follows verified disassembly.
Split locks return without Unlock, and initial-prefix copies are not clamped
to the reported first-region size, preserving the original constraints.

`sound_stream_update.cpp` adds circular inclusive-range checking
(`0x00412760`, 75.56%) and the updater (`0x004127A0`, 56%). Equal endpoints
cover the entire ring. Updates skip cursors within one fifth of the 50 ms
service interval. State 2 refills the loop, state 3 schedules a requested stop
on a loop boundary, state 4 fills the tail and detects crossing its start, and
state 5 stops/rewinds after the tail has passed. State changes use the native
InterlockedExchange API. The list mutex is polled with a zero timeout; only
WAIT_TIMEOUT aborts, and any nonzero device-unavailable flag skips the updater.
The multimedia timer callback calling this entry is reconstructed below; its
registration in the full startup sequence remains incomplete.

The available 112-library scan found no body matches for these five functions,
with CRT onexit still matching as a positive control. All five production
objects link in the normal executable. `sound_playback_test.cpp` links the
production playback, stream, buffer and lifetime objects with COM substitutes.
Tests verify silence, byte sequences across loop boundaries, offset tail data,
split/failed locks, callbacks, rate truncation, native playback failures,
streaming buffer rebuilding, circular endpoints, cursor deadband, all update
states, wrapped tail refills and error/availability skips. Independent SDK ABI
checks include current-position and seek slots/signatures. The full VC5 build
and test suite pass without warnings; no native audio device is opened or
played. The larger functions retain code-generation differences and are not
claimed as byte matches.

## Sound focus and busy cursor state

`sound_focus.cpp` reconstructs SetSoundFocus (`0x004110B0`, 100%). Its public
ULONG return and integer focus parameter are verified by FS6API's PDB type
0x14AA. The unavailable-device flag suppresses it only when equal to TRUE.
Focus loss dispatches pending callbacks in a first list pass, caching the next
record before each callback. It then reloads the list and releases secondary
buffers, releases the DirectSound interface, clears its pointer and sets the
initialization status to -1. Records, their data and their playing flags remain
available for restoration. The primary buffer is not explicitly released here.

Focus gain attempts device creation only if sound initialization is nonzero
and graphics window state is nonzero. On success it recreates each record's
buffer and restarts records whose looping and playing fields are both set.
Native buffer/control/playback errors do not abort the traversal. Retail feeds
the stored native volume through SetSoundVolume again, subtracting another
10000; this behavior is preserved. Device creation failure normalizes the
initialization status to -1. Every path returns zero.

`application_busy.cpp` adds SetApplicationBusy (`0x00409B50`, 100%), which is
used around the focus transition. Its signed nesting count is not clamped:
positive depth suspends idle processing, selects a wait cursor and sets cursor
idle delay to -1; nonpositive depth resumes idle processing and restores delay
100. ShowCursor runs on every call, even when nesting stays positive. The
resume operation uses the existing event dispatcher and its 0x20013 event.

`hardware_cursor.cpp` adds SelectHardwareCursor (`0x00417360`, 82.71%). It
handles the low word of the hit-test argument with the existing copied native
cursor handles and Win32 HT constants. The inferred three-word signature
retains the two unused arguments observed at callers. Flip-chain activity,
graphics window state exactly 1, a back surface and the default cursor are
required. Busy state overrides every shape with the wait cursor. Missing
individual shape handles are passed through to SetCursor without fallback.
The remaining comparison difference is the switch table representation.

The available 112-library scan found no body matches for these three functions;
the CRT onexit positive control matched. All three production objects are
linked. `sound_focus_test.cpp` uses the production focus source with device
creation and busy UI boundary substitutes, plus linked production buffer,
playback, control, lifetime and heap objects. It checks callback ordering,
self-unregistration, availability/graphics gates, failure normalization,
restoration and the repeated-volume-subtraction behavior.
`application_busy_test.cpp` exercises production busy/cursor sources and the
linked event dispatcher with substituted cursor APIs. It checks nested and
negative depth, idle events, hit-test shapes/high words, availability gates,
busy overrides and missing shapes. The complete VC5 build and test suite pass
without compiler warnings; these tests open no audio device and make no native
cursor changes. Application lifecycle and timer-startup integration
remain incomplete.

## Public window ABI, drawing transitions and palette caches

`app_window.h` recovers the complete 192-byte AWIND C ABI from FrontUI.pdb
type 0x1362, plus WINDOW_TYPE, SERVICE_FUNCTION_CODE, UNIBOX and PIXBOX. All
23 AWIND field offsets and aggregate sizes are compile-checked. Its service
callback signature is recovered from the original argument type list.
`scripts/analysis/export_data_types.py` now supports stdcall callbacks with parameters
instead of only zero-argument callbacks. Regenerating the existing GLOBAL
header with the extended exporter produces identical content.

`app_window_internal.h` describes the observed private data allocated as
0x94 bytes by `0x00412DA0`. Names for the screen RECT, image allocation/pitch,
native window/DC/bitmap handles and palette/transparency flags are inferred.
Unresolved ranges remain explicitly reserved; this is not claimed to recover
their original fields. Verified offsets and the allocation extent are checked
separately from the public PDB ABI.

`app_window_drawing.cpp` reconstructs LockAppWindowImage (`0x00412FA0`, 50.29%),
UnlockAppWindowImage (`0x004130D0`, 100%), GetAppWindowDC (`0x00413150`, 100%)
and ReleaseAppWindowDC (`0x00413240`, 100%). These switch between the window's
offscreen image and the hardware back surface while retaining the original
lock flags, palette-dimming/window-state gates and shared restoration globals.
Lock passes a local IMAGE to the native surface helper: only its resulting
format is copied to the public window image. Pixel storage and pitch still
come from private window data; the existing row table is rebuilt if its first
entry differs. The length field is untouched. Native lock failure does not
prevent setting the window lock flag. Unlock restores the saved format and
clears the surface pointer even if the native unlock fails.

GetDC temporarily releases an active IMAGE lock and reapplies it on ReleaseDC.
On hardware surfaces it clips and adjusts the viewport to the private screen
rectangle when appropriate. The offscreen GDI path selects the window bitmap
and restores the previously selected object. Original restoration globals are
shared across windows; no per-window replacement was introduced. Native DC
and image-lock errors retain the original return/flag behavior.

`app_window_palette.cpp` reconstructs GetAppWindowConvertedPalette
(`0x004178B0`, 46.91%). Each verified 0x408-byte cache contains 256 ULONG colors,
the destination format and display generation. Private palette flag bit 2
selects one of two global caches. A format or generation change obtains a
window DC, reads its native DIB color table and converts RGB555, RGB565 or
0x00RRGGBB. Unsupported formats update metadata but retain prior color words;
palette edits alone do not invalidate a matching cache. Native call failures
are ignored as in the original. The available 112-library scan found no body
matches for these five functions; CRT onexit still matched. Both production
objects link, with remaining matching work on lock and palette conversion.

`app_window_drawing_test.cpp` links the production drawing and surface-lock
objects with complete DirectDraw mocks and native offscreen GDI objects. It
checks ABI layouts, row-table construction, image/DC restoration, clipping,
viewport, invalid/repeated operations, flag gates and ignored native failures.
`app_window_palette_test.cpp` verifies every color in each format against a
native indexed DIB, separate caches, palette edits, generation invalidation
and unsupported formats. The graphics ABI compilation includes both AWIND and
the previously recovered GLOBAL definition. The complete VC5 build and tests
pass without compiler warnings and change no visible UI or display state.
The dependent overlay pixel-transfer/traversal routines are described below.

## Multimedia timer callback

`application_timer.cpp` reconstructs ApplicationTimerCallback (`0x004019E0`,
100%) and the public FS6API timer_register entry (`0x00401150`, 100%). The latter
is an empty two-argument function in the retail executable, with void/opaque
pointer/ULONG types verified by FS6API's PDB type 0x14ED. It does not create a
timer. The actual startup code passes ApplicationTimerCallback to WinMM's
timeSetEvent at `0x00402188`; its five DWORD-sized arguments and CALLBACK
convention use the existing VC5 SDK LPTIMECALLBACK contract.

Each callback increments a signed tick counter. If an application timer handler
exists, idle is not suspended and application mode is zero, it invokes that
handler on nine ticks out of ten, skipping exact multiples of ten. Input repeat
handling is inside the same outer guard, including the tenth tick. It reloads
the repeat countdown while the initial delay is positive. After that it posts
the stored message only when the old countdown is zero, then reloads the
interval regardless of PostMessage's result. The repeat record has a verified
32-byte cleared extent and accessed HWND/message/WPARAM/LPARAM prefix; its
remaining four words and original source type remain unresolved.

Unless busy, the cursor idle delay decrements when neither zero nor -1.
UpdateSoundStreams runs on every callback regardless of idle/handler/mode/busy
guards, restoring the verified timer-to-audio connection. The callback body
had no matches in the available 112-library/32,493-code-section scan; CRT
onexit matched as a positive control. No replacement scheduler was introduced.

`application_timer_test.cpp` compiles the production source with observed
PostMessage and stream-dispatch substitutes. It checks SDK callback assignment,
nine-of-ten cadence, input repeat delay/reload/off-by-one timing, failed posts,
callback mutation of the repeat target, suppression guards, cursor countdown
and unconditional stream dispatch. `sound_playback_test.cpp` also links the
actual timer and streaming production objects and verifies that a timer call
advances the real streaming state. The complete VC5 build and test suite pass
without warnings. Tests start no native timer and open no audio device. The
full startup/teardown sequence that creates and kills the WinMM timer remains
to be reconstructed.

## Mouse-as-yoke capture and cursor bitmap creation

`mouse_yoke.cpp` reconstructs StartMouseYoke (`0x0040F4F0`) and StopMouseYoke
(`0x0040F560`), both at 100%. The FS6API names are mouse_as_yoke_start/stop;
the callback's void(LONG, LONG, ULONG) stdcall signature is verified by PDB
types 0x149E..0x14A0. The state flag, callback, saved cursor POINT and target
center POINT have verified global addresses. Capture clips against the
existing g_defaultWindowRect, not a new mouse-specific rectangle.

Start rejects an already active capture, saves the cursor position, hides it,
centers it, captures the main window, calls GetCapture without using its return,
clips and stores the active flag/callback. A null callback is accepted. Stop
rejects an inactive state, clears both fields before native calls, unclips,
restores the saved position, releases capture and shows the cursor. Every
native failure is ignored. The stop entry is the cleanup called by the retail
main loop immediately after WM_QUIT, before a further unconditional ClipCursor.
`mouse_yoke_test.cpp` substitutes every cursor/capture API and verifies call
ordering, stored coordinates, duplicate/repeated operations, null callback and
native failure behavior without moving, hiding or capturing the real cursor.

`cursor_bitmap_creation.cpp` adds CreateCursorBitmap (`0x00415F20`, 100%) and
InitializeCursorBitmapImage (`0x004161E0`, 59.11%). The first allocates the
existing verified 0x854-byte CursorBitmap record, initializes its palette,
converted palette, rectangles, hotspot and handles, and delegates image
storage creation to GDI. The first four palette entries are black, red, green
and white; remaining entries are black. The image is a top-down 32x32 indexed
eight-bit DIB with pitch 32 and 1024 bytes. No row table or DirectDraw surface
is allocated. The GDI bitmap owns the pixel storage, so its established release
function deletes the bitmap and frees the record rather than freeing the
image's pixel pointer separately. Failed allocation or DIB creation clears the
output. Null input and reinitialization of an existing bitmap return -1.

The DIB descriptor preserves the two unspecified pixels-per-meter fields in
the original. It copies all 256 RGB palette entries and clears their reserved
bytes. Screen-DC acquisition failure does not itself abort the DIB call, and a
null DC is not released. Remaining differences in this initializer are code
generation differences; it is not claimed as a byte match. Neither pair had
body matches in the available 112-library scan, with the CRT onexit positive
control still matching.

`cursor_bitmap_creation_test.cpp` exercises production source with allocation
and GDI fault injection plus native offscreen DIB creation. It checks palette,
record and image initialization, native DIBSECTION/pixel-pointer agreement,
writable storage, invalid/duplicate initialization, allocation/DC/DIB failure
and cleanup through the linked production release and heap code. The complete
VC5 build and test suite pass without compiler warnings. Both new production
objects link in COMBATFS.EXE. The main loop's before/after-frame overlay calls
still depend on unreconstructed cursor compositing and overlay-surface helpers.

## Cursor drawing, color conversion and damage tracking

`cursor_bitmap_render.cpp` reconstructs ConvertCursorPalette (`0x004160D0`,
47.44%), DrawCursorBitmap (`0x00416350`, 100%) and SetCursorBitmapCursor
(`0x004163F0`, 100%). Conversion supports RGB555, RGB565 and 0x00RRGGBB, stores
the corresponding IMG_FORMAT and leaves the record unchanged for unsupported
formats. Drawing fills the indexed DIB with palette index 2, selects it into a
compatible DC, applies white text/black background colors and uses the existing
GDI DrawIconEx implementation. It restores the selected object and releases
both DCs. The source cursor handle is borrowed. GetIconInfo's returned mask and
color bitmaps are deleted after reading its hotspot. Identical cursor handles
skip redrawing; clearing the cursor clears its hotspot without clearing pixels.
The original ignores GDI failures, including GetIconInfo's return value; no new
fallback was added for that path.

`graphics_rectangles.cpp` adds FillClippedGraphicsRectangle (`0x00415CD0`,
100%), used to clear cursor damage. It reads the native surface descriptor,
clips negative origins and right/bottom extents, rejects nonpositive results,
and calls the existing FillGraphicsSurface. GetSurfaceDesc's HRESULT is ignored
as in retail. Native surface dispatch and descriptor ABI use the existing SDK.

`cursor_bitmap_tracking.cpp` reconstructs UpdateCursorBitmapPosition
(`0x004165F0`, 50%). It queries the native cursor even for an invalid bitmap,
but requires a back surface before modifying state. A changed cursor refreshes
the DIB/hotspot; current screen coordinates are adjusted by that hotspot. The
damage union uses previousRect, which trails currentRect by one update. It
compares only left/top unless the handle changed. The region is clipped to
the display dimensions; the untrimmed union is passed to the surface-clipping
helper. Region bookkeeping is optional, but the clear still runs without a
dirty region. Every eligible call shifts currentRect into previousRect before
storing the new rectangle, including stationary and hidden-cursor calls.

The available 112-library scan found no body matches for these five functions,
with CRT onexit matching as a positive control. All new production objects
link in COMBATFS.EXE. `cursor_bitmap_creation_test.cpp` now also checks actual
offscreen GDI cursor drawing, native hotspot extraction, duplicate/null-handle
behavior and all 256 entries for each supported color format. It never sets
the live cursor or draws on the screen. `cursor_bitmap_tracking_test.cpp` uses
native offscreen GDI regions with substituted cursor/surface boundaries to
check movement, delayed damage, clipping, stationary frames, hidden cursors,
optional regions and ignored clear failure. `graphics_rectangles_test.cpp`
links the production clipping object and checks SDK descriptor dispatch,
negative origins, edge clipping, empty rectangles and failure propagation.
The complete VC5 build and tests pass without warnings. Palette conversion
and position tracking retain code-generation differences and are not byte
matches. Window-overlay transfer and frame orchestration are now reconstructed
below; application lifecycle integration is still needed.

## Indexed pixel copies and cursor composition

`indexed_blits.cpp` reconstructs the opaque 16-bit (`0x00416870`, 48.00%) and
32-bit (`0x00416A30`, 53.16%) indexed copies, transparent 16-bit (`0x004168E0`,
20.25%) and 32-bit (`0x00416AA0`, 21.95%) copies, and the grouped transparent
16-bit path (`0x00416960`, 10.32%). These low scores are explicitly unfinished
matching work. The routines use byte pitches and ULONG palette entries even
when storing only their low 16 bits. Transparent copies leave destination
pixels untouched. The grouped entry processes four indices at a time; the
verified cursor caller requires positive dimensions and uses it only for
widths divisible by four. It retains the original upper-word contribution to
the whole-group transparent comparison, separately from its byte comparisons.
Scalar entries compare the complete ULONG transparency key. These distinctions
are preserved and tested rather than assuming all keys are eight-bit values.

`cursor_bitmap_composite.cpp` adds CompositeCursorBitmap (`0x00416480`, 28.24%).
It clips the cursor's current rectangle to the destination IMAGE, advances the
source origin for negative coordinates, refreshes the converted palette when
formats differ, and dispatches to transparent 16/32-bit copies with index 2
as the transparent value. Unsupported destination formats draw nothing.
This completes the pixel-composition operation itself, with substantial
code-generation work remaining for matching. All six bodies had no matches
in the available 112-library scan; the CRT onexit positive control matched.
Both production objects link in the normal executable.

`indexed_blits_test.cpp` links the actual blitters, composition and palette
objects. It compares all five copy paths against pixel references, including
transparent groups, mixed indices, padded/unaligned input rows, high-word keys,
16-bit truncation and unchanged padding. It also checks cursor composition
across RGB555/RGB565/32-bit and unsupported formats at 36 positions per format,
including all edges and fully clipped cases, with independent expected pixels
and memory guards. The complete VC5 build and tests pass without warnings.
No renderer, display mode or native cursor state is changed by these tests.
The before/after-frame overlay orchestration and window-overlay transfer are
described below. The reconstructed application loop calls these paths, but
its integration into the original application lifecycle remains incomplete.

## DirectDraw surface locks and overlay drawing

`graphics_surface_lock.cpp` reconstructs LockGraphicsSurface (`0x00415B30`,
48.81%) and UnlockGraphicsSurface (`0x00415C70`, 58.82%). Lock uses the native
SDK interface and WAIT | NOSYSLOCK (0x801). The latter constant, absent from
VC5's header, is verified against the installed Windows SDK 10.0.26100.0 and
added to the existing compatibility header. It adds no runtime dependency.
SURFACELOST triggers Restore and exactly one Lock retry; other failures stop
immediately. A successful lock may omit the IMAGE output. Otherwise it fills
the borrowed pixel pointer, pitch, dimensions, surface pointer and null row
table. It preserves the IMAGE length field. The bit count selects indexed,
15/16-bit, 24-bit or 32-bit format; 16-bit surfaces with red mask 0x7C00 are
classified as RGB555 and other masks as RGB565. Unlock passes a null address
and reports native success. Remaining comparison differences are code
generation differences; these two bodies are not byte matches.

`graphics_overlay.cpp` adds CompositeCursorOnSurface (`0x004167B0`, 100%) and
DrawOverlayFrame (`0x00416820`, 88.46%). Cursor composition requires capability
bit 4, inactive mouse-as-yoke state, a cursor record and region intersection.
It locks the back surface, calls the reconstructed pixel compositor and always
unlocks after a successful lock, ignoring the unlock result. Frame drawing uses
the native surface DC, a white stock brush and FrameRect when left < right.
It retains the ignored region parameter and unchecked GetDC/ReleaseDC results
observed in the original. The frame rectangle is a verified global RECT at
0x0041E680. All four bodies had no match in the available 112-library scan;
the CRT onexit positive control matched. Both production objects link.

`graphics_surface_lock_test.cpp` links these actual production objects and
the compositor/blitters. A complete SDK COM mock checks lock flags, descriptor
ABI, optional output, all pixel formats, untouched length, ordinary failure,
lost-surface restore/retry failures, unlock results and cursor gating. Actual
cursor pixels are verified after dispatch through lock and composition. Frame
drawing runs against a native offscreen DIB selected into the mock's DC,
including ignored HRESULTs. Independent C-interface ABI checks verify the
Lock/Unlock/GetDC/ReleaseDC slots and signatures. The full VC5 build and test
suite pass without compiler warnings and change no visible window, native
cursor or display mode. Application-loop integration remains incomplete.

## Window overlay transfer and frame orchestration

`app_window_composite.cpp` reconstructs CompositeAppWindowImage (`0x00416B20`,
30.37%). It clips a source RECT and destination POINT against both IMAGEs,
obtains the window's converted palette, and uses the existing 16/32-bit indexed
blitters. Transparent windows use the source image's first pixel as their key,
including when the copied source rectangle starts elsewhere. The 16-bit path
uses the grouped entry only for widths divisible by four. Unsupported formats
still perform an eligible palette lookup but draw no pixels. Matching remains
unfinished despite the verified behavior.

`app_window_overlays.cpp` reconstructs TransferWindowOverlays (`0x00416D70`,
53.51%). Its fixed native region buffer holds a header and 200 rectangles
(0xCA0 bytes). It walks main-window children from GW_HWNDLAST toward
GW_HWNDPREV, uses their AWIND user data and filters the original visibility,
exclusion, offscreen-number and private-data conditions. Only intersecting
regions trigger a surface lock. The IMAGE's surface member records that the
lock succeeded, so all eligible windows/rectangles share a single lock before
the final unlock. An initial lock failure aborts immediately. The optional
active-graphics-window branch maps its screen RECT into main-window coordinates
and copies via native surface DC/BitBlt; original unchecked return values are
preserved. These two transfer bodies retain code-generation differences.

`graphics_frames.cpp` reconstructs PrepareGraphicsFrame (`0x00417060`, 100%)
and PresentGraphicsFrame (`0x00417220`, 100%). Preparation requires an active
flip chain, graphics window state exactly 1 and a back surface. It lazily
creates native monochrome cursor copies, the cursor bitmap and three regions.
A changed overlay generation schedules three full redraws. Eligible frames
then update the cursor's position/damage. The inferred generation names refer
to verified retail globals; their other window-management writers remain to
be reconstructed.

Presentation unions current/previous damage, transfers window overlays, draws
the frame and composites the cursor in that order. It cycles the two damage
regions and clears the next one before presenting. The original chooses
primary-surface Blt with temporary clipper when capability bit 4 is clear and
an active graphics window exists; otherwise it calls Flip with WAIT. The Blt
path checks only the final SetClipper(NULL) result for SURFACELOST. Flip or
that final clipper result can trigger Restore, with no presentation retry.
All four bodies had no library matches in the available 112-library scan,
with CRT onexit matching as a positive control. All three new objects link.

`app_window_overlays_test.cpp` links production copy, palette, drawing, locking
and blitter objects. It compares 2,048 combinations of format, transparency,
source clipping and destination placement against independent pixel references
with padding/guards. Native offscreen indexed DIBs supply actual color tables;
native regions exercise disjoint damage. Simulated window enumeration checks
z-order, eligibility, shared lazy locking, lock failure and desktop-copy
coordinates. The BitBlt operation is substituted, so no desktop pixels are
captured or displayed. `graphics_frames_test.cpp` exercises production source
with rendering/presentation substitutes and native unshown cursor copies and
regions. It verifies all gates, three-frame refresh, call order, region cycling,
clipper/Blt versus Flip and lost-surface behavior. Independent SDK ABI checks
cover the surface Flip and SetClipper slots/signatures. The full VC5 build and
test suite pass without compiler warnings. Application startup and remaining
window-management integration are still incomplete.

## Main message and frame loop

`application_loop.cpp` reconstructs RunApplicationLoop (`0x00402330`, 100%)
and TranslateApplicationAccelerator (`0x0040E2D0`, 100%). The latter is a
verified two-argument retail entry that returns zero without reading its inputs.
The loop drains PeekMessage(PM_REMOVE), routes modeless-dialog messages, and
calls TranslateMessage/DispatchMessage for the remainder. WM_QUIT invokes
StopMouseYoke followed by an unconditional ClipCursor(NULL), then returns zero
regardless of the message's exit code. It does not use a replacement GetMessage
pump or MFC PreTranslateMessage path.

After draining, the loop polls sound completions and computes unsigned elapsed
time from timeGetTime. A pending reset forces the interval to zero once.
Invisible applications with a nonzero interval below 32 ms sleep for 20 ms.
Otherwise, an installed frame callback may restore fullscreen mode, prepare a
graphics frame, run the callback and present. Flip-chain state is checked
separately before and after the callback, so callback mutations are preserved.
Only a completed callback updates the previous-frame time, using the time
captured before the callback. Idle suspension is not tested by this loop.
Expired cursor delay hides the cursor once when autohide is enabled, setting
the delay to -1 before the native call. All these conditions follow verified
retail disassembly. The loop body had no match in the available 112-library
scan, with CRT onexit matching as a positive control.

The original message storage is CWinApp::m_msgCur at g_app + 0x34, VA
0x0041C7DC. RunApplicationLoop addresses `g_app.m_msgCur` directly and scores
100%; `application_message_storage.cpp` compile-checks the MSG layout and the
inherited CWinApp offsets. The native MFC code is reused, not reconstructed.

`application_loop_test.cpp` compiles the production loop against deterministic
queue, clock, cursor and rendering substitutes. It checks full queue draining,
dialog consumption, quit cleanup, zero/reset/wrapped intervals, invisible-window
throttling, absent callbacks, fullscreen transitions, callback mutation of flip
state/time, idle-suspension behavior and autohide guards. The replacement MSG
exists only in that fixture. `application_message_storage_test.cpp` separately
links the actual boundary object and native MFC, constructs a real CWinApp and
verifies identity and writable access to its message member. It creates no
window and calls neither InitInstance nor Run. The full VC5 build and test
suite pass without compiler warnings. Original startup and remaining
window-management code remain incomplete. Runtime
shutdown is reconstructed below; its lifecycle integration remains incomplete.

## Application shutdown and keyboard/window registry cleanup

`application_shutdown.cpp` reconstructs ReleaseApplicationWindowResources
(`0x004018F0`, 100%) and ShutdownApplicationRuntime (`0x004022D0`, 100%).
When a main window exists, runtime shutdown invokes native MFC Detach followed
by virtual DestroyWindow, clears the engine's main-window handle, then releases
modules, dialog bookkeeping, keyboard state, resource registry, pending record
removals, window layout records, graphics and sound, and restores palette state.
Platform/window-resource cleanup runs even without a main window. The return
is always zero. The remaining shutdown matching difference includes the
explicit reconstruction-only MFC boundary used until g_app can link.

The MFC42 import-library ordinal record verifies retail ordinal 2463 as
CWnd::Detach; the next virtual call uses DestroyWindow. The existing native
framework boundary now also performs these two calls, preserving their unusual
order. It creates no replacement application/window object in production.
Compile checks verify m_pMainWnd at offset 0x20 as well as message storage.

Window-resource cleanup unhooks the keyboard hook, frees ten allocated key
labels/prefixes in original order, unregisters MSCFSMAIN, MSCFSCHILD and
FS98DLG3D, and frees/clears the language module if present. It does not clear
the hook handle or unregister MSCFSFLOAT. Label names are inferred from the
startup resource IDs 0x9520..0x9529 and text inspected from ENGLISH.FLL using
LOAD_LIBRARY_AS_DATAFILE; no original module code was executed.

`keyboard_state.cpp` reconstructs ReleaseKeyboardState (`0x0040E2E0`, 100%)
with its verified 16-byte-record context array and allocated option text.
`app_window_registry.cpp` reconstructs ReleaseWindowLayoutRecords
(`0x00408610`, 100%), using the original 0x44-byte-record array. Both have
initial growth 32. Private layout records remain opaque; their initial extent
and offscreen-number lookup are verified. As in retail, releasing these arrays
does not add per-record nested allocation cleanup. All four bodies had no
matches in the available 112-library scan; CRT onexit matched. The three new
production objects link in the normal build.

`application_shutdown_test.cpp` compiles the production shutdown source with
observed subsystem/hook/class boundaries and actual heap/record release code.
It checks order, handle clearing, label ownership, registry reset, ignored
native failures and repeated/no-main-window cleanup. The native MFC boundary
test now attaches a real hidden Win32 fixture to a CWnd subclass, verifies that
the overridden DestroyWindow sees an already detached handle, and explicitly
destroys the detached native fixture afterward. No test window is displayed.
The complete VC5 build and test suite pass without compiler warnings. Startup,
timer/window-procedure teardown and production integration
of these routines into the original CWinApp overrides remain incomplete.

## Command line, installation media and language startup

`command_line.cpp` reconstructs the six routines used by startup and the
FS6API command_line_string_get/int_get/float_get/switch_exists services. Five
score 100%: ReadCommandLineString (`0x0040A9F0`), ReadCommandLineInteger
(`0x0040AA30`), ReadCommandLineDouble (`0x0040AA70`), GetCommandLineOptionState
(`0x0040AAB0`) and CopyCommandLineValue (`0x0040AB70`). The shared
FindCommandLineOption (`0x0040AAF0`) scores 84.96%. All use the native Win32
GetCommandLineA/CharNextA/CharPrevA and existing memory/string helpers, with
native CRT atoi/atof conversions rather than replacement library code.

Options are case-sensitive and begin with slash or hyphen immediately after
an ASCII space. Only colon, space or NUL can end a matching name. The search
returns the byte after that delimiter, including one past a terminal NUL.
String reads require a colon; switch state is zero for absent, one for a space
delimiter or empty value, and two for a nonempty colon value. Extraction stops
at the next space-preceded option marker, checks the untrimmed span against
capacity, clears/copies the buffer and trims ASCII spaces. Quotation marks and
tabs receive no special treatment. Capacity failure leaves the destination
unchanged. Integer/float conversion occurs only after successful extraction;
native CRT conversion accepts a numeric prefix and maps invalid numbers to
zero. The original boundary reads before the scan position, after a terminal
option NUL and before an empty extracted value are retained; guarded test
storage makes those reads explicit rather than claiming arbitrary buffers safe.

`installation_media.cpp` reconstructs IsInstallationMedia (`0x00401B20`, 100%)
and the PDB-verified installed_to/installed_from directory getters
(`0x00409C20`/`0x00409C30`, both 100%). The two registry-backed directory
buffers are at `0x00420680` and `0x0041FFC0`. Media validation requires an
alphabetic letter, DRIVE_CDROM, an exact volume-label match to resource 1501,
and a readable root opening.avi whose low DWORD size is neither INVALID_FILE_SIZE
nor at most 6,000,000 bytes. It restores the previous error mode after querying
the volume and closes every successfully opened file, ignoring close failure.

`application_language.cpp` reconstructs LoadApplicationLanguage (`0x004027F0`,
100%). It frees the previous language module, appends the LANGUAGE/DLL profile
value (or default filename at `0x00420320`) to the executable directory, then
uses native LoadLibraryA. Success loads title resource 3 through the resource
registry. Failure clears the module handle, preserves the previous title and
formats the original error text/caption into the buffer at `0x00420200` before
displaying the error. The original unbounded sprintf is retained. An ignored
FreeLibrary result does not prevent the next load.

No entries matched in the available 112-library scan; native CRT onexit matched
as a positive control. All three production objects are linked. The native
command-line test checks delimiters, first-match behavior, whitespace, quoting,
capacity guards, numeric conversion and DBCS traversal using explicit Shift-JIS
Win32 character APIs. The CD fixture substitutes all drive/file/error-mode
operations; it reads no physical drive. It checks label case, failure cleanup
and the exact size boundary. Its test-only asInvoker manifest is embedded using
VC5 RC and requests no additional administrator privileges. The language fixture
loads actual code-free resource DLLs from build/tests and a local INI override,
observing errors without showing a dialog. The full tests pass without warnings.

## Launch forwarding to an existing instance

`application_launch.cpp` reconstructs SendApplicationLaunchRequest
(`0x00402750`) and ReceiveApplicationLaunchRequest (`0x004044D0`), both at
100%. The sender allocates a zeroed 0x110-byte packet, sets operation 1 and
reads the STN command-line option into the MAX_PATH field at offset 8. The flag
at offset 4 is set when parsing fails, including absence or insufficient
capacity; a successfully extracted empty STN leaves it clear. The last four
bytes remain opaque and zero. These names and source structure are inferred;
compile-time checks verify the interprocess C ABI size and offsets.

The packet is sent synchronously through WM_COPYDATA with dwData 0x10000000
and wParam zero, then freed regardless of the window's return. The main window
procedure routes that tag to the receiver. The receiver checks operation 1,
calls SetForegroundWindow on the global main window, then dispatches event
0x20014 with the borrowed COPYDATASTRUCT pointer. The helper adds no independent
tag/size checks; the complete main window procedure remains unreconstructed.
Neither helper matched the library scan.

`application_launch_test.cpp` uses the real heap, parser and synchronous Win32
messages to a hidden test window. It observes foreground activation without
changing focus and checks packet fields, failed/empty/long STN values, ignored
receiver return, unknown operation, absent callback and nested send lifetimes.
Eight packets are allocated and released in the reentrancy test, with no window
displayed and no running simulator contacted. The full build/tests pass.
Production startup integration still depends on the remaining callees of
0x00401C80, including platform/window initialization.

## Platform initialization and keyboard hook

`application_platform.cpp` reconstructs InitializeApplicationPlatform
(`0x00401160`). It compiles with VC5 but remains unlinked until the native
window procedures at 0x00402AB0 and 0x00404770 have bodies and the 3D dialog's
input routing and the backing-store dependencies are reconstructed. The floating-window procedure at
0x00405D60 now links. The internal header records the pending callback signatures
without providing substitutes. The object comparison is not byte-identical;
no linked reccmp score is claimed for this routine. The 1,653-byte body and
the keyboard/configuration helpers below had no code-entry matches in the
111-library scan, with native CRT onexit matching as a positive control.

Startup registers MSCFSMAIN, MSCFSCHILD, MSCFSFLOAT and FS98DLG3D in order.
The child class has CS_OWNDC; all three secondary classes have CS_GLOBALCLASS.
Registration failure returns immediately without unregistering prior classes.
The supplied instance argument is unused; all instance accesses use the shared
application instance. The error entry at 0x00408CD0 is an actual retail no-op,
retained with an inferred name rather than replaced by an error dialog.

The routine derives the executable directory, configuration and help paths,
loads the default language filename and changes the working directory. Holding
Shift and Control deletes the default configuration, testing each key's high
bit. CFG with an empty value also requests deletion. Otherwise native CRT
_splitpath/_makepath apply the observed drive, directory and extension defaults;
a relative directory remains relative, while a rooted directory inherits the
executable drive. An absent configuration triggers copying the matching .INI
without overwriting an existing file, followed by language initialization even
if the copy fails. InitializeConfigurationLanguage (`0x004019B0`) marks settings
loaded and writes LANGUAGE/DLL; its linked reccmp score is 100%.

Location parsing, work-area offset and the special 640x480 reset are retained.
ComputeDefaultWindowRect subsequently overwrites the rectangle unconditionally,
as in retail. Language-load failure stops startup. Window/menu/cursor settings
precede creation of the main window at (20000,20000), followed by showing,
updating and attaching it to a native static MFC CWnd. Common controls, ten
allocated keyboard resource strings and a thread-local WH_KEYBOARD hook follow.
Resource and hook failures do not change the final success result.

The native CWnd at 0x0041C870 now lives in application_message_storage.cpp;
its CRT construction/destruction and MFC ownership replace no-op wrappers.
InitializeApplicationPlatform assigns `g_app.m_pMainWnd` and attaches the
window through that pointer, as in retail.
The native MFC fixture verifies permanent-handle ownership and detachment using
a hidden test window.

ApplicationKeyboardHook (`0x004017E0`) is linked and scores 100%. It posts the
fullscreen command on an initial Alt+Enter press independently of graphics
state. When DirectDraw/fullscreen are active and focus is elsewhere, it forwards
Alt+Tab, Alt+Escape and Control+Escape releases to the main window. Every path
continues the hook chain with unchanged arguments and returns its result.
The SDK callback convention is required by Windows.

The platform fixture covers all four registration failures, language/window
failure, default copying despite failure, key reset states, CFG path variants,
partial Location parsing, the size reset and initialization order. Its Windows
boundaries do not change the real directory, files, input, classes or hooks.
The keyboard fixture covers action codes, repeat/release bits, focus/graphics
gates, shortcut messages and chain results. Native language tests check the
actual local INI write. The full test suite and VC5 build pass without warnings.

## Window palette conversion and presentation

`palette_conversion.cpp` reconstructs GetWindowPaletteConversion (0x00410090),
the indexed/15-bit/16-bit converters (0x00410730, 0x004107E0, 0x004108E0) and
DrawPaletteWindowBitmap (0x004109E0). All five definitions link in the main
comparison image. The cache builder and presentation routine had no matches
in the 111-library scan; native CRT onexit matched as a positive control.
Presentation scores 100% in reccmp. The cache builder scores 34.25%, indexed
conversion 31.93% and each true-color converter 30.06%; those loops retain
substantial code-generation work. Behavioral agreement is checked separately.

The two formerly opaque lookup pointers are the first fields of 16-byte static
C cache records: owned lookup storage, display generation, source format and
an explicit nine-argument stdcall pixel-conversion callback. The callback is
not a virtual method. Slot offsets, target signatures and ret 36 cleanup are
verified separately. The shared DIB description has a 40-byte BITMAPINFOHEADER
and 256 WORD palette indices (DIB_PAL_COLORS), with compile-time layout checks.

The builder reuses native CreateHalftonePalette, GetPaletteEntries and
GetNearestPaletteIndex to construct a 216-color cube. Indexed sources use
the existing window DC services and GetDIBColorTable to build an 8x8x256
ordered-dither lookup. The alternate cache uses a 65,536-byte lookup for
15-/16-bit sources and the original 4x4 thresholds. Both verified threshold
arrays are static data from the retail image. Cache hits require matching
generation/format and a nonnull lookup. Failed allocation leaves the returned
cache record in its observed state, including its previous callback value;
no fallback callback is invented.

Indexed conversion selects a dither phase using absolute source coordinates.
The two true-color converters align x downward, enlarge the width and process
complete four-pixel groups. They retain the retail reduced-pitch calculation
for the initial y offset, group overshoot and phase updates; these are not
replaced with conventional row addressing. Source/destination padding and
surrounding bytes are included in differential checks.

Presentation obtains the selected bitmap, requests conversion and queries the
native BITMAP. Its reusable scratch allocation is sized before clipping and
uses signed capacity comparison. It clips only against the bitmap's right
and bottom limits, invokes the chosen converter and emits a top-down indexed
DIB with StretchDIBits. Missing scratch storage, missing conversion record,
missing bitmap pixels or flag 0x200 select native StretchBlt. Resource lookup,
allocation order and ignored GDI results are preserved. ReleasePaletteCaches
still frees only owned lookup pointers, preserving cache metadata.

`palette_conversion_test.py` executes the original and rebuilt cache builder,
three converters and presenter with observed Windows calls. It compares all
lookup bytes, DIB headers/indices, callback selection, memory guards, ordered
calls, cache hits, generation changes, allocation failure, signed pitches,
alignment, clipping and fallback paths in 1,825 cases. DC acquisition/release
services are observed boundaries, already covered by their own native tests.
No host graphics/heap calls or image startup execute. The cache-building calls
have an explicit higher instruction limit for their bounded 65,536-entry loops.

## Mouse-area layout and validation

`mouse_sense.cpp` reconstructs the verified FS6API mouse_sense_update provider
UpdateMouseSense (0x0040F670), recursive layout (0x0040F910), root validation
(0x0040FB40) and child validation (0x0040FB90). All four link, together with the
previously unlinked ResizeAppWindowBacking and its mouse-area update callback.
Their library scan had no code-entry matches, with native CRT onexit matching
as a positive control. UpdateMouseSense, root validation and the callback score
100%; recursive layout scores 53.94% and child validation 95.56%.

The original MOUSERECT/MOUSE_RECT_TYPE/CURSOR_TYPE definitions are exported
from FrontUI.pdb type 0x12C8 into mouse_rectangles.h. The EXE's FS6API pointer
at offset 640 independently identifies 0x0040F670 as mouse_sense_update. This
resolves the formerly inferred WindowDialogControl role: the registered records
are RECT plus MOUSERECT*, and the allocated per-node state is rectangle, depth
and origin. AppWindowData::mouseRectangles replaces the old dialogControls name;
its HWND at offset 0x2C is tooltip, identified by native TTM_ADDTOOLA/DELTOOLA
and relay messages, rather than a separate dialog window.

Layout updates absolute bounds with inclusive-size adjustment, preserves stored
origins and recursively processes parent/end-parent markers. Tooltip identity
uses the native child HWND and per-node state pointer; added tools use the
language module, scaled coordinates and the low WORD of help_id. Only observed
TOOLINFO fields are initialized, retaining retail's partial delete descriptor
and uninitialized final lParam. Validation runs after layout/tool updates and
rejects children extending beyond parent width/height, without inventing checks
for negative origins. Repeated parent updates retain the observed depth changes.

`mouse_sense_test.py` compares all four original/rebuilt functions in 96 cases,
including nested valid/invalid groups, empty streams, negative/scaled positions,
resource-ID truncation and repeated updates. It compares return values, state
bytes, unchanged public records and initialized tooltip message fields. Tooltip
requests are observed without creating host UI. The 292 backing-store cases
now execute actual mouse sensing, regions and surface creation; only existing
renderer service boundaries remain observed. No pending callee prevents linking
the backing routine. The 3D dialog itself still needs input routing.

The current working state is saved in the project; the complete EXE reconstruction
is unfinished. Build and regression results describe only the implemented scope.

## Window DirectDraw backing surfaces

`graphics_window_surface.cpp` reconstructs GetRenderDepthFlag (0x00415900) and
CreateAppWindowSurface (0x00415970). Both link and score 100% in the main reccmp
report. Their 61-/437-byte bodies had no code-entry matches in the 111-library
scan, with native CRT onexit matching as a positive control. Native DirectDraw
interfaces and already reconstructed renderer services are reused.

Render-depth mapping returns DDBD_16 for 15/16 bits, DDBD_24 for 24 and DDBD_32
for 32, otherwise zero. The factory requires both DirectDraw and a primary
surface, obtains the actual display mode and retains the observed 8-bit option
gate. It requires Direct3D, obtains the selected device description, masks its
render-depth support to 16/32-bit flags and requires hardware blitting. The
24-bit mapping exists even though this caller's mask excludes it.

In fullscreen flip-chain mode, the factory requests the primary surface's
attached backbuffer. Otherwise it creates a width/height-qualified offscreen
surface in video memory or system memory according to hardware availability,
adding DDSCAPS_3DDEVICE when Direct3D is still present. A newly created surface
is released if a successful creation is followed by insufficient texture memory.
Surviving surfaces are cleared through FillClippedGraphicsRectangle and returned
with the acquired reference. No extra AddRef is introduced for attached surfaces.
COM slots and argument lists are separately verified: CreateSurface at slot 6,
GetAttachedSurface at slot 12 and Release at slot 2.

The original error behavior is retained. GetAttachedSurface's HRESULT is ignored;
a nonnull output from a failed CreateSurface still reaches the final clear and
return. Successful creation with a null output and a failed memory check faults
on Release instead of receiving an invented null guard. Global Direct3D state
is reloaded after capability calls and creation. Initial missing prerequisites
return NULL without issuing later calls.

`graphics_window_surface_test.py` executes the unchanged factory and depth mapper
from both PEs in 295 cases. It compares all descriptor bytes, render-depth
results, ordered helper/COM calls, returned pointers, acquired/released references
and reentrant Direct3D changes. Cases include all depth gates, capability masks,
attached/new surfaces, memory shortages, failing HRESULTs with/without outputs,
null-success failure, unusual dimensions and system/video-memory flags. Existing
display/capability/fill functions are observed boundaries, covered independently
by their own native tests; no host COM object, renderer or display mode is used.

The backing-store fixture also executes the real factory in all 292 parent
comparisons, replacing its previous surface-creation boundary. Individual
mouse-area layout at 0x0040F670 now also executes as described above. The complete VC5
build and native test suite pass.

## Window regions and bounds formats

`window_regions.cpp` reconstructs UpdateAppWindowRegion (0x00407190) and links
into the main comparison executable. The 823-byte body had no code-entry match
in the 111-library scan, with native CRT onexit matching as a positive control.
It scores 41.52% in reccmp; branch layout, stack slots and register allocation
still need matching work. Geometry and state transitions are verified separately.

The original OLD_BOUNDS, NEW_BOUNDS and BOUNDS member names, union layout and
offsets come from shipped FrontUI.pdb types 0x118E, 0x1187 and 0x1339. They are
exported into window_bounds.h with compile-time checks. The old format is a
variable-length array of inclusive left/right USHORT scanline limits. The new
format contains the eight-byte FS6BOUND tag, version, item count and ULONG
command stream. Version is ignored by retail. Rectangle commands contain four
LONG coordinates; polygon commands contain a count and packed x,y pairs.

Every call advances g_windowOverlayGeneration, clears the child window's prior
region through SetWindowRgn and resets private state. Flag 0x100 installs an
empty region. Other shapes require nonnull bounds, matching nonzero min/max
dimensions and absence of the observed 0x40000800 bypass mask. Regions combine
with native RGN_OR. A simple rectangle exactly covering blit_size is deleted
instead of installed. Windows takes ownership only through the native API;
the routine retains its observed handling of ignored API failures.

Rectangles and legacy scanlines use arithmetic fixed-point shifts; polygon
coordinates deliberately use logical shifts after the 32-bit multiplication.
The differing negative/overflow behavior is retained. Old scanlines add one to
the inclusive right edge and stop if a right limit exceeds max.x. New unknown
commands skip one word; if an accumulated region exists, retail still attempts
CombineRgn/DeleteObject with the null part. Polygon scratch storage uses the
existing memory helpers and is released even when native region creation fails.
There are no invented packet-length or version checks.

The private field at offset 0x40 is now correctly typed/named HRGN region,
replacing the inferred Boolean transparent field. The software compositors
continue to test its presence when applying transparency; their native tests
use the corrected handle representation.

`window_regions_test.py` compares unchanged retail and rebuilt x86 in 397
cases, including both formats, command advancement, mixed/unknown commands,
signed item counts, eligibility gates, negative and overflowing scale values,
create/combine/ownership failures, full-rectangle removal and generation wrap.
It compares ordered API calls, private/window bytes and polygon scratch bytes.
GDI results are explicit observed boundaries, with no host calls.
`window_regions_native_test.cpp` also checks actual rectangle/polygon/scanline
geometry, scaling, ownership transfer, full-rectangle removal and zero remaining
polygon allocations on a real heap and an invisible native test window.
No simulator or
display-mode changes are involved.

The backing-store fixture now links and executes the real region routine in
its 292 original/rebuilt comparisons, replacing its previous observed boundary.
Mouse-area layout now also executes; no backing-store callee remains pending.
Input routing is still separately pending for the 3D dialog.

## Window backing images and shared layouts

`app_window_backing.cpp` reconstructs ResizeAppWindowBacking (0x00406B30) and
the dialog-control resize callback (0x00407650). They compile but remain
linked together with mouse-area layout (0x0040F670), region rebuilding
(0x00407190) and DirectDraw surface creation (0x00415970).
The inferred dependency declarations in app_window_backing_internal.h supply
no fallback implementations. Library scanning found no code-entry matches for
the backing routine and its three callbacks; native CRT onexit matched as a
positive control.

The routine derives backing dimensions from the child client rectangle,
optionally halves them, applies nonzero minimum/maximum limits in retail order,
and applies view-specific odd sizing and DirectDraw/display bounds. Blit size
and backing size are updated separately where the original distinguishes them.
Negative right/bottom coordinates return immediately; missing shared-layout
records return after the initial per-window dimension changes.

The verified 0x44-byte WindowLayoutRecord contains its offscreen-number key,
IMAGE, owned HBITMAP and RecordArray of members. Member entries consume only
an initial AWIND pointer; their unresolved trailing fields are not invented.
The members' backing dimensions accumulate into a common image. If both exceed
75% of the parent client area, the shared image expands to at least that area.
AccumulateWindowLayoutSize (0x00407590) and BindWindowLayoutImage (0x004075D0)
are linked in app_window_layout.cpp and both score 100% in the main report.
Binding shares format, pixels, pitch, row table and length while retaining each
member's dimensions; native GetObject supplies private pixel/pitch information.

Backing DIBs align their width to four pixels before multiplying by bytes per
pixel, including 24-bit images. 16-bit images use explicit RGB565 masks; 15-bit
images use BI_RGB. Changes in pitch, height or format delete the previous owned
bitmap, create/clear its replacement, free/rebuild the row table and invalidate
the private generation. A width-only change within the same aligned pitch does
not recreate the bitmap. The original does not check CreateDIBSection before
clearing its pixels; the failed-allocation fault is preserved and checked in
isolated emulation. The unused DIB resolution fields remain uninitialized,
as in retail, and are excluded from comparisons of initialized API arguments.

Shared-image service callbacks retain their original ordering, optional clear
notification, temporary IMAGE::surface exposure and writable acceptance flag.
The native COM Release slot is used for backing surfaces. Global surface state
is reloaded after callbacks, and shared members rebind after notification.
The private 0x48..0x54 fields now represent both directions of 16.16 scaling;
their exact integer arithmetic, including wraparound and absence of zero-size
division guards, is retained. Region rebuilding precedes control enumeration.
The callback consumes the now verified MOUSERECT pointer, independently of
the unrelated public DLGTBL module descriptor.

`app_window_backing_test.py` compares the unchanged original and rebuilt parent
routine, real record-array traversal, actual memory helpers and actual shared
layout callbacks in 292 scenarios. It checks ordered calls, full AWIND/private
and shared-record bytes, bitmap contents, row tables, shared surfaces and
releases. Cases cover format/size changes, half resolution, contradictory
limits, view/display constraints, shared-image expansion, missing layouts,
service acceptance, controller enumeration, fixed-point overflow and the
unchecked failed-DIB write. Region rebuilding now executes unchanged in both
images, as do surface creation and mouse-area layout. Existing renderer
display/capability/fill services remain
observed. No host window, display, heap or COM calls run.
The complete native suite and VC5 build pass.

The parent currently scores 46.41%, with substantial branch/stack/register
matching work. All three layout/control callbacks score 100% in that fixture.
The control callback's callee is explicitly marked STUB and is not matching
evidence. Only the two linked shared-layout callbacks contribute to the main
report's 345 functions, including the now linked backing and mouse-area routines.

## 3D dialog window

`dialog_window.cpp` implements Dialog3DWindowProcedure (`0x00406390`). All
996 bytes measured by the PDB and the following 12 bytes match retail.
OpenAppWindowDialog stores the private state in AWIND before passing the
window in LPARAM. The setup case reads this argument independently. The
other state-dependent paths require a bound control. VC5 loads the local
from the LPARAM stack slot at 0x004063b2 when the binding is absent.
Explicitly assigning LPARAM to the private state pointer changed the
register allocation and the positions of the shared returns.

The procedure reads AWIND from GWL_USERDATA. WM_USER+103 associates an AWIND, applies
the observed 0x88020000 flags, clears offscreen_num and size limits, obtains a
window DC, creates the compatible DC and invokes resizing. It then releases
the window DC and selects transparent background mode. Failures are ignored as
in retail, and handles stored by resizing are reloaded before cleanup.

Focus gain sets the shared focus flag only when the private dialog-control
table is nonempty and calls native IMM32 ImmAssociateContext with NULL. Focus
loss clears the flag. The first button-down when an eligible dialog lacks
focus sets focus and falls through to DefWindowProc without input routing.
Other button/move messages route through 0x00407670 with unsigned packed
coordinates. Key-down routes WM_USER+104 with x equal to the key and sentinel
y=0x7FFE, then returns zero regardless of the router result. WM_CHAR returns
zero; WM_GETDLGCODE requests arrows and characters.

Paint and WM_USER+102 select the owned bitmap, draw three inset black frames
when focused, select/realize the system palette and present the child client
area. Palette devices use 0x004109E0; others use native BitBlt. The original
palette and bitmap are restored, the window DC is released, and DefWindowProc
still runs. WM_DESTROY deletes the bitmap/DC only when offscreen.image is set,
clears that pointer and separately frees offscreen.rowtbl. Private handles
remain unchanged even after deletion, retaining the retail behavior.

The private AppWindowData now types offset 0x34 as the borrowed window HDC and
offset 0x74 as the existing RecordArray of dialog controls, with compile-time
size/offset checks. The record-array interpretation is verified both by input
enumeration at 0x00407670 and allocation at 0x00412DA0 (growth 32, record size
20). Focus tests read its count rather than inventing a Boolean field.

The test-only dialog_window_fixture.exe links the unchanged production object
and actual FreeMemory. Three explicitly failing fixture functions exist only
to resolve pending callees; emulation observes those boundaries instead of
executing their bodies. The former emulator supported function-entry
observers without changing code bytes. No Windows call reaches the host.
The 1,514 differential cases compare ordered calls, return values, complete
AWIND/private bytes, association and focus state against unchanged retail x86.
They cover every message through WM_USER+111, image/row ownership, ignored
cleanup failures, focus reentrancy, key/mouse encoding, palette/non-palette
painting, failed GetClientRect and initialization with changed shared handles.
This verifies the procedure around its boundaries; it does not verify the
three observed callee bodies. Input routing remains pending; backing management
and palette presentation are independently verified above. The complete native
suite and VC5 build pass.

The historical isolated comparison scored 63.62%. The current report
includes the production procedure and its callees.

## Floating windows

`floating_window.cpp` reconstructs FloatingWindowProcedure (`0x00405D60`) and
links into the main comparison executable with a 100% reccmp score. The
1,493-byte code body had no code-entry matches in the 111-library scan; native
CRT onexit matched as a positive control. The standard Windows callback ABI
is retained. Private state uses the existing verified AWIND/AppWindowData C
interface; no additional wrapper object or virtual table is introduced.

WM_CREATE stores CREATESTRUCT::lpCreateParams in GWL_USERDATA. Move and size
notifications update undoc_pix and forward to the content child only while
that child belongs to this floating window. Activation posts WM_USER+110 to
the main window and dispatches event 0x20007; closing dispatches 0x20010 and
suppresses default destruction. WM_MOUSEACTIVATE explicitly activates the
non-client area while returning MA_NOACTIVATE. Background erasure returns one.

Non-client hit testing changes client hits into caption hits and restricts
resize edges/corners when either dimension has identical nonzero minimum and
maximum bounds. The observed 0x80400 flag mask bypasses those restrictions.
WM_USER+103 exchanges WS_SIZEBOX/WS_EX_CLIENTEDGE for fixed-size windows as
specified by the flags, then shows or hides and updates the window. Sizing
notifications and WM_USER+108/+109 forward to the content child. Caption
right-clicks choose the view or general context menu and retain signed screen
coordinates. Context-menu/palette notifications share the observed redraw
when the palette is dimmed. All other paths retain DefWindowProc's return.

`floating_window_test.py` executes the unchanged original and rebuilt x86
functions in Unicorn, without PE startup or host Windows calls. Its 4,245
cases compare return values, ordered API/event calls, GWL changes and all
AWIND/private bytes. Coverage includes every message through WM_USER+111,
resize hit codes with equal/unequal/zero/negative limits and both bypass bits,
style/visibility combinations, missing initial association, child parenting,
context-menu selection, signed coordinates and palette/activation states.
The final source arrangement also reproduces the original machine code;
native CRT/MFC/Win32 services are reused. The full test suite passes.

The main and child window procedures remain pending. A targeted Ghidra
export now defines their verified entries instead of leaving them as labels.
The 3D dialog procedure is reconstructed as described above; its call at
0x00418720 is the native IMM32 ImmAssociateContext import thunk, not a local
IME implementation. The generic ExportFunctions script accepts verified entry
addresses after its output/range arguments to support this analysis.

## Opening movie

`application_movie.cpp` reconstructs PlayOpeningMovie (`0x00402480`) and is
linked into the comparison executable. It scores 92% in the main reccmp report.
The 707-byte retail body had no matches in the 112-library scan, with native
CRT onexit matching as a positive control. Playback itself belongs to Windows:
the code loads MSVFW32.DLL and resolves the SDK's MCIWndCreateA entry, whose
VFWAPIV calling convention is required independently of the project's /Gz.

The routine clears MAIN/ShowLogo before looking for opening.avi, first using
the executable location and then the installation media location. It creates
and centers the MCI window, starts playback, drains thread messages and polls
Escape and the left mouse button between 250 ms waits. It preserves the retail
handling of all queued messages, including WM_QUIT. Playback completion or an
input abort sends MCI_STOP; playback failure still runs final cleanup. Closing
a created window restores ShowLogo to one. Earlier failures leave it zero.
The DLL is released, and the routine always returns FALSE as in retail.

The original checks the DLL handle rather than the resolved entry pointer;
this behavior is retained. The final foreground-window/process queries are
also retained although their results do not affect closing the window. The
remaining comparison differences include centering arithmetic scheduling and
the placement of the library-release guard.

`application_movie_test.cpp` observes the production source through simulated
Windows and MCI calls. It covers both file locations, missing files, DLL and
window creation failure, playback failure, an already stopped player, both
input aborts, message draining, centering, DLL lifetime and profile transitions.
It loads no video DLL, opens no window and plays no movie. The complete native
test suite passes without compiler warnings.

## Central application startup

`application_startup.cpp` reconstructs InitializeApplicationRuntime
(`0x00401C80`) and its no-op single-argument startup-dialog callback
(`0x004021C0`). The 1,332-byte retail startup routine had no matches in the
112-library scan; native CRT onexit matched as a positive control. The source
compiles with the standard VC5 options. It is not yet linked or counted in the
main reccmp function scores: several called functions still lack bodies.
`application_startup_internal.h` records the remaining direct dependencies
without supplying placeholder implementations. Platform initialization and
module discovery have reconstructed bodies but still require their dependencies:

| Entry | Remaining dependency |
| --- | --- |
| `0x00401160` | Platform linking: two pending window procedures, 3D input routing and backing-store callees listed above |
| `0x004021D0` | Processor-speed estimation |
| `0x0041BC80` | Internal FS6API service-table definition and remaining providers |
| `0x0040B110` | Shared modeless/wizard dialog entry |

Startup forwards to an existing MSCFSMAIN window unless DEBUG is present.
Otherwise it obtains the native MFC instance handle, requires at least
0xF00000 bytes of physical memory and 0x2000000 bytes of combined available
physical/page-file memory, and reads InstalledTo/InstalledFrom from the retail
HKLM product key. The available-memory addition retains DWORD wraparound.
Registry query failures are ignored and the key is closed after a successful
open. The preferred CD drive is checked first, followed by A through Z;
retry repeats the search and cancel returns failure. A successful alternate
drive is not written back to the installation-directory buffer.

Platform initialization precedes the desktop bit-depth check. A depth below
eight bits displays the original help-enabled error and returns failure without
the later timer-failure window cleanup. PREFS/FULL_640 controls the initial
graphics/fullscreen attempt. MAIN/ShowLogo and the ShowLogo command-line value
control the opening movie, suppressed only for ZoneLaunch states one or two.
The palette query runs with compatibility display false; sound and module
startup run with it true. Windowed startup makes a further graphics attempt.
Return values from graphics, movie and dialog initialization are ignored.

The private 16-byte dialog-1 state has a callback at offset 4 and a startup flag
at offset 12, verified by compile checks; the remaining two words are opaque.
The flag is true during module initialization and false before invoking the
application startup callback, followed by two modeless-dialog update passes.
When settings/profile data require default detail selection, a 486 receives
level one; unknown speed receives five; measured speeds through 166 receive
one, through 233 receive three and above receive five. A Direct3D interface
adds one. These thresholds and signed comparisons are preserved.

After updating the main window, startup accepts only a negotiated multimedia
timer period of exactly 50 ms. Capability failure or a different clamped period
detaches/destroys the native MFC main-window wrapper and clears the engine HWND.
On success it calls timeBeginPeriod(50), creates a periodic timer with 20 ms
resolution and posts WM_USER+107. Failed timeBeginPeriod, a zero timer ID or a
failed PostMessage do not change the returned success, as in retail. Period,
timer ID, settings flag and application callbacks have their verified addresses
in the shared application-state translation unit.

Startup reads AfxGetInstanceHandle inline and detaches the main window through
`g_app.m_pMainWnd`, as ShutdownApplicationRuntime does.

## Startup profile, help and module-discovery dependencies

`application_profile.cpp` reconstructs HasApplicationProfileSection
(`0x00409C40`, 100%), the FS6API configuration_section_exists provider. It asks
native GetPrivateProfileStringA for the section's key names using a four-byte,
zero-initialized buffer shared by the default and output arguments. Any positive
returned length means true. Thus a key with an empty value counts, an empty
section header does not, and a long key still counts when truncated. Native INI
tests cover these distinctions, missing files/sections, case-insensitive lookup
and cleanup of the local test file.

`application_help.cpp` reconstructs ApplicationStartupHelp (`0x00401B00`) and
ShowApplicationHelp (`0x00404500`), both at 100%. The callback forwards the
HELPINFO item handle and context ID with HELP_CONTEXTPOPUP and the writable
help-file pointer at `0x0041B024`, initially `help\\cfs.hlp`. The helper first
sends WM_COMMAND 0x1501 to the global main window when fullscreen mode is
nonzero, then returns native WinHelpA's result for the original supplied owner,
file, command and data. It does not substitute a custom viewer or bypass the
window procedure's fullscreen command. Tests observe both OS boundaries,
confirm ordering and pointer/data forwarding, and launch no help application.
The profile and help objects link in the normal comparison executable.

`module_discovery.cpp` reconstructs DiscoverApplicationModules (`0x00408A00`).
It registers the internal API first, scans the resource-0x9050 directory for
`*.DLL` with keep-loaded true, builds the executable-directory SIMSUI.DLL path,
registers it with keep-loaded false and then separately acquires it by name.
Finally it scans resource directory 0x9052 with keep-loaded false. The resource
buffer is MAX_PATH bytes, with MAX_PATH-1 passed to both string lookups. The
separate registration/acquisition preserves retail inspection and ownership;
registration/acquisition failures do not skip the final resource scan.

A relocation-masked comparison confirms the 136-byte discovery object matches
the retail entry, excluding 48 address bytes. This is an object comparison,
not a linked reccmp score. The source compiles, but its object remains excluded
until the real FS6API table is available; no replacement table or registration
stub is linked in production. RegisterBuiltinApiModule is reconstructed below.
The orchestration test observes order, the shared buffer and both keep-loaded
policies, including loader failure. Actual loader lifetime/reference counting
continues to be covered by the existing module-DLL tests. The library scan found
no entries for these routines; CRT onexit matched as a positive control.
The complete build and tests pass without warnings, and the HTML report is
updated for the three newly linked functions.

## Internal FS6API interface and registration

`fs6api.h` recovers the complete 864-byte FS6API C interface from PDB type
0x1516: all 216 original field names, exact offsets and typed stdcall callback
signatures. The header reuses existing module, window, image, file, sound and
application ABI types. It provides eight remaining data/enum definitions and
opaque forward declarations where only pointer types are evidenced. Every
field offset and total size are compile-checked with VC5. The six-word prefix
is separately checked against FS6LINK in `builtin_api.h`; this is an explicit
C module ABI, not a C++ vtable or inferred inheritance.

The exporter now supports primitive near-32 pointer leaves, external enums and
incomplete forward references used indirectly. It still rejects incomplete
aggregates by value and unsupported records. Ordinary data pointers no longer
receive unnecessary parentheses, which also prevents the SDK RGB macro from
misreading the original RGB type. Callback and pointer-to-array parentheses
are retained. GLOBAL and AWIND headers were regenerated with the same exporter;
their existing size/member-offset checks and all native tests still pass.

Regenerate the API header with:

```powershell
.venv/Scripts/python.exe scripts/analysis/export_data_types.py analysis/frontui_symbols.txt 0x1516 include/fs6/fs6api.h --external FS6LINK --external DLGTBL --external GLOBAL --external AWIND --external IMAGE --external IMG_FORMAT --external DATETIME --external UINT64 --external FILEMODE --external FILEPOSITION --external FILETYPE --external TSOUND --external SOUND_REQUEST --external SOUND_STATUS --external KEYBOARDQ --external KEYBOARDKEY --external MENUITEM --external RGB --external JOYDATA --external JOYTYPE --include global.h --include app_window.h --include types.h --include files.h --include sound.h --include input.h --include menu_item.h --include rgb.h
```

`builtin_api.cpp` reconstructs RegisterBuiltinApiModule (`0x00408CE0`). It appends
a module record, duplicates "FS6API - Internal", sets the native module handle
to null, obtains the ID from the actual table, exposes the verified FS6LINK
prefix and starts with reference count one. A relocation-masked comparison of
the 56-byte object matches retail, excluding 24 address bytes; this is not yet a
linked reccmp score. The object compiles but remains unlinked because the
complete service-table initializer is still absent. The extern declaration
emits no zero-filled or partial replacement table. The library scan found no
entry for this routine and matched CRT onexit as a positive control.

The shared SDK headers contain compile-time layout checks.

The annotation inventory separates service slots from distinct entry points:
210 non-null function fields refer to 207 distinct retail targets. Currently
145 targets have source/library annotations and 62 do not. This is an annotation
inventory, not an implementation-completeness or whole-EXE coverage claim.
Recompute it with the reusable table audit:

```powershell
.venv/Scripts/python.exe scripts/comparison/audit_table_annotations.py analysis/api_table.json src/COMBATFS --module COMBATFS --output analysis/api_annotations.json
```

## Application callback interface and basic configuration services

`application_callbacks.cpp` reconstructs the FS6API application_open
(`0x004098D0`) and application_close (`0x00409920`) providers, both at 100%.
Open copies six callbacks from the application-specific Linkage interface:
frame at +0x18, event at +0x20, timer at +0x24, startup at +0x28, close at
+0x2C and detail selection at +0x84. It returns true without invoking callbacks
or modifying the input record. Close returns true without clearing any slot.
This interface close is distinct from the existing window-close request at
`0x00409950`. The closing callback's zero-argument call is separately verified
in the main window procedure at `0x00402E36`.

`ApplicationLinkagePrefix` describes only the consumed C interface prefix,
including the checked FS6LINK header and opaque unread regions. Its 0x88-byte
extent is not asserted to be the original complete object size. Compile checks
cover all six callback offsets. Native tests link the real open/close bodies
and event dispatcher, checking unchanged input, all callback signatures,
replacement with null slots and no-op close. They start no simulator callback
subsystem or timer. The 69-byte open body had no library matches. The six-byte
close body matched unrelated C++ instance methods returning one; their symbols
and member ABIs do not establish library ownership of this verified C API entry.

`application_profile.cpp` also reconstructs the following public services:

| Function | Retail entry | reccmp |
| --- | --- | ---: |
| HasApplicationProfileKeyword | `0x00409C80` | 100% |
| ClearApplicationProfileSection | `0x00409CC0` | 91.67% |
| ReadApplicationProfileInteger | `0x00409CF0` | 100% |
| WriteApplicationProfileInteger | `0x00409D20` | 100% |

Keyword existence uses a four-byte native string lookup: an empty-valued key
does not count even though section enumeration sees its name. Section clearing
passes a two-NUL empty section to WritePrivateProfileSectionA. Its only report
difference is classification of the original zero-word source versus the
recompiled NUL string; the instruction sequence otherwise matches. Integer
get/set use the PDB's ULONG types. Get preserves the incoming default for a
missing key. Set formats the same 32 bits as signed decimal with native sprintf,
including 0x80000000 as -2147483648, then uses WritePrivateProfileStringA. Clear,
get and set always return zero, regardless of the native write result.

The native INI fixture now checks empty versus nonempty values, defaults,
round-trips of signed-boundary bit patterns and their exact decimal text,
clearing one section while preserving another, and file cleanup. No library
entries matched these four bodies. The updated normal build and full tests
pass without compiler warnings, and the HTML report includes the six new
linked entry points.

## Configuration strings, floating-point values and numeric arrays

Eight further public-profile functions in `application_profile.cpp` now link,
each scoring 100% in the main reccmp report:

| Function | Retail entry |
| --- | --- |
| ReadApplicationProfileIntegerArray | `0x00409D60` |
| WriteApplicationProfileIntegerArray | `0x00409E20` |
| ReadApplicationProfileDouble | `0x00409F20` |
| WriteApplicationProfileDouble | `0x00409F70` |
| ReadApplicationProfileDoubleArray | `0x00409FC0` |
| WriteApplicationProfileDoubleArray | `0x0040A080` |
| ReadApplicationProfileString | `0x0040A180` |
| WriteApplicationProfileString | `0x0040A1B0` |

These are the corresponding FS6API configuration int-array, float, float-array
and string get/set services. The string getter uses the caller's existing
buffer as both default and destination and returns the native Win32 character
count. Missing keys retain the default, and native truncation is preserved.
The string setter returns zero, including native write failure, and forwards
null values unchanged for key deletion.

The scalar double getter reads at most 29 characters into its 30-byte buffer.
It preserves the incoming value for empty/missing text; otherwise native
strtod determines the value, including numeric prefixes and invalid text.
Scalar and array double setters use native sprintf with the original `%f`
format (six fractional digits). The original fixed buffers and unbounded
formatting are retained, without additional range/length checks.

Array functions allocate count*15 bytes for ULONG values or count*30 for
doubles through the existing memory service and free the buffer after the
profile operation. Allocation failure returns ULONG(-1) immediately. Other
paths return zero, including native profile-write failure. Missing/empty text
leaves the entire output unchanged. Nonempty text is converted for exactly
count elements, using native strtoul with base zero or strtod, then strspn over
comma and ASCII space. Integer input therefore recognizes octal and hexadecimal
and preserves unsigned saturation semantics. Short arrays fill remaining values
with zero, while an invalid token can leave the cursor stuck and repeatedly
produce zero. Setters join elements with commas; integer output uses signed
decimal interpretation of the original 32-bit values.

The native profile test now runs these production routines with the real heap
and a local INI. It checks retained defaults, empty/invalid values, numeric
prefixes, octal/hex/unsigned overflow, exact decimal serialization, short and
malformed arrays, truncation and key deletion. A separate fixture links the
production profile object against an allocation-failure boundary, verifying
requested capacities, unchanged output and no freeing/reading of an unallocated
buffer, including zero-count allocation failure. No custom numeric converter
replaces the native CRT. The available-library scan found no matches for the
eight function bodies; CRT onexit matched as a positive control. The full VC5
build and test suite pass without compiler warnings and the HTML is updated.

## Configuration services for explicitly named files

`private_profile.cpp` reconstructs all thirteen private configuration services
and the typed configuration-file flush operation. These use the existing
AllocateTypedFilePath, native Win32 profile APIs and native CRT conversion;
they do not duplicate the file-type/extension resolver or numeric libraries.
All fourteen bodies are linked in the normal comparison executable.

| Function | Retail entry | reccmp |
| --- | --- | ---: |
| HasPrivateProfileSection | `0x0040A1D0` | 100% |
| HasPrivateProfileKeyword | `0x0040A240` | 100% |
| ClearPrivateProfileSection | `0x0040A2B0` | 96.43% |
| ReadPrivateProfileInteger | `0x0040A300` | 100% |
| WritePrivateProfileInteger | `0x0040A350` | 100% |
| FlushConfigurationFile | `0x0040A3C0` | 100% |
| ReadPrivateProfileIntegerArray | `0x0040A400` | 100% |
| WritePrivateProfileIntegerArray | `0x0040A4F0` | 100% |
| ReadPrivateProfileDouble | `0x0040A620` | 100% |
| WritePrivateProfileDouble | `0x0040A6A0` | 100% |
| ReadPrivateProfileDoubleArray | `0x0040A710` | 100% |
| WritePrivateProfileDoubleArray | `0x0040A800` | 100% |
| ReadPrivateProfileString | `0x0040A940` | 100% |
| WritePrivateConfigurationString | `0x0040A9A0` | 100% |

Each resolves the supplied base name plus its FILETYPE extension into an owned
heap string and frees it after the profile operation. They never substitute
the global profile path. Predicates return false on failed path resolution;
the string getter returns zero without modifying its supplied default buffer;
numeric operations, clearing, setters and flush return ULONG(-1). Array buffer
allocation happens after path resolution, so a later buffer failure releases
the already allocated path. Successful array operations release their text
buffer first and path second. Native read/write failures retain the original
zero-status conventions and default/conversion behavior of the public services.

Flush uses WritePrivateProfileStringA with null section/key/value and the
resolved filename. Clearing writes the same two-NUL empty section used by the
public variant; its remaining report difference is the classification of that
zero-word source as an unidentified offset versus the recompiled NUL string.
The named C++ string setter avoids collision with the SDK's generic
WritePrivateProfileString macro. The source does not add range, overflow or
formatting corrections absent from retail.

The native fixture links the actual path resolver, file-type registry, heap,
memory helpers and profile object. It checks a local TYPE_CONFIG file, scalar
and array round trips, unsigned bit patterns, empty/default/malformed values,
string truncation/deletion, section clearing, invalid file types and flush.
HeapWalk verifies no private-heap allocations remain beyond the baseline, and
the separate global-profile path is untouched. A boundary fixture verifies all
fourteen path failures, their differing return values and unchanged outputs,
then the four later array-buffer failures and exact path-release counts. No
resource or simulator DLL is needed. The library scan found no matches for
these bodies and matched CRT onexit as a positive control. The full VC5 build
and test suite pass without compiler warnings and the HTML report is updated.

## Arithmetic exception recovery

`arithmetic_exceptions.cpp` reconstructs the arithmetic filter and its three
helpers. None matched an entry in the available 112-library scan; the CRT
onexit positive control matched. The ordinary Win32 CONTEXT and
EXCEPTION_POINTERS types describe the verified saved-register offsets.

| Function | Retail entry | reccmp |
| --- | --- | ---: |
| RecoverIntegerDivision | `0x00414210` | 72.33% |
| DecodeExceptionSib | `0x00414840` | 100% |
| MaskFloatingPointException | `0x004149A0` | 100% |
| FilterArithmeticException | `0x004149C0` | 100% |

The filter handles seven floating-point exception codes and integer division
or overflow, propagating other exceptions. Floating-point recovery clears live
x87 exception status and masks the six exceptions in FloatSave.ControlWord.
Retail clears the status with an inline FNCLEX, which the source keeps under
the project's inline assembly exception.

Integer recovery recognizes F6/F7 DIV and IDIV, optionally prefixed by 66.
It supplies width-specific saturated quotient/remainder values and advances
Eip past the decoded instruction. Unsigned division fills the result fields
with ones without loading the divisor. Signed division uses the divisor sign
and dividend high-part sign; negative results use -127, -32767 or -2147483647,
and the remainder is the corresponding positive maximum. Partial-width writes
preserve the unaffected upper register bits. The decoder retains retail's
unsigned disp8, DWORD memory reads for all operand widths, full general-register
selection for byte operands, and SIB length accounting even for register r/m=4.
These are observed behavior, not an attempt to implement a general x86 decoder.

An earlier comparison checked return values and the entire saved CONTEXT against retail in 4,557
cases: all SIB register combinations, register operand widths/signs, memory
addressing, large disp8 values, rejected opcodes and exception dispatch. The
rebuilt CRT clearfp import is explicitly stubbed in emulation; these comparisons
verify saved-context changes, not live FPU status. No binary patching or emitted
replacement machine code is used.

The separate native VC5 test checks CONTEXT size, unchanged fields, propagation
of an unrelated RaiseException, continuation of an explicitly raised floating
exception, and clearing real x87 divide-by-zero status through the native CRT.
The full build and test suite pass without compiler warnings. Continuation of
an actual unmasked x87 hardware fault remains unverified: an exploratory native
test did not complete on this Windows host and was stopped; its cause has not
been determined. The reconstruction retains the original FloatSave-only update.
The enclosing RunWithArithmeticRecovery wrapper (`0x00414A10`, 82.35%) uses
native VC5 `__try`/`__except` and preserves the callback return value. The
filter returns only CONTINUE_SEARCH or CONTINUE_EXECUTION, so its empty handler
cannot execute. Remaining matching differences include a stack temporary for
the callback result, the scope-table address and padding. Native tests now
exercise this production wrapper with normal, nested, explicitly raised and
unhandled exceptions. Real signed/unsigned division by zero and signed
INT_MIN/-1 overflow continue with the verified saturated quotient; an ordinary
signed division retains its normal quotient.

## Original executable section sizes

The verified retail COMBATFS.EXE is 132,096 bytes (129 KiB). Its .text section
has 97,106 virtual bytes and occupies 97,280 bytes (95 KiB) on disk; this
includes linked runtime/library code, not just application logic. Raw .rsrc
storage is 12,800 bytes (12.5 KiB). Other raw sections occupy 6,656 bytes
(.rdata), 6,144 bytes (.data), and 8,192 bytes (.idata); PE headers account
for the remaining 1,024 bytes. These figures exclude external DLLs and game
assets. The .data virtual extent is larger than its raw file storage because
zero-initialized data needs no corresponding bytes on disk.

## Images and graphics release

The shipped PDB provides the complete `IMAGE` C interface: `IMG_FORMAT format`,
`PIXPOINT dim`, `ULONG pitch`, `char** rowtbl`, `ULONG len`, `char* image`, and
`void* surface`, totaling 32 bytes. `PIXPOINT` has signed LONG x/y members and
`IMG_FORMAT` has six pixel formats plus `IMG_MAX`. `images.h` preserves those
names, types, and fields. `images.cpp` reconstructs creation (`0x0040CC10`),
storage release (`0x0040CC70`), destruction (`0x0040CCA0`), and resizing
(`0x0040CCC0`); all four score 100% in the test report. The format byte widths
are 1, 1, 2, 2, 3, 4, with rows padded to a DWORD boundary. Resizing retains
existing data for unchanged dimensions and otherwise zeroes new storage and
rebuilds row pointers. Storage release leaves dimensions, pitch, and length
unchanged. Creation leaves its output unchanged for invalid formats; if an
internal resize fails, the retail creation path does not free the new record.
Image objects compile but remain test-linked with the memory/type group.

The cursor record embeds this original `IMAGE` at offset 8. Allocation and
palette, hotspot, cursor-drawing, and damage-tracking sites establish the
remaining 0x854-byte layout: borrowed cursor, owned HBITMAP, IMAGE, 256 RGBQUADs,
hotspot, current/previous rectangles, 256 converted pixel values, and their
format. `CursorBitmap` and these outer member names are reconstructions;
compile-time checks verify every major offset. The HBITMAP owns its pixel
storage; the borrowed cursor is not destroyed by bitmap release.

`ReleaseCursorBitmap` (`0x004160A0`), `ReleaseFullscreenGraphicsUI`
(`0x00417420`), `ReleaseGraphicsSurfaces` (`0x00415650`), and
`ReleaseGraphicsInterfaces` (`0x004156D0`) all score 100% in the main report
and are linked into that executable. None of the eight new bodies matched
the available libraries; the CRT control did. Fullscreen cleanup flips to GDI,
detaches the clipper, deletes the three owned regions, destroys six owned cursor
copies, and releases the cursor bitmap. Surface release notifies application
windows before freeing back surface, primary surface, and palette. Interface
release flips first, releases surfaces, then releases the queried 3D interface
and DirectDraw, clearing their pointers. Surface cleanup is conditional on a
primary surface, as in retail. The released 3D interface is now identified as
IDirect3D3 by its retail IID and uses its complete SDK declaration.

Tests cover all image formats, row padding/pointers, zeroing, unchanged-size
reuse, resize, release/rebuild, invalid formats, and null destruction. Graphics
tests derive complete mock surface and palette interfaces from the SDK and
verify the COM release order, repeated teardown, missing-primary behavior,
four successful native GDI deletions, six successful owned-icon destructions,
and preservation of the borrowed cursor. The native deletion APIs are wrapped
only in the test translation unit to observe actual successful calls; main
comparison objects call the real imports directly. The independent SDK C
vtable check also verifies surface/palette Release slot 2 and its signatures.
The graphics release chain, central initialization, window-mode transitions
and application-close API now link with the memory/module/file groups.

## DirectPlay library object

`directplay.cpp` reconstructs the complete loader object at `0x0041E648` and
four module-level wrappers at `0x00415E80` through `0x00415F00`. The six class
methods, four wrappers and four compiler-generated lifetime helpers score
100% in reccmp. The class name and member names are inferred.

The non-polymorphic object owns one `LoadLibraryA("dplayx")` reference and has
the following verified x86 member layout:

| Offset | Member | Evidence |
| ---: | --- | --- |
| `0x00` | Module handle | `LoadLibraryA` result, later `FreeLibrary` argument |
| `0x04` | Availability flag | Written by constructor, read at `0x00414B30` |
| `0x08` | Default provider GUID | Sixteen zero bytes copied at construction |
| `0x18` | Create procedure | `DirectPlayCreate`, three stdcall arguments |
| `0x1c` | Lobby procedure | `DirectPlayLobbyCreateA`, five stdcall arguments |
| `0x20` | Enumerate procedure | `DirectPlayEnumerateA`, two stdcall arguments |

Object size is `0x24`. There is no object vtable. Calls on the created COM
objects use the standard `IUnknown` interface from the VC5 headers, not a
reconstructed function table: `QueryInterface` occupies slot 0, and `Release`
occupies slot 2 (`+0x08`). The disassembly independently verifies both target
slots, their stack arguments and the retained/released output references.
Only these inherited COM operations are required here, so outputs currently
use the common `IUnknown` view.

The requested GUIDs are recovered directly from `0x00419D10` and `0x00419DD0`.
They correspond to `IDirectPlay4A` and `IDirectPlayLobby3A` in Wine's
[DirectPlay header](https://raw.githubusercontent.com/wine-mirror/wine/master/include/dplay.h)
and [lobby header](https://raw.githubusercontent.com/wine-mirror/wine/master/include/dplobby.h).
The enumeration callback signature is also corroborated by the former header.
These external declarations corroborate API identities; the retail binary
remains the behavioral and matching reference. Original DirectX 6 SDK headers
would be useful for the remaining consumers of these interfaces.

The loader preserves the retail behavior of assuming resolved exports are
present. Interface creation propagates creation and query failures, whereas
lobby creation returns zero after a successful creation even if the query
failed and left its output null. All temporary COM references are released.
The DLL remains loaded until object destruction. The compiler-generated
destructor callback is annotated as `$E2`; that VC5-local symbol may need a
disambiguated mapping when further global objects are linked.

The test uses the production implementation with loader API substitutes and
COM test objects. It checks unavailable DLLs, the availability probe, output
nulling, HRESULT propagation, lobby's query-failure behavior, reference counts,
provider callback forwarding, and module release. It also checks the x86 object
size. Neither the simulator nor an
installed DirectPlay runtime is needed. A real multiplayer session is not yet
validated.

## MFC application object

The CRT initializer table entry at `0x0041B00C` points to `0x004010B0`. It
constructs the application object at `0x0041C7A8` and registers its destructor
with `atexit`. The constructor passes a null application name to the imported
`CWinApp` constructor, then sets the derived vtable pointer to `0x00419020`.
The derived message map at `0x00419000` delegates to `CWinApp` and has only a
terminator entry.

The Visual C++ 5.0 `AfxWinMain` dispatches through the following slots. The
slot numbers are zero-based, and all four targets are x86 `__thiscall` members.

| Slot | Byte offset | Signature | Retail target |
| ---: | ---: | --- | --- |
| 35 | `0x8c` | `BOOL InitApplication()` | `0x00418780`, inherited MFC import thunk |
| 22 | `0x58` | `BOOL InitInstance()` | `0x00401110` |
| 23 | `0x5c` | `int Run()` | `0x00401130` |
| 28 | `0x70` | `int ExitInstance()` | `0x004010F0` |

`application.cpp` implements the framework constructor, destructor,
message-map accessors and all three lifecycle overrides, declared in
`application.h`. `CombatFsApp` is an inferred class name. The compiled
object uses the verified slots above. Its destructor writes the derived
vtable pointer before tail-calling `CWinApp::~CWinApp` whereas the retail
destructor tail-calls the base directly. InitInstance calls the shared empty
CRT entry, initializes memory, enables native MFC control containment and calls
runtime startup through RunWithArithmeticRecovery. Retail MFC42 ordinal 1134
is verified as AfxEnableControlContainer by its import-library record; the
source uses the library API with its default null manager. The empty call at
`0x004098C0` shares the verified native CRT `_setargv` entry, although the
original lifecycle source's name for that call remains unestablished. Memory
initialization failure is not tested before proceeding, as in retail.

Run invokes the guarded application loop, then returns virtual ExitInstance's
result. ExitInstance invokes guarded runtime shutdown, terminates memory and
returns native CWinApp::ExitInstance's result. The callback's loop/shutdown
return value is ignored. A masked comparison of the current application.obj
against retail confirms identical instruction bytes for all three overrides
(27, 31 and 22 bytes respectively); relocatable addresses are excluded, so this
is not yet a linked reccmp score. Calls and the virtual ExitInstance slot are
separately verified against the retail disassembly.

`application_lifecycle_test.cpp` compiles the production lifecycle source with
observed startup, loop, shutdown, heap and containment boundaries, a real MFC
application and the production SEH wrapper. It verifies both startup return
values regardless of heap success, native application identity, loop-to-shutdown
order, SEH continuation and native base-class exit results. It creates no
window and runs no simulator subsystem.

The body at `0x00401C80` is now reconstructed as described above, with explicit
declarations for its remaining dependencies. Consequently the build compiles
application.obj and application_startup.obj without linking either into the
comparison executable.
The original-address comments on these unlinked methods are retained; reccmp
function markers are deferred until the actual object can link. The HTML
report measures the linked reconstructed subsystems and
the CRT and MFC library code. The comparison executable is not yet a playable
reconstruction of the application.

For new linked definitions, add the verified original address comment required
by `AGENTS.md` and the adjacent reccmp marker. Ghidra headless analysis is
available through `G:\Apps\ghidra_12.1.4_PUBLIC\support\analyzeHeadless.bat`.
Use `analysis/` for local analysis databases.
