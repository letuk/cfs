TARGET=CHAIN
IMAGE=CHAIN.DLL
SOURCE=..\..\src\modules\CHAIN
MODULE_FLAGS=/GX
LINK_OPT=/opt:ref
LDFLAGS=/dll /entry:DllMain@12 /base:0x206d0000
LIBS=chain.res msvcrt.lib kernel32.lib
LIB_DEPS=chain.res

# Objects follow the retail address order.
OBJECTS= \
    linkage.obj \
    entry.obj \
    event_chain.obj \
    async_dispatcher.obj \
    async_calls.obj

!include ..\..\scripts\build\common.mak

RES_DIR=$(SOURCE)\resources
chain.res: $(RES_DIR)\chain.rc $(BUILD)\CHAIN.mak
    rc /c65001 /fo$@ $(RES_DIR)\chain.rc
