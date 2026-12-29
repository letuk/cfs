# Toolchain

The original is an x86 PE32 GUI executable with PE linker version 5.0, image base
`0x00400000`, subsystem version 4.0, and a COFF timestamp of 1998-10-02 22:03:46
UTC. Its imports include `MSVCRT.dll` and `MFC42.DLL`. It has no Rich header or
PE debug directory. The supplied `VCPP-5.00.iso` contains Visual C++ 5.0
compiler `11.00.7022` and linker `5.00.7022`. A build with these tools reproduces
the PE linker version and gives reccmp a comparable CRT startup routine at
original VA `0x004188D0`. Visual C++ 5.0 is the working toolchain. The exact
original compiler and service pack revision remain unverified.

Reconstructed translation units use VC5 `/Gz` so ordinary free functions use
the stdcall convention without repeating a keyword in each declaration.
Their verified retail stack cleanup supports this build choice; the original
project settings themselves are unavailable. C++ instance members retain their
normal member calling convention. The CRT comparator adapter explicitly uses
`__cdecl`, and Windows/COM declarations retain their standard API macros.
Compile clients of the reconstructed headers with the same `/Gz` setting.

`build.cmd` uses `/DEBUG` to produce the PDB used by reccmp. It links the DLL
CRT startup from `MSVCRT.LIB` and retains its exit-handler object with
`/include:_atexit`. The retail CRT startup call at `0x00418A21` targets the MFC
`WinMain` wrapper at `0x00418AD0`. `MFCS42.LIB` supplies that wrapper and the
other application startup routines in `appmodul.obj`. The wrapper calls
`AfxWinMain` through the `MFC42.DLL` import at ordinal 1576.

## Matching settings

The shared VC5 options are `/Gz /O2 /Ob1 /MD /Z7`. COMBATFS adds
`/GX /DSTRICT /D_AFXDLL` for exception cleanup, typed handles and shared MFC.
SIM1 adds `/D_KERNEL32_` to call its only kernel32 import through a thunk.
NMAKE applies the same command line to every source in a module.

The table counts function rows with a JSON matching score of exactly 1.
Each row changes the selected settings as indicated. The SP3 test replaced
the compiler binaries only. All comparisons used the same VC5 linker,
libraries, source and object order. A dash means raw bytes were not measured.

| COMBATFS configuration | reccmp 100% | Identical raw spans |
| --- | ---: | ---: |
| Previous per-file options | 435/492 | 57/486 |
| Selected settings | 436/492 | 57/486 |
| Omit explicit `/Ob1` | 436/492 | – |
| `/G4` or `/G5` | 436/492 | 57/486 |
| `/Ob0` | 435/492 | 57/486 |
| `/Op` | 435/492 | 57/486 |
| Omit `/GX` | 433/491 | – |
| VC5 SP3 compiler | 423/492 | 56/486 |
| `/Oi-` | 394/492 | – |
| `/Oa` | 359/492 | – |
| `/Ob2` | 319/486 | 45/480 |
| `/G6` | 167/492 | – |
| `/Oy-` | 86/492 | – |
| `/Os` | 62/492 | – |
| Replace `/O2` with `/O1` | 58/492 | – |

Only the scalar deleting destructor at `0x00401080` changed score from
the previous COMBATFS build, rising from 70% to 100%. The tied CPU options
provide no evidence for a specific processor switch. Keep the compiler
default. The retail unwind path in LoadWaveData supports `/GX`.

A full-module `/G5` recheck on 2026-12-19 compiled all 147 current COMBATFS
translation units, including generated COMMON storage, with one uniform flag
set. Every executable COFF section matched the corresponding production
object byte for byte. The linked report retained 459/494 exact JSON scores,
251/488 identical raw spans and 218 aligned entries. `/G5` therefore provides
no code improvement over the current default. The isolated full compile also
reported the known C4075 initializer-area warning and C4035 missing-return
warning; successful incremental builds do not recompile those sources.

SIM1 retained 146/309 perfect scores and 20/309 identical spans. The mean
of the JSON function scores fell from 71.56% to 71.43% across the transition
to uniform options. Eight partial matches changed in engine and lateral
control code. Uniform `/Ob0` yielded 145 perfect scores and `/Ob2` yielded
131. Adding `/GX` gave no improvement. These tests establish a working
baseline without identifying the original project settings uniquely.

