# NUMERIC.DLL with the readable C++ version of the assembler. It serves as
# documentation and for behavior tests, see docs/modules/NUMERIC.md.
TARGET=NUMERIC_reference
IMAGE=NUMERIC.DLL
SOURCE=..\..\src\modules\NUMERIC
LINK_OPT=/opt:ref
LDFLAGS=/dll /entry:DllMain@12 /base:0x20a20000
LIBS=numeric.res msvcrt.lib kernel32.lib
LIB_DEPS=numeric.res

OBJECTS= \
    linkage.obj \
    entry.obj \
    parse_values.obj \
    format_values.obj \
    coordinate_text.obj \
    print_text.obj \
    lifecycle.obj

!include ..\..\scripts\build\common.mak

RES_DIR=$(SOURCE)\resources
numeric.res: $(RES_DIR)\numeric.rc $(BUILD)\$(TARGET).mak
    rc /c65001 /fo$@ $(RES_DIR)\numeric.rc
