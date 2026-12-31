TARGET=REALITY_reference
IMAGE=REALITY.DLL
SOURCE=..\..\src\modules\REALITY
# DllMain calls the import library thunk for DisableThreadLibraryCalls.
MODULE_FLAGS=/D_KERNEL32_
LINK_OPT=/opt:ref
VCROOT=..\..\tools\vc5\DEVSTUDIO\VC
# LINK uses the CRT's qsort to order imports. Pin it for this linker only.
LINKER=linker\LINK.EXE
LINK_DEPS=$(LINKER) linker\MSVCRT.DLL linker\LINK.EXE.local
LDFLAGS=/dll /entry:DllMain@12 /base:0x20a60000
LIBS=reality.res kernel32.lib msvcrt.lib
LIB_DEPS=reality.res

OBJECTS= \
    entry.obj \
    crash_sequence_reference.obj \
    linkage.obj \
    crash_cracks_reference.obj \
    crash_dialog.obj

!include ..\..\scripts\build\common.mak
!include ..\..\scripts\build\linker.mak

RES_DIR=$(SOURCE)\resources
reality.res: $(RES_DIR)\reality.rc $(BUILD)\REALITY_reference.mak
    rc /c65001 /fo$@ $(RES_DIR)\reality.rc
