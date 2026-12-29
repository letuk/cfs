TARGET=ADVDRV
IMAGE=ADVDRV.DLL
SOURCE=..\..\src\modules\ADVDRV
COMMON_UNITS=shared_state
COMMON_ORDER=..\..\scripts\build\ADVDRV.common
# Retail keeps EndProgram and StopOperator, which have the same code.
LINK_OPT=/opt:ref,noicf
LDFLAGS=/dll /entry:DllMain@12 /base:0x20610000
LIBS=advdrv.res kernel32.lib msvcrt.lib
LIB_DEPS=advdrv.res

VCROOT=..\..\tools\vc5\DEVSTUDIO\VC
# LINK uses the CRT's qsort to order imports. Pin it for this linker only.
LINKER=linker\LINK.EXE
LINK_DEPS=$(LINKER) linker\MSVCRT.DLL linker\LINK.EXE.local

# Second link without the debug directory for byte comparisons.
MATCH_DIR=..\tests\$(TARGET)

# Objects follow the retail address order.
OBJECTS= \
    linkage.obj \
    entry.obj \
    adventure.obj \
    program.obj \
    statements.obj \
    expressions.obj \
    variables.obj \
    variable_access.obj \
    keys.obj \
    coordinates.obj \
    console.obj \
    adventure_dialogs.obj \
    weather.obj \
    sound.obj \
    progress.obj \
    triggers.obj \
    wave_cache.obj \
    aircraft_operators.obj

!include ..\..\scripts\build\common.mak
!include ..\..\scripts\build\linker.mak

RES_DIR=$(SOURCE)\resources
advdrv.res: $(RES_DIR)\advdrv.rc $(BUILD)\ADVDRV.mak
    rc /c65001 /fo$@ $(RES_DIR)\advdrv.rc
