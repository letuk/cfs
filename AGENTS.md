# General
- Suggest tooling that can be provided by the user if useful to accomplish a certain task.
- Do not use the computer skill. Ask the user to open applications like the sim or to perform actions like creating a new project or build if they are not directly controllable by via an API or MCP and deemed necessary for progression
- If asked to perform actions using the computer skill, note that clicking in sim has no effect because the in game mouse hides and only appears again when the user moves it.
- Keep only one project folder and its corresponding files. Do not create iteration specific files and folders. Perform iterations within the same project. Exceptions are only allowed when performing tests in which case they shall be kept separate from the main project.
- Keep the naming of scripts and other tooling that gets reused for other binaries general.
- Write documentation always in english
- Make commits and push when completing bigger tasks.


# Source reconstruction

- Write source for each module into the folder with the corresponding name
- Aim for readable, idiomatic C or C++ that a developer using the original toolchain could plausibly have written. Use structured control flow, descriptive names and types supported by the evidence. Recover operations, ownership and error handling from the observed behavior. Treat inferred names and source structure as reconstructions.
- Annotate each reconstructed function definition with its verified original binary and entry VA, for example `// Original: fsx.exe 0x010019e0`. Label reconstruction-only helpers and wrappers explicitly. If one source definition represents multiple original entry points, list the verified addresses and identify their roles.
- Use C++ classes when the evidence supports instance state, ownership, inheritance or virtual dispatch. Express abstract interfaces with virtual and pure virtual members where supported by the evidence, and model construction and destruction with C++ lifetime semantics. Reserve C-style structs and explicit function tables for verified C interfaces or concrete ABI constraints. Document any such constraint and verify vtable layout, slot signatures and target signatures separately.
- Organize new source into cohesive translation units where clear subsystem or ownership boundaries are supported by the evidence. Keep closely related functions and small helpers together with their owning code. Preserve source layout and linkage where verified build evidence shows they affect matching.
- Keep inline assembly out of reconstructed source, except where the retail code shows the original used it, for example instructions the compiler cannot generate (CPUID, RDTSC) together with the frame and register use of an `__asm` block. Keep such blocks minimal, and comment the retail evidence. Where the original toolchain's inline assembler lacks a mnemonic, emit the instruction with `_emit` and name it in a comment. Avoid instruction-by-instruction translations, artificial temporary variables, opaque macros and casts used solely to reproduce register allocation.
- Faithfully reproducing the original takes precedence over the style rules in this file. Prefer structured control flow, but use `goto` where the retail control flow shows it, for example a branch from inside a loop straight to a shared tail that skips intervening code, and structured forms tried with the original toolchain do not reproduce that flow. Comment each such `goto` with the observed control flow that justifies it.
- Read `docs/matching-idioms.md` before working on byte matches. Add new findings there, in the section they belong to.
- Pursue byte matches through plausible source forms and supported build options. Exclude hard-coded machine-code bytes (other than `_emit` under the inline assembly exception above), binary patching and dummy operations added solely to force a match.
- Avoid explicitly stating the function calling convention for every function if it becomes evident that group of functions use the same one. Adapt the build settings for these units instead to achieve the desired conventions.
- Look out for possible use of known libraries that might have been statically linked when analyzing the original. Use these libraries instead of trying to reconstruct the entire source of it.
- Avoid using build flags per translation unit unless the original provides clear evidence it did.

# Assembler reconstruction

- Write parts that were separate assembler in the original as `.asm` sources for MASM. This requires evidence beyond a low match, for example results in flags or registers, jumps into other procedures, repeated macro sequences or an object of its own. Record the evidence in the module documentation. Compiled code stays C or C++, however hard it is to match.
- Write source that can be maintained, never raw disassembly. Use descriptive labels and names for locals, `PROC USES` and `LOCAL`, typed `STRUCT` operands instead of displacements, named constants instead of magic numbers and macros for repeated sequences. If the meaning of a value is unknown, keep it and say so in a comment.
- Separate logical blocks with blank lines and comment their purpose, units and quirks, not single instructions. Document register inputs and results in registers or flags in front of the procedure.
- Assembler is a regular part of the module, not an option. Put it into the directory of its subsystem next to the C or C++ sources, not into a separate assembler directory.
- Follow the retail objects: one `.asm` file per object, with one `.inc` file per subsystem in address order. Keep shared macros, structures and constants in common includes and define each of them once.
- Annotate with `; FUNCTION: <module> 0x...` directly in front of `PROC` and `; GLOBAL: <module> 0x...` directly in front of data. Do not annotate the same address in C or C++ as well.
- Reproduce the retail encodings exactly. The assembled code has to stay identical while the source is made readable, so check it after each step. The rules against machine-code bytes and dummy operations apply here too.
- Keep a readable C or C++ version of the same functions as documentation. Put it into the `reference` directory of the module, mark it with `// Original:` only and build it as a separate reference image, not into the module.

# Tooling
- Use reccmp to generate html reports
- You can use Ghidra in headless mode for analysis found in "G:\Apps\ghidra_12.1.4_PUBLIC"
- Useful build tools are available under G:\Projects\Reversing\_tools