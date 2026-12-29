TARGET=BF109E
IMAGE=BF109e.gau
SOURCE=..\..\src\gauges\BF109e.gau
LINK_OPT=/opt:ref
LDFLAGS=/dll /entry:DllMain@12 /base:0x20b00000
LIBS=bf109e.res msvcrt.lib kernel32.lib
LIB_DEPS=bf109e.res

# The import table follows the strings of the gauges, so it was a second object.
OBJECTS= \
    BF109E.obj \
    imports.obj

!include ..\..\scripts\build\common.mak

RES_DIR=$(SOURCE)\resources
# The bitmaps come from the local retail image and are not part of the sources.
RETAIL=..\..\original\Combat Flight Simulator\gauges\BF109e.gau
bf109e.res: $(RES_DIR)\bf109e.rc $(RES_DIR)\resource.h "$(RETAIL)" $(BUILD)\extract_resources.py $(BUILD)\BF109E.mak
    ..\..\.venv\Scripts\python.exe $(BUILD)\extract_resources.py "$(RETAIL)" resources --all-bitmaps
    rc /c65001 /i $(RES_DIR) /i resources /fo$@ $(RES_DIR)\bf109e.rc
