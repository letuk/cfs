; Structures of the scenery database. The layouts agree with database/database.h,
; database/surface.h, boosters/boosters.h and include/fs6/global.h. All are packed.

SIF48 STRUCT
    pad DW ?
    f DW ? ; +2
    i DD ? ; +4
SIF48 ENDS

ANGL48 STRUCT
    pad DW ?
    lo DW ? ; +2
    hi DD ? ; +4
ANGL48 ENDS

LATLONALT STRUCT
    lat SIF48 <>
    lon ANGL48 <> ; +8
    alt SIF48 <> ; +10h
LATLONALT ENDS

LATLONALTTPO STRUCT
    time DD ?
    lla LATLONALT <> ; +4
    pitch DD ? ; +1Ch
    bank DD ? ; +20h
    heading DD ? ; +24h
LATLONALTTPO ENDS

BOUNDBOX STRUCT
    N DD ?
    S DD ? ; +4
    E DD ? ; +8
    W DD ? ; +0Ch
BOUNDBOX ENDS

MapPoint STRUCT
    latitude DD ?
    longitude DD ? ; +4
MapPoint ENDS

; Shared state of the simulator. Only the members in use are named.
GLOBAL STRUCT
    unknown0 DB 872 DUP (?)
    loc_conflict DD ? ; +872
    loc_select DW ? ; +876
    unknown878 DB 90 DUP (?)
    fe_mode DW ? ; +968
    unknown970 DW ?
    far_scan_bound BOUNDBOX <> ; +972
    near_scan_bound BOUNDBOX <> ; +988
    unknown1004 DB 16 DUP (?)
    border_seed BOUNDBOX <> ; +1020
    world_set_id DW 16 DUP (?) ; +1036
    database_reinterrogate DW ? ; +1068
    world_file DB 260 DUP (?) ; +1070
    unknown1330 DB 42 DUP (?)
    plane0time LATLONALTTPO <> ; +1372
    unknown1412 DB 1840 DUP (?)
    image_quality DW ? ; +3252
    unknown3254 DB 1542 DUP (?)
    g2d_flags DD ? ; +4796
GLOBAL ENDS
.ERRNZ GLOBAL.fe_mode - 968
.ERRNZ GLOBAL.border_seed - 1020
.ERRNZ GLOBAL.world_file - 1070
.ERRNZ GLOBAL.plane0time - 1372
.ERRNZ GLOBAL.image_quality - 3252
.ERRNZ GLOBAL.g2d_flags - 4796

; Import table of the module, filled by the loader. See module/imports.h.
ImportLink STRUCT
    module DD ?
    link DD ? ; +4
ImportLink ENDS

ImportState STRUCT
    module DD ?
    state DD ? ; +4, GLOBAL
ImportState ENDS

FeImports STRUCT
    api ImportLink <>
    global ImportState <> ; +8
    boosters ImportLink <> ; +10h
    events ImportLink <> ; +18h
    facilityData ImportLink <> ; +20h
    graphics3d ImportLink <> ; +28h
    numeric ImportLink <> ; +30h
    utilities ImportLink <> ; +38h
FeImports ENDS

; One scenery file.
SceneryFile STRUCT
    fileName DB 256 DUP (?)
    bounds BOUNDBOX <> ; +100h
    vorSection DD ? ; +110h
    firstVorFrequency DW ? ; +114h
    lastVorFrequency DW ? ; +116h
    seedSections DD 8 DUP (?) ; +118h
    objectSection DD ? ; +138h
    librarySection DD ? ; +13Ch
    facilitySection DD ? ; +140h
    unknown144 DD ?
    comStationSection DD ? ; +148h
    ndbSection DD ? ; +14Ch
    comSection DD ? ; +150h
    firstLibraryId DQ ? ; +154h
    lastLibraryId DQ ? ; +15Ch
    recordSection DD ? ; +164h
    unknown168 DD ?
    variationSection DD ? ; +16Ch
    exclusionSection DD ? ; +170h
    id DB 16 DUP (?) ; +174h
    unknown184 DD 3 DUP (?)
    nameIndex DD ? ; +190h
    unknown194 DD 2 DUP (?)
    exclusionFlags DW ? ; +19Ch
    exclusionBounds BOUNDBOX <> ; +19Eh
