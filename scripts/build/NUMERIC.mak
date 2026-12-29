TARGET=NUMERIC
IMAGE=NUMERIC.DLL
SOURCE=..\..\src\modules\NUMERIC
LINK_OPT=/opt:ref
LDFLAGS=/dll /entry:DllMain@12 /base:0x20a20000
LIBS=numeric.res msvcrt.lib kernel32.lib
LIB_DEPS=numeric.res

# Objects follow the retail address order. Two of them are assembler.
OBJECTS= \
    linkage.obj \
    entry.obj \
    value_parser.obj \
    value_formatter.obj \
    coordinate_text.obj \
    print_text.obj \
    lifecycle.obj

!include ..\..\scripts\build\common.mak

RES_DIR=$(SOURCE)\resources
numeric.res: $(RES_DIR)\numeric.rc $(BUILD)\NUMERIC.mak
    rc /c65001 /fo$@ $(RES_DIR)\numeric.rc