### Declaration context

VC5 orders commutative operands and local stack slots by internal symbol
numbers. These depend on the number, names and order of all declarations
visible before the function. This includes parameter names in prototypes.
In MAIN, removing the parameter names of a single unrelated prototype changed
two weather functions. Two enumeration constants did the same, while `#define`
constants had no effect.

Such a difference is a context tie. To recognize one, compile the function
with an increasing number of unused declarations in front of it. If it matches
for some counts, the source form is right and only the context differs. Look
for natural reasons, such as the order of includes, parameter names or the
owner of a declaration. Do not add unused declarations to the sources.

### Order of variables

VC5 writes `static` variables without an initializer to `.bss` in an order that depends on their names.
The order of the declarations has no effect. An explicit `= 0` keeps the order of the declarations, and the
variables stay in `.bss`. In C, external variables without an initializer become common variables, which the
linker places behind `.bss`.

This matters for functions that compare a pointer with the end of an array, because reccmp names the
variable behind it. `StartSmoke` in MAIN is an example.

### Telling C from C++

A module can mix C and C++ units. The same source can compile differently in
the two languages. These signs help to select the file extension:

- A function that ends without a return value although callers use one must be
  C. VC5 C++ reports error C2202.
- A `static` variable of type `char` or `short` loaded with a DWORD access points to C.
- If both languages give the same score, the unit offers no evidence.

### Constants in registers

VC5 keeps a constant such as 0, 1 or 0xffff in a callee-saved register once it is
used often enough in a function. A retail function with such a register that
the rebuilt one lacks usually has one more use of the constant, for example
a separate assignment in each branch or an explicit comparison. The reverse
also holds.

### Identical functions

`/OPT:REF` in VC5 LINK also folds identical external functions into one address.
MAIN shows this at 0x209346e0. Static functions stay separate. Several
annotations for one retail address can therefore be correct.

## Linker runtime

VC5 LINK imports `qsort` from MSVCRT. The order of import slots within
a DLL depends on the runtime. In the initial COMBATFS linker comparison,
the host CRT produced 48 correct slots in the test link. The January
1997 VC5 redistributable produced all 329 at their retail addresses.

The order in `COMBATFS.imports.rsp` controls library member extraction.
The four `_NULL_THUNK_DATA` symbols for KERNEL32, USER32, GDI32 and MSVCRT have
a literal ASCII DEL prefix (0x7f) immediately before the DLL name. This
byte is part of each COFF symbol name in the VC5 import libraries. Preserve
it when editing the file. Changing when LINK extracts these members changes
the order of equal keys in the thunk sort. Reordering the associated imports
keeps the IAT fixed while bringing the hint/name records closer to retail.

### Ordering import names

The [name layout](../scripts/build/COMBATFS.names.toml) lists contiguous
runs in the retail hint/name table. Their order differs from
the extraction order required for the IAT. The [import library builder](../scripts/build/import_library.py)
reads the VC5 archives and groups the existing hint/name records for each
run in a shared contribution. For KERNEL32, USER32 and GDI32 the first
requested member owns the `.idata$6` table. Individual `.idata$4` and `.idata$5` entries use x86 DIR32NB
relocations relative to that table. LINK resolves the final RVAs.

MSVCRT has seven imported functions with live VC5 thunks. Their name
records remain attached to the original archive members. For the other
28 imports the linker response file requests six separate `.idata$6`
groups between the existing names and DLL descriptor. A final `.idata$7`
group places `_strcmpi`, `_strupr` and `_setmbcp` after `GetStartupInfoA`.
The generated archive preserves the long CRT object names and indexes
absolute and common symbols required by the startup code.

This reconstruction applies only to functions called directly through
`__imp_` symbols. The generated members contain data only. The builder
preserves the other VC5 members, including descriptors, terminators and
the late CRT dependency on `GetStartupInfoA`. VC5 groups imports by the
DLL member name, which must be preserved in the COFF archive index.
The build requires neither a retail PE nor a map from a previous link.

