; Shared declarations for the LANDME object.
.486
.MODEL FLAT, STDCALL
OPTION CASEMAP:NONE

INCLUDE fs6\module_calls.inc
INCLUDE module\services.inc

EXTERNDEF C ImportTable:LandMeImports
PUBLIC ModuleInit, ModuleDeinit, Update
CHAIN_1_HZ EQU 3
LANDME_MODE EQU 100h
BAM_QUARTER EQU 4000h
BAM_HALF EQU 8000h
GROUND_FRACTION_BITS EQU 8
