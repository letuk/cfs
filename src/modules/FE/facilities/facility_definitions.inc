; Records and constants of the VOR search, magnetic variation, exclusions, facilities,
; library objects, communication areas and textures.

; Texture codes and pixel runs.
CODE_BITS       EQU 9
CODE_COUNT      EQU 1 SHL CODE_BITS
CODE_END        EQU CODE_COUNT - 1
MAX_STRING      EQU 6
BUFFER_SIZE     EQU 256
LITERAL_COUNT   EQU 256
RUN_CONTROL     EQU 0
RUN_LITERAL     EQU 1
RUN_REPEAT      EQU 2
RUN_LENGTH_MASK EQU 7Fh

; Magnetic variation grid, followed by words in column order.
VariationHeader STRUCT
    columns DW ?
    rows DW ?
    priority DD ?
VariationHeader ENDS

SOUTH_POLE_BIAS EQU 989D56h
GRID_ROUND      EQU 8000h

; Three groups of object records, each with three size formats.
OBJECT_GROUP_SIZE EQU 3
EXCLUDE_GROUP1    EQU 01h
EXCLUDE_GROUP2    EQU 02h
EXCLUDE_GROUP3    EQU 04h

; The search state is shared by the facility, library and communication scans.
SEARCH_FILES      EQU 0
SEARCH_FACILITIES EQU 1
SEARCH_SECTION    EQU 2
SEARCH_DONE       EQU 99
FE_RETRY_READ     EQU 01h
BAND_HEADER_SIZE  EQU 1 + SIZEOF LatitudeBand
LATITUDE_SHIFT    EQU 9

; The size includes the header. The group offset is relative to the section.
FacilityHeader STRUCT
    recordType DB ?
    byteCount DW ?
FacilityHeader ENDS

FacilityGroupHeader STRUCT
    recordType DB ?
    byteCount DW ?
    facilities DD ?
FacilityGroupHeader ENDS

; NextFacilityGroup replaces the header with a file locator.
FacilityGroup STRUCT
    area DD ?
    file DD ?
    facilities DD ?
    data DB ?
FacilityGroup ENDS

FACILITY_LOOKAHEAD EQU 27

; GUID in the library directory and object header.
GUID STRUCT
    Data1 DD ?
    Data2 DW ?
    Data3 DW ?
    Data4 DB 8 DUP (?)
GUID ENDS

LibraryEntry STRUCT
    sectionOffset DD ?
    id GUID <>
LibraryEntry ENDS

LibraryObjectHeader STRUCT
    id GUID <>
    unknown10 DB ?
    dataOffset DD ?
    dataSize DD ?
    objectName DB 64 DUP (?)
LibraryObjectHeader ENDS

; Communication area. The size counts the bytes after the header.
ComArea STRUCT
    recordType DB ?
    north DW ?
    south DW ?
    east DW ?
    west DW ?
    byteCount DW ?
ComArea ENDS

COM_AREA_FIRST  EQU 4
COM_AREA_SECOND EQU 5
LONGITUDE_SHIFT EQU 16

; The ILS adds a glide slope to the basic VOR record.
VorRecord STRUCT
    recordType DB ?
    range DB ?
    frequency DW ?
    flags DB ?
    position DB 8 DUP (?)
    localizerDirection DW ?
    ident DB 5 DUP (?)
    stationName DB 24 DUP (?)
    glideSlope DB 10 DUP (?)
VorRecord ENDS

; Optional record following either form of station.
DmeRecord STRUCT
    recordType DB ?
    unknown01 DB 4 DUP (?)
    mark DW ?
    flags DW ?
    position DB 8 DUP (?)
DmeRecord ENDS

VOR_RECORD_SIZE EQU VorRecord.glideSlope
ILS_RECORD_SIZE EQU SIZEOF VorRecord
DME_RECORD_TYPE EQU 14h
DME_MARK        EQU 1234h
STATION_ILS     EQU 80h
MIN_ILS_SIGNAL  EQU 130
MIN_VOR_SIGNAL  EQU 140
MIN_RESULT_ILS_SIGNAL EQU 155
LOCALIZER_KEEP_FIRST EQU 1
FULL_CIRCLE     EQU 0FFF0h
QUARTER_CIRCLE  EQU FULL_CIRCLE / 4
VOR_SCAN_RADIUS EQU 313392
VOR_BASE_FREQ   EQU 800
VOR_FREQ_STEP   EQU 5
BCD_DIGITS      EQU 0F0Fh

; Nominal range classes in nautical miles.
TERMINAL_LIMIT    EQU 25
HIGH_MIN_RANGE    EQU 50
SLOPE_BITS        EQU 16

; Heights and distances in meters.
VOR_CEILING         EQU 25395
VOR_LOW_HEIGHT      EQU 152
HIGH_PEAK           EQU 333360
HIGH_FIRST_HEIGHT   EQU 4420
HIGH_BASE           EQU 92600
HIGH_SECOND_HEIGHT  EQU 9601
HIGH_INNER          EQU 185200
HIGH_MIDDLE         EQU 259280
TERMINAL_PEAK       EQU 83340
TERMINAL_HEIGHT     EQU 2896
TERMINAL_BASE       EQU 46230
TERMINAL_CEILING    EQU 16344
LOW_PEAK            EQU 120310
LOW_HEIGHT          EQU 3810
LOW_BASE            EQU 74080
LOW_CEILING         EQU 20824
GROUND_RANGE        EQU 5556
GROUND_HEIGHT       EQU 15
LOC_MAX_DISTANCE    EQU 76543
LOC_MAX_HEIGHT      EQU 3048
LOC_UPPER_BIAS      EQU 1371
LOC_WIDTH           EQU 2285
LOC_FAR_DISTANCE    EQU 23264
LOC_FAR_HEIGHT      EQU 305

; VOR slopes use 16 fractional bits. The ground ratio and ILS slope use 32.
HIGH_RISE           EQU 293B14h
HIGH_CLIMB          EQU 0E4BF8h
HIGH_FALL           EQU -0AA8EBh
TERMINAL_RISE       EQU 0D8134h
TERMINAL_FALL       EQU -309DFh
LOW_RISE            EQU 0CA921h
LOW_FALL            EQU -1833Fh
GROUND_RATIO        EQU 6BDBC0h
LOC_SLOPE           EQU 0D6A98A2h

; Station exclusion and signal calculation.
EXCLUDE_VOR      EQU 02h
ILS_SIGNAL       EQU 0
VOR_SIGNAL       EQU 1
ILS_RANGE_FACTOR EQU 225

; The DME result starts at the flags, seven bytes into the file record.
DmeData STRUCT
    flags DW ?
    position DB 8 DUP (?)
DmeData ENDS

.ERRNZ SIZEOF VariationHeader - 8
.ERRNZ SIZEOF FacilityHeader - 3
.ERRNZ SIZEOF FacilityGroupHeader - 7
.ERRNZ FacilityGroup.data - 12
.ERRNZ SIZEOF LibraryEntry - 20
.ERRNZ LibraryObjectHeader.objectName - 25
.ERRNZ SIZEOF LibraryObjectHeader - 89
.ERRNZ SIZEOF ComArea - 11
.ERRNZ VOR_RECORD_SIZE - 44
.ERRNZ ILS_RECORD_SIZE - 54
.ERRNZ SIZEOF DmeRecord - 17
.ERRNZ SIZEOF DmeData - 10
