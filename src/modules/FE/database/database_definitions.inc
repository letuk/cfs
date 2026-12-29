; Records and constants of the world and scenery files, the scan, the station searches
; and the boosters.

CHAIN_1_HZ              EQU 3
SWITCH_FOUND_WITH_DATA  EQU 2
IDS_SCENERY_DIRECTORY   EQU 9003h
IDS_TEXTURE_DIRECTORY   EQU 9006h
TEXTURE_DIRECTORY_SIZE  EQU 256

RECORD_END              EQU 0
RECORD_REDIRECT         EQU 20
BAND_RECORD_SIZE        EQU 1 + SIZEOF LatitudeBand

TYPE_NONE               EQU 0
TYPE_BGL                EQU 1
OPEN_READ               EQU 0
AREA_RECORD             EQU 1
APP_DIR_PREFIX          EQU 3D5Ch       ; first two bytes of the path prefix
AREA_CAPACITY_STEP      EQU 10
AREA_GROWTH             EQU AREA_CAPACITY_STEP * SIZEOF SceneryArea
UPDATE_AREAS            EQU 01h
UPDATE_BOOSTERS         EQU 10h
UPDATE_FILES            EQU 20h
UPDATE_WORLD            EQU UPDATE_AREAS OR UPDATE_FILES
UPDATE_EVERYTHING       EQU 32h        ; bit 02h has no known use here

; BGL header, read over the scenery record buffer.
SceneryHeader STRUCT
    worldSet DW ?
    sections DB 116 DUP (?)
    indexMark DD ?
    unknown7a DB 6 DUP (?)
    index DB 40 DUP (?)
SceneryHeader ENDS
.ERRNZ SIZEOF SceneryHeader - 0A8h

FILES_ADDED              EQU 5
FILE_GROWTH              EQU FILES_ADDED * SIZEOF SceneryFile
INDEX_MARK               EQU 87654321h
FIRST_OPTIONAL_WORLD_SET EQU 1000
LAST_OPTIONAL_WORLD_SET  EQU 1999
EXCLUSION_AREA           EQU 3
EXCLUSION_OBJECT         EQU 4
EXCLUSION_AREA_SIZE      EQU SIZEOF BOUNDBOX + SIZEOF WORD
EXCLUSIONS_ADDED         EQU 16
EXCLUSION_GROWTH         EQU EXCLUSIONS_ADDED * SIZEOF ObjectExclusion

HEADER_SECTIONS_SIZE     EQU SceneryHeader.indexMark - SceneryHeader.sections
HEADER_INDEX_SIZE        EQU SIZEOF SceneryHeader - SceneryHeader.index

BAND_SHIFT              EQU 9
SCAN_KEEP_OBJECT        EQU 01h
SCAN_WITHOUT_OBJECTS    EQU 04h
SCAN_OBJECT_BANDS       EQU 2
SCAN_OBJECTS            EQU 3
SCAN_BORDER             EQU 4
SCAN_SURFACE            EQU 5
SCAN_RELEASE            EQU 6
SCAN_SEED_FILE          EQU 7
SCAN_SEED_LEVEL         EQU 8
SCAN_SEEDS              EQU 9
SCAN_END                EQU 99
FIRST_SEED_LEVEL        EQU 8
LAST_SEED_LEVEL         EQU 15
SURFACE_COMMAND_SIZE    EQU 68
OBJECT_HEADER_SIZE      EQU 14
OBJECT_EXCLUSION_FLAG   EQU 01h

SEED_LEVEL_COUNT        EQU LAST_SEED_LEVEL - FIRST_SEED_LEVEL + 1
LAST_SEED_SECTION       EQU SceneryFile.seedSections + (SEED_LEVEL_COUNT - 1) * SIZEOF DWORD

SEARCH_BEGIN            EQU 0
SEARCH_BANDS            EQU 2
SEARCH_END              EQU 99
STATION_SEARCH_RADIUS   EQU 313392      ; meters
MIN_STATION_SIGNAL      EQU 11Ah
NDB_EXCLUSION_FLAG      EQU 04h
COM_EXCLUSION_FLAG      EQU 08h
NDB_IDENT_SIZE          EQU 29

NdbRecord STRUCT
    recordType DB ?
    frequency DW ?
    extension DB ?
    position DB 8 DUP (?)
    range DB ?
    identification DB NDB_IDENT_SIZE DUP (?)
NdbRecord ENDS

COM_RESULT_OFFSET       EQU 57h         ; relative to the record payload

ComHeader STRUCT
    recordType DB ?
    frequency DW ?
    latitude DB 3 DUP (?)
    longitude DB 3 DUP (?)
    range DB ?
    recordSize DW ?
ComHeader ENDS

FIRST_BOUNDED_RECORD    EQU 100

DynamicPoint STRUCT
    latitudeLow DW ?
    latitudeHigh DB ?
    longitude DB 3 DUP (?)
DynamicPoint ENDS

DynamicHeader STRUCT
    recordType DB ?
    recordSize DB ?
    UNION
        point DynamicPoint <>
        bounds DB 12 DUP (?)
    ENDS
DynamicHeader ENDS

BOOSTERS_ADDED          EQU 5
BOOSTER_GROWTH          EQU BOOSTERS_ADDED * SIZEOF BoosterEntry
BOOSTER_RECORD          EQU 1
BSTINFO_TITLE_OFFSET    EQU SIZEOF BOUNDBOX
SHORT_PATH_LENGTH       EQU 35
SOURCE_PROMPT           EQU 12h
MESSAGE_RETRY           EQU 10h
IDS_MISSING_SOURCE      EQU 0F424h
IDS_MISSING_CACHE       EQU 0F427h

EXCLUSION_BATCH_SHIFT   EQU 4
.ERRNZ EXCLUSIONS_ADDED - (1 SHL EXCLUSION_BATCH_SHIFT)

; EBX already includes the offset of SceneryFile.seedSections.
SeedSection STRUCT
    sectionOffset DD ?
SeedSection ENDS
