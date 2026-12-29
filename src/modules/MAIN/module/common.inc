; Common head of the assembler sources of MAIN.DLL.

.486
.MODEL FLAT, STDCALL
OPTION CASEMAP:NONE

INCLUDE fs6\module_calls.inc
INCLUDE module\structures.inc
INCLUDE module\services.inc
INCLUDE module\scenery.inc

; C sources of the module
EXTERNDEF C ImportTable:MainImports

; Pushes a 16-bit argument. It takes 32 bits on the stack, the upper half is not written.
PushWordSlot MACRO value
    sub     esp, SIZEOF WORD
    push    value
ENDM
