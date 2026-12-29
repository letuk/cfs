; Common head of the assembler sources of NUMERIC.DLL.

.486
.MODEL FLAT, STDCALL
OPTION CASEMAP:NONE

INCLUDE fs6\module_calls.inc
INCLUDE module\services.inc

; C sources of the module
EXTERNDEF C ImportTable:NumericImports
EXTERNDEF C g_decimalPoint:BYTE
EXTERNDEF C g_fractionalMinutes:DWORD
EXTERNDEF C g_northLetter:BYTE
EXTERNDEF C g_southLetter:BYTE
EXTERNDEF C g_eastLetter:BYTE
EXTERNDEF C g_westLetter:BYTE
FormatLatitudeMinutes PROTO :DWORD, :DWORD
FormatLongitudeMinutes PROTO :DWORD, :DWORD