SceneryFile ENDS
.ERRNZ SceneryFile.objectSection - 138h
.ERRNZ SIZEOF SceneryFile - 1AEh

; One active area of the world file.
SceneryArea STRUCT
    files DD ?
    filesSize DD ? ; +4, bytes
    fileCount DD ? ; +8
    path DD ? ; +0Ch
SceneryArea ENDS

; Object removed from other scenery files.
ObjectExclusion STRUCT
    recordType DB ?
    position MapPoint <> ; +1
    flags DB ? ; +9
    ids DB 3 DUP (?) ; +0Ah
ObjectExclusion ENDS

; Record of a scenery file section. The first byte is its type.
LatitudeBand STRUCT
    south DW ?
    north DW ? ; +2
    sectionOffset DD ? ; +4
LatitudeBand ENDS

SceneryRecord STRUCT
    recordType DB ?
    UNION
        payload DB 199 DUP (?)
        redirect DD ?
        latitudeBand LatitudeBand <>
    ENDS
SceneryRecord ENDS

StationOffset STRUCT
    distance DD ?
    height DD ? ; +4
StationOffset ENDS

; Position without the padding of LATLONALT.
StationPosition STRUCT
    latitudeFraction DW ?
    latitude DD ? ; +2
    longitudeFraction DW ? ; +6
    longitude DD ? ; +8
    altitudeFraction DW ? ; +0Ch
    altitude DD ? ; +0Eh
    range DW ? ; +12h
StationPosition ENDS

NdbResult STRUCT
    position DB 18 DUP (?)
    signal DW ? ; +12h
    identification DB 29 DUP (?) ; +14h
NdbResult ENDS

VorResult STRUCT
    position DB 18 DUP (?)
    signal DW ? ; +12h
    frequency DW ? ; +14h
    flags DB ? ; +16h
    range DW ? ; +17h
    localizerDirection DW ? ; +19h
    ident DB 5 DUP (?)
    stationName DB 24 DUP (?) ; +20h
    glideSlope DB 10 DUP (?) ; +38h
    dmeFlags DW ? ; +42h
    dmePosition DB 8 DUP (?) ; +44h
VorResult ENDS
.ERRNZ SIZEOF VorResult - 4Ch

; Head of the world file.
WorldTables STRUCT
    unknown00 DW 4 DUP (?)
    worldSetOffset DW ? ; +8
    areaOffset DW ? ; +0Ah
    boosterOffset DW ? ; +0Ch
    unknown0e DW 8 DUP (?)
WorldTables ENDS

FINDDATA STRUCT
    filename DB 260 DUP (?)
    filetype DD ? ; +104h
    filesize DD ?
    file_writable DD ?
FINDDATA ENDS

; Ground texture seed and grid cell.
SurfaceSeed STRUCT
    texture DW ?
    kind DB ? ; +2
    flags DB ? ; +3
    elevation DW ? ; +4
    elevationHigh DB ? ; +6
SurfaceSeed ENDS

GridCell STRUCT
    seed SurfaceSeed <>
    level DB ? ; +7
GridCell ENDS

; Entry of the booster list.
BoosterEntry STRUCT
    bounds BOUNDBOX <>
    started DW ? ; +10h
    cachePath DB 260 DUP (?) ; +12h
    sourcePath DB 260 DUP (?) ; +116h
    flushPolicy DB ? ; +21Ah
    active DB ? ; +21Bh
    cacheSize DW ? ; +21Ch
    disabled DB ? ; +21Eh
    failed DB ? ; +21Fh
BoosterEntry ENDS
.ERRNZ SIZEOF BoosterEntry - 220h

; String of the texture decompression.
TextureString STRUCT
    stringLength DB ?
    bytes DB 7 DUP (?)
TextureString ENDS

; Constants that several subsystems use.
OBJECT_GROUP1        EQU 4
OBJECT_GROUP2        EQU 7
OBJECT_GROUP3        EQU 10
POSITION_BEGINNING   EQU 0
SCAN_BEGIN           EQU 0
SCAN_LIMIT           EQU 15
SCAN_WITHOUT_GROUND  EQU 08h
SEARCH_RECORDS       EQU 3
SURFACE_EMITTED      EQU 80h
