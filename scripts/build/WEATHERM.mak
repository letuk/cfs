TARGET=WEATHERM
IMAGE=WEATHERM.DLL
SOURCE=..\..\src\modules\WEATHERM
# DllMain calls the import library thunk for DisableThreadLibraryCalls.
MODULE_FLAGS=/D_KERNEL32_
LINK_OPT=/opt:ref
VCROOT=..\..\tools\vc5\DEVSTUDIO\VC
# LINK uses the CRT's qsort to order imports. Pin it for this linker only.
LINKER=linker\LINK.EXE
LINK_DEPS=$(LINKER) linker\MSVCRT.DLL linker\LINK.EXE.local
LDFLAGS=/dll /entry:DllMain@12 /base:0x20ac0000
LIBS=weatherm.res msvcrt.lib kernel32.lib
LIB_DEPS=weatherm.res
# Second link without the debug directory for byte comparisons.
MATCH_DIR=..\tests\$(TARGET)

OBJECTS= \
    linkage.obj \
    entry.obj \
    weather_engine.obj \
    weather_object.obj \
    weather_file.obj

!include ..\..\scripts\build\common.mak
!include ..\..\scripts\build\linker.mak

RES_DIR=$(SOURCE)\resources
weatherm.res: $(RES_DIR)\weatherm.rc $(BUILD)\WEATHERM.mak
    rc /c65001 /fo$@ $(RES_DIR)\weatherm.rc
