TARGET=LANDME
IMAGE=LANDME.DLL
SOURCE=..\..\src\modules\LANDME
# DllMain calls the import library thunk for DisableThreadLibraryCalls.
MODULE_FLAGS=/D_KERNEL32_
LINK_OPT=/opt:ref
VCROOT=..\..\tools\vc5\DEVSTUDIO\VC
# LINK uses the CRT's qsort to order imports. Pin it for this linker only.
LINKER=linker\LINK.EXE
LINK_DEPS=$(LINKER) linker\MSVCRT.DLL linker\LINK.EXE.local
LDFLAGS=/dll /entry:DllMain@12 /base:0x20920000
LIBS=landme.res msvcrt.lib kernel32.lib
LIB_DEPS=landme.res
# Second link without the debug directory for byte comparisons.
MATCH_DIR=..\tests\$(TARGET)

OBJECTS= \
    entry.obj \
    landing_autopilot.obj \
    linkage.obj

!include ..\..\scripts\build\common.mak
!include ..\..\scripts\build\linker.mak

RES_DIR=$(SOURCE)\resources
landme.res: $(RES_DIR)\landme.rc $(BUILD)\LANDME.mak
    rc /c65001 /fo$@ $(RES_DIR)\landme.rc
