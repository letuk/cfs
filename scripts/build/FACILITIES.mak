TARGET=FACILITIES
IMAGE=FACILITIES.DLL
SOURCE=..\..\src\modules\FACILITIES
MODULE_FLAGS=/GX
LINK_OPT=/opt:ref
VCROOT=..\..\tools\vc5\DEVSTUDIO\VC
# LINK uses the CRT's qsort to order imports. Pin it for this linker only.
LINKER=linker\LINK.EXE
LINK_DEPS=$(LINKER) linker\MSVCRT.DLL linker\LINK.EXE.local
LDFLAGS=/dll /entry:DllMain@12 /base:0x20720000
LIBS=facilities.res kernel32.lib msvcrt.lib
LIB_DEPS=facilities.res
# Second link without the debug directory for byte comparisons.
MATCH_DIR=..\tests\$(TARGET)

# Objects follow the retail address order.
OBJECTS= \
    entry.obj \
    linkage.obj \
    facility_directory.obj \
    position_dialog.obj \
    airport_dialog.obj \
    database_builder.obj \
    facility_query.obj

!include ..\..\scripts\build\common.mak
!include ..\..\scripts\build\linker.mak

RES_DIR=$(SOURCE)\resources
facilities.res: $(RES_DIR)\facilities.rc $(BUILD)\FACILITIES.mak
    rc /c65001 /fo$@ $(RES_DIR)\facilities.rc
