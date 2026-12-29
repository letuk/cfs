; Common head of the assembler sources of UTIL.DLL.

.486
.MODEL FLAT, STDCALL
OPTION CASEMAP:NONE

INCLUDE fs6\module_calls.inc
INCLUDE module\services.inc

; C sources of the module
EXTERNDEF C ImportTable:UtilityImports
