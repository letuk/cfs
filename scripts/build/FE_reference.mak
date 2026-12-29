# FE.DLL with the readable C++ version of the assembler functions. It serves as
# documentation and for behavior tests, see docs/modules/FE.md.
TARGET=FE_reference
IMAGE=FE.DLL
SOURCE=..\..\src\modules\FE
LINK_OPT=/opt:ref
# StopBoosters is unreferenced assembler in retail and has to be requested.
LDFLAGS=/dll /entry:DllMain@12 /base:0x20730000 /include:?StopBoosters@@YGXXZ
LIBS=fe.res msvcrt.lib kernel32.lib
LIB_DEPS=fe.res

# Objects follow the retail address order of the subsystems.
OBJECTS= \
    linkage.obj \
    entry.obj \
    lifecycle.obj \
    world_areas.obj \
    surface_grid.obj \
    scenery_records.obj \
    surface_seeds.obj \
    surface_blocks.obj \
    bounds.obj \
    distances.obj \
    grid_cells.obj \
    scenery_files.obj \
    scenery_scan.obj \
    ndb_search.obj \
    com_search.obj \
    record_search.obj \
    vor_search.obj \
    magnetic_variation.obj \
    exclusions.obj \
    database_update.obj \
    facility_groups.obj \
    library_objects.obj \
    com_areas.obj \
    boosters.obj \
    texture_decompression.obj \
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
    texture_file.obj \
    database_state.obj

!include ..\..\scripts\build\common.mak

RES_DIR=$(SOURCE)\resources
fe.res: $(RES_DIR)\fe.rc $(BUILD)\$(TARGET).mak
    rc /c65001 /fo$@ $(RES_DIR)\fe.rc
