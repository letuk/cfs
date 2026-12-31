# C reference for the map view, linked separately from the MASM object.
TARGET=SYM_MAPPER_reference
IMAGE=SYM_MAPPER.DLL
SOURCE=..\..\src\modules\SYM_MAPPER
LINK_OPT=/opt:ref
VCROOT=..\..\tools\vc5\DEVSTUDIO\VC
# LINK uses the CRT's qsort to order imports. Pin it for this linker only.
LINKER=linker\LINK.EXE
LINK_DEPS=$(LINKER) linker\MSVCRT.DLL linker\LINK.EXE.local
LDFLAGS=/dll /entry:DllMain@12 /base:0x20a90000
LIBS=kernel32.lib msvcrt.lib

# Substitute the readable C version at the same position in the object list.
OBJECTS= \
    entry.obj \
    linkage.obj \
    symbolic_map.obj \
    map_view_reference.obj \
    map_facilities.obj

!include ..\..\scripts\build\common.mak
!include ..\..\scripts\build\linker.mak


