TARGET=WINMSG
IMAGE=WINMSG.DLL
SOURCE=..\..\src\modules\WINMSG
LINK_OPT=/opt:ref
LDFLAGS=/dll /entry:DllMain@12 /base:0x20ae0000
LIBS=winmsg.res msvcrt.lib kernel32.lib
LIB_DEPS=winmsg.res

# Objects follow the retail address order.
OBJECTS= \
    linkage.obj \
    entry.obj \
    list.obj \
    messages.obj

!include ..\..\scripts\build\common.mak

RES_DIR=$(SOURCE)\resources
winmsg.res: $(RES_DIR)\winmsg.rc $(BUILD)\WINMSG.mak
    rc /c65001 /fo$@ $(RES_DIR)\winmsg.rc