NMAKE copies LINK.EXE and the VC5 MSVCRT.DLL to `build/COMBATFS/linker`.
The empty `LINK.EXE.local` file enables Windows DLL redirection for that
copy of LINK. The application still imports MSVCRT normally. SIM1 uses
the default linker command. The VC5 redistributable has SHA-256
`D398DE0DA85572AE6E40254F93FFE0AB0BC4BFCB77681B4A0C358493552707BB`.

## Win32 resources

COMBATFS uses VC5 `SHAREDIDE\BIN\RC.EXE` with `RCDLL.DLL`.
RC reads the German resource script as UTF-8
with `/c65001`. The original images are not part of this repository. The
[resource extractor](../scripts/build/extract_resources.py) reads the icon,
cursors and bitmaps from the retail images under `original/` during the build
and writes them to `build/<target>/resources`. RC assigns image IDs in
declaration order. The icon comes first to give its five images IDs 1–5.
The three cursors then receive IDs 6–8.

The [resource object builder](../scripts/build/resource_object.py) reads
the numeric records from RC and emits x86 COFF with a directory in
`.rsrc$01` and payloads in `.rsrc$02`. VC5 LINK resolves the data RVAs
through DIR32NB relocations. Directory timestamps are zero, the major
version is 4 and the data entries specify code page 1252. VC5 CVTRES
instead used the build timestamp, version 0 and code page 0.

Twelve supplied images contain a trailer between a resource and its DWORD
alignment. The first byte is 1, followed by a little-endian 16-bit length
and that many bytes of opaque data. The observed lengths are 100, 104,
108 and 112. For example, FrontUI.dll has 104 bytes after bitmap 131
and CFSCONV.exe has 112 after dialog 101. Their alignment fills are
respectively one and three bytes.

In COMBATFS the trailer follows the 938 bytes of German string block 1
at RVA 0x25b7e. Its 104-byte body starts at file offset 0x1fd81 and its
meaning is unknown. The resource extractor writes it to `combatfs.bin`.
The builder creates the three-byte header from the asset length and keeps
the recorded resource size equal to the length supplied by RC.
The file ends with 27 copies of `PADDINGXXPADDING`. The `PAD` and `PA`
suffixes after string blocks 1 and 94 agree with restarting this pattern
at each alignment boundary. The object builder applies it to DWORD and
512-byte file alignment. VC5 LINK includes the final 432 bytes in the
resource directory size (0x3200 versus retail 0x3050). The virtual size
of the section is 0x3200 versus retail 0x4000.

## DirectDraw import library

The [DirectDraw definition](../src/COMBATFS/platform/ddraw.def) lists the
first eight names in the older DDRAW.dll export name table, ending at
the last name used by COMBATFS. Two DLLs in the DirectX 6 SDK installer
have this same prefix. Inside `DIRX6SDK.98\extras\msie401`, the archives
are `eng\Dxmini.cab` and `jpn\Directx.cab`. Their zero-based name indices
for `DirectDrawCreate` and `DirectDrawEnumerateA` match both retail hints.
This identifies a compatible export layout. The original import library
version is unknown.

VC5 LIB uses the definition and the stock VC5 DDRAW.LIB to resolve the
decorated x86 symbols and generate `build/COMBATFS/ddraw_imports.lib`.
Warning LNK4001 is expected because the symbol input is an archive with
no standalone object files. The build needs neither extracted DLL.

## DirectX 6 SDK library

COMBATFS uses the Microsoft x86 `dxguid.lib` from the July 1998 SDK.
With the supplied archive in the sibling `_tools` directory, extract this
single member with 7-Zip from the project root. No SDK installation is needed.

```powershell
& 'C:\Program Files\7-Zip\7z.exe' e ..\_tools\DIRECTX6_SDK.EXE 'DIRX6SDK.98\lib\dxguid.lib' -otools\dx6\lib -aos
Get-FileHash tools/dx6/lib/dxguid.lib
```

The extracted file is 42,584 bytes with SHA-256
`9527ECD17D5DC703C8C9AEC374B8C2C9CE21D0E2E4A5C05361F0205A1F55C34A`.
It supplies the five verified IIDs for DirectDraw4, Direct3D3, the Direct3D
HAL device, DirectPlay4A and DirectPlayLobby3A. Linking the stock archive
directly puts eight extra entries before the CRT scope table. The Borland
archive in the same installer has the same 379 identifiers. The exact SDK
revision used for retail remains unknown.

