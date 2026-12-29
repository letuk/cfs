TARGET=BOOSTER
IMAGE=BOOSTER.DLL
SOURCE=..\..\src\modules\BOOSTER
MODULE_FLAGS=/GX
LINK_OPT=/opt:ref
LDFLAGS=/dll /entry:DllMain@12 /base:0x206c0000
LIBS=booster.res msvcrt.lib kernel32.lib user32.lib
LIB_DEPS=booster.res

# Objects follow the retail address order.
OBJECTS= \
    linkage.obj \
    entry.obj \
    booster.obj

!include ..\..\scripts\build\common.mak

RES_DIR=$(SOURCE)\resources
booster.res: $(RES_DIR)\booster.rc $(BUILD)\BOOSTER.mak
    rc /c65001 /fo$@ $(RES_DIR)\booster.rc
