TARGET=ACONTAIN
IMAGE=ACONTAIN.DLL
SOURCE=..\..\src\modules\ACONTAIN
LINK_OPT=/opt:ref
LDFLAGS=/dll /entry:DllMain@12 /base:0x20600000
LIBS=acontain.res kernel32.lib user32.lib gdi32.lib msvcrt.lib
LIB_DEPS=acontain.res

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
    aircraft.obj \
    model_colors.obj \
    string_list.obj

!include ..\..\scripts\build\common.mak
!include ..\..\scripts\build\linker.mak

RES_DIR=$(SOURCE)\resources
acontain.res: $(RES_DIR)\acontain.rc $(BUILD)\ACONTAIN.mak
    rc /c65001 /fo$@ $(RES_DIR)\acontain.rc