The [table generator](../scripts/build/guid_table.py) checks the SDK archive
hash and reads its named GUID constants in COFF section order. The
[COMBATFS layout](../src/COMBATFS/platform/directx_guids.toml) excludes 13
SDK entries, moves `GUID_MotionCompCallbacks` and supplies five verified
retail identifiers whose original names are unknown. The generator keeps
distinct SDK symbols with equal values. It needs no original executable.
VC5 compiles the resulting `build/COMBATFS/directx_guids.c` with the module
flags. The comparison link places the 371 entries at 0x00419170 through
0x0041a89f inclusive.

## COMBATFS library and linker settings

The COMBATFS link uses `/OPT:REF,ICF`. FS6API refers directly to
`GetApplicationTime`, the timeGetTime thunk at 0x004099c0.
The disk type query shares 0x0040be40 with the default CRT math handler.
VC5 LINK left the two bodies separate with the stock MSVCRT archive and
debug-enabled application objects. The build recompiles Microsoft's
`MERR.C` with CodeView information and the CRT's default cdecl convention.
LIB replaces that member in a build-local `runtime_base.lib` before the
import library builder produces `runtime.lib`. Linking the
object outside the archive displaced `__defaultmatherr` and the following
uninitialized data by eight bytes. The SDK and VC5 libraries remain unchanged.
SIM1 uses its original libraries and linker settings.

## Assembler

FE.DLL contains [hand-written assembler](modules/FE.md#assembler-part). It is built
with MASM 6.11 and `/coff /Cx /Zd`. The VC5 linker accepts its objects. It also accepts
those of MASM 8.00, but reports LNK1000 for objects of MASM 10 and 14.

The build expects `ML.EXE` and `ML.ERR` in the ignored `tools/masm` directory. With the
contents of the MASM 6.11 disks in `../_tools/masm611`, unpack them without running
the setup program:

```powershell
New-Item -ItemType Directory -Force tools/masm
.venv/Scripts/python scripts/build/unpack_kwaj.py '../_tools/masm611/DISK1/BIN/ML.EX$' tools/masm/ML.EXE
.venv/Scripts/python scripts/build/unpack_kwaj.py '../_tools/masm611/DISK1/BIN/ML.ER$' tools/masm/ML.ERR
```

`ML.EXE` has 388,608 bytes and the SHA-256
`94595b9ccc09dbcaf6b877aa11a35576f78de2ab0eb39546abfde430b79dce2f`.

## Local setup

From the project directory, create the virtual environment and install the
pinned reccmp release. This setup was verified with Python 3.14 and `uv`.

```powershell
uv venv --python 3.14
uv pip install -r requirements.txt
```

With the supplied ISO at `../_tools/VCPP-5.00.iso`, extract the compiler, linker,
headers, libraries, and their runtime dependencies. The media layout is
preserved under `tools/vc5/`.

```powershell
New-Item -ItemType Directory -Force tools/vc5 | Out-Null
tar -xf ../_tools/VCPP-5.00.iso -C tools/vc5 DEVSTUDIO/VC/REDIST/MSVCRT.DLL
tar -xf ../_tools/VCPP-5.00.iso -C tools/vc5 DEVSTUDIO/SHAREDIDE/BIN/RC.EXE DEVSTUDIO/SHAREDIDE/BIN/RCDLL.DLL DEVSTUDIO/VC/BIN DEVSTUDIO/VC/CRT/SRC/MERR.C DEVSTUDIO/VC/INCLUDE DEVSTUDIO/VC/LIB DEVSTUDIO/SHAREDIDE/BIN/MSPDB50.DLL DEVSTUDIO/SHAREDIDE/BIN/MSDIS100.DLL DEVSTUDIO/VC/REDIST/MSVCP50.DLL
tar -xf ../_tools/VCPP-5.00.iso -C tools/vc5 DEVSTUDIO/VC/MFC/INCLUDE DEVSTUDIO/VC/MFC/LIB/MFC42.LIB DEVSTUDIO/VC/MFC/LIB/MFCS42.LIB DEVSTUDIO/VC/MFC/LIB/MFCS42.PDB
```
