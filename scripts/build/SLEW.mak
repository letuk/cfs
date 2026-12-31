TARGET=SLEW
IMAGE=SLEW.DLL
SOURCE=..\..\src\modules\SLEW
# DllMain calls the import library thunk for DisableThreadLibraryCalls.
MODULE_FLAGS=/D_KERNEL32_
LINK_OPT=/opt:ref
VCROOT=..\..\tools\vc5\DEVSTUDIO\VC
# LINK uses the CRT's qsort to order imports. Pin it for this linker only.
LINKER=linker\LINK.EXE
LINK_DEPS=$(LINKER) linker\MSVCRT.DLL linker\LINK.EXE.local
LDFLAGS=/dll /entry:DllMain@12 /base:0x20a70000
LIBS=slew.res msvcrt.lib kernel32.lib
LIB_DEPS=slew.res
# Second link without the debug directory for byte comparisons.
MATCH_DIR=..\tests\$(TARGET)

OBJECTS= \
    entry.obj \
    slew_mode.obj \
    linkage.obj

!include ..\..\scripts\build\common.mak
!include ..\..\scripts\build\linker.mak

RES_DIR=$(SOURCE)\resources
slew.res: $(RES_DIR)\slew.rc $(BUILD)\SLEW.mak
    rc /c65001 /fo$@ $(RES_DIR)\slew.rc
