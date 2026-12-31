; Shared declarations for the SLEW assembler object.
.486
.MODEL FLAT, STDCALL
OPTION CASEMAP:NONE

INCLUDE fs6\module_calls.inc
INCLUDE module\services.inc

EXTERNDEF C ImportTable:SlewImports
PUBLIC Update, UpdateHeightAboveGround, ScaleSlewInput
