; Common head of the assembler sources of FE.DLL.

.486
.MODEL FLAT, STDCALL
OPTION CASEMAP:NONE

INCLUDE module\macros.inc
INCLUDE database\structures.inc
INCLUDE database\surface_definitions.inc
INCLUDE database\database_definitions.inc
INCLUDE facilities\facility_definitions.inc
INCLUDE module\services.inc

InitializeCriticalSection PROTO :DWORD
DeleteCriticalSection PROTO :DWORD
EnterCriticalSection PROTO :DWORD
LeaveCriticalSection PROTO :DWORD

; C sources of the module
EXTERNDEF C ImportTable:FeImports
InitializeLibrary PROTO
ReleaseLibrary PROTO

; scenery_database.asm
EXTERNDEF g_databaseLock:BYTE
BoundsContain PROTO :DWORD, :DWORD
FindAreaByPath PROTO :DWORD
ReadWorldByte PROTO
SeekWorldFile PROTO :DWORD

; booster_cache.asm
EXTERNDEF g_boosters:DWORD
HandleBoosterTimer PROTO :DWORD, :DWORD
LoadBoosters PROTO :DWORD
ReloadBoosters PROTO :DWORD

; Variables of the C sources
EXTERNDEF g_indexedFileCount:DWORD
EXTERNDEF g_textureDirectory:BYTE
