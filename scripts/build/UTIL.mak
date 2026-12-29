TARGET=UTIL
IMAGE=UTIL.DLL
SOURCE=..\..\src\modules\UTIL
MODULE_FLAGS=/D_KERNEL32_
LINK_OPT=/opt:ref
LDFLAGS=/dll /entry:DllMain@12 /base:0x20aa0000
LIBS=util.res msvcrt.lib kernel32.lib
LIB_DEPS=util.res

# Objects follow the retail address order. Four of them are assembler.
OBJECTS= \
    linkage.obj \
    entry.obj \
    variables.obj \
    checksum.obj \
    file_search.obj \
    read_fields.obj \
    write_fields.obj \
    transfer_fields.obj \
    messages.obj \
    mrci.obj \
    compression.obj \
    positions.obj \
    fixedpoint.obj

!include ..\..\scripts\build\common.mak

RES_DIR=$(SOURCE)\resources
util.res: $(RES_DIR)\util.rc $(BUILD)\UTIL.mak
    rc /c65001 /fo$@ $(RES_DIR)\util.rc
