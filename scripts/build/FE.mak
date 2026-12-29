TARGET=FE
IMAGE=FE.DLL
SOURCE=..\..\src\modules\FE
LINK_OPT=/opt:ref
LDFLAGS=/dll /entry:DllMain@12 /base:0x20730000
LIBS=fe.res msvcrt.lib kernel32.lib
LIB_DEPS=fe.res

# Objects follow the retail address order. Three of them are assembler.
OBJECTS= \
    linkage.obj \
    entry.obj \
    scenery_database.obj \
    booster_cache.obj \
    texture_strings.obj \
    library_dialog.obj \
    layer_dialog.obj \
    area_dialog.obj \
    area_search.obj \
    booster_dialog.obj \
    booster_edit_dialog.obj \
    area_edit_dialog.obj \
    world_file.obj \
    name_index.obj \
    facility_query.obj \
    texture_file.obj

!include ..\..\scripts\build\common.mak

RES_DIR=$(SOURCE)\resources
fe.res: $(RES_DIR)\fe.rc $(BUILD)\FE.mak
    rc /c65001 /fo$@ $(RES_DIR)\fe.rc
