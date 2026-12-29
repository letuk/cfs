# Common rules of the gauge modules.
LINK_OPT=/opt:ref
LDFLAGS=/dll /entry:DllMain@12 /base:$(BASE)
LIBS=$(TARGET).res msvcrt.lib kernel32.lib
LIB_DEPS=$(TARGET).res

!include ..\..\scripts\build\common.mak

RES_DIR=$(SOURCE)\resources
VERSION_DIR=..\..\src\gauges\common
# The bitmaps come from the local retail image and are not part of the sources.
RETAIL=..\..\original\Combat Flight Simulator\gauges\$(IMAGE)
$(TARGET).res: $(RES_DIR)\$(TARGET).rc $(RES_DIR)\resource.h $(VERSION_DIR)\version.rc "$(RETAIL)" \
        $(BUILD)\extract_resources.py $(BUILD)\gauges.mak $(BUILD)\$(TARGET).mak
    ..\..\.venv\Scripts\python.exe $(BUILD)\extract_resources.py "$(RETAIL)" resources --all-bitmaps
    rc /c65001 /i $(RES_DIR) /i $(VERSION_DIR) /i resources /fo$@ $(RES_DIR)\$(TARGET).rc
