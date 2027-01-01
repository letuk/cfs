# Matching idioms

Source forms that removed differences between VC5 output and the retail code in this project. The function or
module in parentheses is where the form was found. They are experience, not rules: another form can be right
elsewhere. Use only forms that a developer could have written, see [AGENTS.md](../AGENTS.md). Compiler
settings and the effect of declarations are described in [toolchain.md](toolchain.md#matching-settings).

Add new findings to the section they belong to, not at the end.

## Procedure

1. Compare one unit with `scripts/comparison/match_object.py <target> <unit> --data` and `--diff`. It needs no link.
   Do not run it while experimental copies lie in the module tree. Keep these in `analysis/experiments`.
2. Fix wrong operations, types and control flow first, then the order of statements, then registers.
3. If only registers or the order of operands differ, test for a [context tie](#context-ties).
4. Build the module and run `report.ps1`. Rebuild after changes of lines, because reccmp uses the line numbers.
   NMAKE compares whole seconds: delete the `.obj` file in scripts that build quickly.
5. After 100% in reccmp run `compare_bytes.py --file --differences`. It shows wrong order and layout. Compare the
   annotated addresses with `build/tests/<target>/<target>.map` as well: `match_object.py` shows neither the
   order of functions nor missing variables.

## Control flow

### Returns and shared ends

- A jump to one shared epilogue: if/else that falls through to a common `return`, or `break` to a common `return result;`.
  A copy of the epilogue in the middle: a direct `return` there (LoadKeyboard, SetAppWindowColorTable).
- A callee-saved `push` only after the first early return: use one if/else-if chain with a common end instead of several returns.
- A branch from deep inside a block to a shared end without a flag: `goto` (InitializeGraphics). Many early errors that jump to one
  `*output = NULL; return error;`: `goto failed` into the block of a later failure (RegisterSound).
- A missing `mov eax,1` at the end: the function is `void`. `call f; ret` instead of `jmp f`: the function returns a value,
  for example `error = f(); return error;`.
- A failed check that is not merged with an earlier `return 0`: an inline function that sets a flag and returns 0 (BOOSTER).

### Branches

- One call with different constants from two branches: two calls in an if/else that the compiler merged, not `?:`.
  The same holds for several `sprintf` calls with different arguments (GetJoystickType).
- One argument list, then a choice between two direct calls: compute the arguments into locals, then `if (c) A(args); else B(args);`.
  A function pointer gives an indirect call (CompositeAppWindowImage).
- A forward `je` into a later call that another path shares: `if (a) { if (b) { f(); g(); } } else g();` instead of a combined condition.
- `p ? p : "*"` and `if (p) f(p); else f("*");` are scheduled differently (OpenFileSearch).
- `T** slot = &table[i];` or repeated `table[i]` decides whether calls are merged (CollectText).

### Comparisons

- `x >= 17 && x <= 80` and `x > 16 && x < 81` differ, as do `x >= 33750` and `x > 33749`. Use the constants of retail.
  A loop that ends with `cmp i,4*K; jbe` is `i <= 4`, not `i < 5`.
- `cmp` keeps the order of the operands: `b->left > s->left` or `s->left < b->left`.
- `cmp eax,<zero register>` after a call: store the result in a local first. `xor ebp,ebp; cmp eax,ebp`: an `int` local, then `if (!valid)`.
- `xor esi,esi ... mov esi,1; test esi,esi`: a BOOL that is set from a result (LoadKeyboard).
- `and edx,1; cmp dl,1`: `(x & FLAG) == FLAG`.
- `error = call(); return !error;` gives `test/sete`, `return !call();` gives `neg/sbb/inc`. `r = a && b; Push(r);` avoids a copied end.
- `cmp ax,[parameter]`: declare the parameter `unsigned short` and write the local on the left.

### Switch

- The bodies follow the order of the cases in the source. Decode the jump table and order them accordingly.
- A jump table that starts below the first handled case needs the empty cases (`case 1: case 3: break;`). A table needs a body for each
  case, `case 8: default:` becomes a chain of comparisons (LockGraphicsSurface).
- Separate identical bodies and combined labels differ: `mov eax,[mem]; cmp eax,ecx` and `cmp [mem],ecx`. Retail also has cases
  that repeat the default body (LoadHardwareSettings).
- Tests of a range plus one value (`jl; cmp; jle; cmp; jne`) are a `switch`.
- `unsigned char item = *p++; switch (item)` keeps the byte on the stack.

### Loops

- `while (TRUE) { if (...) break; ... }` is not rotated and keeps constants in front of the loop. `for (;;)` is rotated and copies the condition.
- A flag tested at the top and the limit at the bottom: `if (!found) for (...) { if (found) break; ... }`.
- `for (i = n; i-- != 0;)` and `for (i = 0, layer = first; i < 4; ++i, ++layer)` are forms of their own. So is `(int)(a - b)` in a condition.
- A copy of the counter that runs down in the slot of a parameter: `for (i = 0; i < count; ++i)` with `p[i]`, not
  `for (; count; --count, ++p)` (UnregisterKeyboardKeys).
- `while ((remaining -= count) != 0) { dst += count; count = min(...); memcpy(...); }` advances at the top (FillSoundStream).
- `remaining = i; --i; do { ...items[i]... --i; } while (--remaining);` gives a reduced index with a separate counter (FACILITIES).
- `first = list; for (list = list->next; ...)` walks a list with the parameter: `mov eax,[arg]; mov ebx,eax` (ACONTAIN).
- `mov ecx,[mem]; imul ecx,edi` instead of `mov ecx,edi; imul ecx,[mem]`, with `edi` stepping by a constant: the position is computed from
  a counter (`675 * i + 41`), and the compiler reduced it. The limit in `cmp` then is start + count * step (REALITY `DrawGrid`).
- `push arg; ...; mov ecx,[table+i*4]; call ecx`: `f = GetFunction(i); next = f(next);` with an inline function (ADVDRV).

## Statements and locals

- The order of independent statements changes scheduling and registers, even if the stores look the same. Try the possible orders.
  The place of each `= 0` decides which variable gets the shared zero register.
- The order of initialized declarations changes scheduling and slots. The names of locals and parameters change slots and operands:
  try the names of the Win32 SDK (GetFreeDiskSpace).
- Variables of an inner block and variables of the function get different slots. Try both.
- Compute a nested call into a local if retail calls it before it pushes the other arguments.
- A value used for several stores needs a local, or VC5 loads it again. If retail loads again, repeat the expression
  (`g_x[i->a].b`) instead of keeping a pointer (NextIndexedFile).
- Swapped operands of `*` and `+` have no effect. The position of a declaration can have one (ScrollMessage). The order of the two calls
  in `f(x) & g(x)` follows the declarations of the functions (IsInScope).
- A smaller frame than expected: one variable had two uses (TransferWindowOverlays). Some unused bytes: often a whole
  structure of which one member is used. Read the size of arrays from `rep stosd`.
- An uninitialized local can lie in the slot of a parameter. A parameter that is loaded again in one branch points to a variable
  that is not initialized there.
- Large initializers such as `char text[100] = { 0 }` last, `i = 0` first (BGL_EDIT).

## Types and structures

- `rep stosd` or `rep movsd` over members: a nested structure that is cleared or assigned (RegisterSound).
- Assignment of a small structure and copies of its members differ. Members of 8 bytes copied as a structure give
  `lea edx,[src]; mov; mov [edx+4]`.
- Brace initializers of local aggregates give store orders that no order of statements gives. VC5 C rejects structures inside the braces (C2115).
- `and reg,0xfffffff8` on a byte: `& ~7`, not `& 0xf8`.
- `xor eax,eax; mov al,[p]; or al,2; mov [p],al`: a local `unsigned` copy. `|=` gives `or [p],2`.
- `mov eax,[ushort global]; and eax,0xffff`: the variable is `static` or defined in the same file. With `extern` it is `xor eax,eax; mov ax,[...]`.
- `(char)(flag ? 'G' : 'F')` gives `setne dl; add edx,0x46`.
- `++(*p)->count` gives `inc [mem]`.
- A saved global that is loaded before the pointer of its target: `volatile` on the global (ACONTAIN, MAIN).
- An inline function that reads `*g_next++` leaves bytes on the stack, a macro does not (ADVDRV).
- Two integers behind a gap of four bytes on an 8-byte boundary are one structure of 8 bytes (SYM_MAPPER).

## Floating point

- The order of terms and parentheses changes scheduling: `(a * b) + (c * d)`, `a + (b + c)`.
- `fild; fmul 1/65536; faddp`: `(t = f / 65536.0) + i` with a `double` local.
- `x - OFFSET` with a negative constant and `x + 0.5` differ (NUMERIC).
- `360.0 * (x / 4294967296.0)` keeps two multiplications, `x / 360.0 * 4294967296.0` is folded.
- Two statements avoid folding and reversed subtraction: `c = h * 0.5; c += x;`, `value = Pop() * 1.8; Push(value + 32.0);`.
- A call in a local of its own changes the order on the FP stack: `c = cos(lat); width = height * c;`.
- If a function matches but raw bytes of constant addresses differ, compare the constants in `.rdata`. Their order follows the
  statements. `x = a - b; x /= 24;` and `x = (a - b) / 24;` give the same code, but another order (REALITY `ProjectPosition`).
- `fcom` followed by a test of `0x41` is `<=`.

## C, C++ and units

- Differences in the order of operands of `a + b` over a whole unit can mean that it is C and not C++. The core of COMBATFS is C.
  C macros for `lpVtbl` load the vtable before each call, C++ does not.
- `push -1; push handler; mov fs:[0]` around `new`: C++ with `/GX`. No change of the exception state around a call: the callee is `extern "C"`.
- Members of templates come at the end of a unit, inline functions of classes near their first use (CHAIN).
- The order of strings and tables in `.data` shows the units: first the tables of an object, then its strings in the order of use.
  Shared floating-point constants prove one unit.
- `static` functions can be emitted out of order. If all functions match but the addresses are mixed, remove `static` (WINMSG).
- Uninitialized variables behind all others are common variables. `COMMON_UNITS` and `COMMON_ORDER` in the makefile set their order.
  They are aligned to their size, up to 32 bytes.
- `.bss` of an object is aligned to 8 bytes only if it contains arrays or 8-byte variables. Unused variables explain other gaps.
- Calls through import jumps: `/D_KERNEL32_` or no `dllimport` in the header.
- Two identical functions at separate addresses: `/opt:ref,noicf` (ADVDRV).

## Context ties

[toolchain.md](toolchain.md#declaration-context) explains why declarations change the code. To test for a tie:

1. Put N unused declarations in front of the function in a copy of the unit. Start with 0 to 64. If nothing matches, continue in steps of
   37 to 61 up to 2048, because the symbol numbers repeat after that (ADVDRV needed more than 1000).
2. If some N gives 100%, the source form is right. Look for real headers with this effect: the header of the module, standard headers, or
   large ones such as `olectl.h`. Do not keep unused declarations. Do not add headers for a partial improvement.
3. If two functions of a unit need different N, look for another form of one of them that matches in the range of the other.

## Assembler

- Variables need `PUBLIC`, or reccmp scores identical code below 100%.
- A new module with assembler needs `data-sources: build/<target>/assembler.csv` in `reccmp-project.yml`.
- Retail aligns the data of most assembler objects to 16 bytes. MASM 6.11 aligns `_DATA` to 4 bytes, also with `SEGMENT PARA`. Fill the gap with
  a commented variable (SYM_MAPPER). A trailing gap before the next C object's data is filled the same way; in SLEW the
  six bytes after the last double keep `ImportTable` at 0x20a73060.
- `PROC USES` accepts the same register more than once. Listing the callee-saved registers and then all registers,
  `PROC USES ebx esi edi eax ebx ecx edx esi edi`, reproduces a prologue that saves both sets in that order and the
  matching epilogue before every `RET` (SLEW `Update`).
- `PROC USES eax` preserves AX across a call. WEATHERM's `InterpolateWords` keeps the mixing weight in AX for all
  following `MixCloudType` and `BlendWeather` calls; do not treat AX as a clobbered return value when reading those
  call chains.
- In MASM an index on a named field is a byte offset. WEATHERM's `[edi].GLOBAL.ground_alt[1]` reads the word at
  GLOBAL+0x21 (the second byte of the 32-bit `ground_alt`), not the next field. Check the assembled displacement
  before reconstructing the C type.

## reccmp annotations

- 97 to 99% with equal code usually means a missing annotation. Often it is `// STRING:` for a shared literal such as `""`, at its first use only.
- Buffers of a page or more need `// LIBRARY: <target> 0x...` with `// __chkstk`.
- Template members: `// TEMPLATE: <target> 0x...` and `// Class<T>::Member` in the next line.
- A `100% effective match` differs in registers. Look for `100% match`.
- A string slot wider than its text is a literal with an additional `\0`.

## Open cases

Do not repeat these attempts without a new idea.

- `PriorityQueue` in BOOSTER and FACILITIES: many variants of the class.
- `DrawMapGrid` in SYM_MAPPER (92%): number of declarations, runtime headers, place of `image`, forms of the comparisons. 95.7% at most.
- The compiler of Visual Studio 97 SP3 is worse than RTM for COMBATFS, see [toolchain.md](toolchain.md#matching-settings).
- WEATHERM weather-object functions: `CopyWeatherBlock` and `CloneWeatherItem` each have one reversed SIB byte
  (`[eax+ecx]` versus `[ecx+eax]`), `RemoveWeatherItem` schedules `mov edi,eax` after the zero test and
  `ApplyWeatherItems` still differs in register allocation and control-flow scheduling at 58.62%. Tried source
  operand order, temporary local aliases, guarded offset computation, signed/unsigned index types and pointer
  casts; no further change reproduced the bytes.
