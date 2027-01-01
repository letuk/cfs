; Shared declarations for the WEATHERM assembler object.
.486
.MODEL FLAT, STDCALL
OPTION CASEMAP:NONE

INCLUDE fs6\module_calls.inc
INCLUDE module\services.inc

EXTERNDEF C ImportTable:WeatherImports
HandleNotification PROTO :DWORD, :DWORD

CHAIN_1_HZ EQU 3
CHAIN_NOTIFICATION EQU 14h
NOTIFY_FLIGHT_LOAD EQU 25h
NOTIFY_FLIGHT_SAVE EQU 26h
