TARGET=SYM_MAPPER
IMAGE=SYM_MAPPER.DLL
SOURCE=..\..\src\modules\SYM_MAPPER
LINK_OPT=/opt:ref
VCROOT=..\..\tools\vc5\DEVSTUDIO\VC
# LINK uses the CRT's qsort to order imports. Pin it for this linker only.
LINKER=linker\LINK.EXE
LINK_DEPS=$(LINKER) linker\MSVCRT.DLL linker\LINK.EXE.local
LDFLAGS=/dll /entry:DllMain@12 /base:0x20a90000
LIBS=kernel32.lib msvcrt.lib
# Second link without the debug directory for byte comparisons.
MATCH_DIR=..\tests\$(TARGET)

# Objects follow the retail address order. One of them is assembler.
OBJECTS= \
    entry.obj \
    linkage.obj \
    symbolic_map.obj \
    map_view.obj \
    map_facilities.obj

!include ..\..\scripts\build\common.mak
!include ..\..\scripts\build\linker.mak
