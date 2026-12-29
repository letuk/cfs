# UTIL.DLL with the readable C++ version of the assembler. It serves as
# documentation and for behavior tests, see docs/modules/UTIL.md.
TARGET=UTIL_reference
IMAGE=UTIL.DLL
SOURCE=..\..\src\modules\UTIL
MODULE_FLAGS=/D_KERNEL32_
LINK_OPT=/opt:ref
LDFLAGS=/dll /entry:DllMain@12 /base:0x20aa0000
LIBS=util.res msvcrt.lib kernel32.lib
LIB_DEPS=util.res

OBJECTS= \
    linkage.obj \
    entry.obj \
    variables.obj \
    checksum.obj \
    file_search.obj \
    dialog_transfers.obj \
    messages.obj \
    mrci.obj \
    compression.obj \
    positions.obj \
    fixed_point.obj

!include ..\..\scripts\build\common.mak

RES_DIR=$(SOURCE)\resources
util.res: $(RES_DIR)\util.rc $(BUILD)\$(TARGET).mak
    rc /c65001 /fo$@ $(RES_DIR)\util.rc
