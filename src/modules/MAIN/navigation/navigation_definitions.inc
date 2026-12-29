; Constants, structures and macros of the navigation radios.

; Angles in BAM16, fixed-point lengths in meters unless stated otherwise.
BAM_HALF_TURN           EQU 8000h
BAM_BITS                EQU 16
Q16_BITS                EQU 16
BYTE_BITS               EQU 8
WORD_BITS               EQU 16
GROUND_ALTITUDE         EQU -9999

CHAIN_COM_STATION       EQU 30
COM_STATION_FOUND       EQU 4
SEARCH_EVERY_OTHER_TICK EQU 1
MARKER_RELOAD           EQU 6 - 1
REQUEST_SEARCH          EQU 02h
; The search also clears bit 0 and, for ADF, bit 7. Their purposes are unknown.
VOR_SEARCH_FLAGS        EQU 03h
ADF_KEEP_FLAGS          EQU 7Ch
ADF_NEEDLE_INHIBIT      EQU 40h
BCD_DIGIT_MASK          EQU 0Fh
BCD_DIGIT_BITS          EQU 4

COURSE_BACK_COURSE      EQU 01h
COURSE_LOCALIZER        EQU 02h
COURSE_FROM             EQU 04h
COURSE_STATION_ACTIVE   EQU 80h
TO_FROM_OFF             EQU 0
TO_FROM_TO              EQU 1
TO_FROM_FROM            EQU 2
NAV1_RECEIVER           EQU 1
NAV2_RECEIVER           EQU 2
LAND_ME_ACTIVE          EQU 1

SOUND_OUTER_MARKER      EQU 14
SOUND_MIDDLE_MARKER     EQU 15
SOUND_INNER_MARKER      EQU 16
SOUND_MARKERS_OFF       EQU 17
SOUND_STATION_IDENT     EQU 22
IDENT_NAV1              EQU 0
IDENT_NAV2              EQU 1
IDENT_DME1              EQU 2
IDENT_DME2              EQU 3
IDENT_ADF               EQU 4

MARKER_NONE             EQU 0
MARKER_INNER            EQU 4
MARKER_MIDDLE           EQU 5
MARKER_OUTER            EQU 6
MAX_MARKERS             EQU 25
MARKER_SEARCH_METERS    EQU 7500
ZONE_SEARCH_METERS      EQU 5
SCENERY_TIME_ZONE       EQU 100
NEXT_RECORD             EQU 1
HALF_HOURS_PER_DAY      EQU 48
BAM_PER_HALF_HOUR       EQU (1 SHL BAM_BITS) / HALF_HOURS_PER_DAY
; Longitude bins 23 through 47 are counted back from a full turn.
ZONE_WRAP_BIN           EQU 23

FIELD_BYTE              EQU 0
FIELD_WORD              EQU 1
FIELD_WORD_TARGET       EQU 2
FIELD_FIXED48           EQU 3
FIELD_FIXED48_TARGET    EQU 6
ZONE_BOUNDS_BYTES       EQU 12
STATION_BUFFER_SIZE     EQU 400
ADF_BUFFER_SIZE         EQU 100

StationIdent STRUCT 4
    channel             DD ?
    signalStrength      DW 0
    ident               DD ?
StationIdent ENDS

SearchArea STRUCT
    latitude            DD 0
    longitude           DD 0
    altitude            DD 0
    horizontalRange     DD ?
    verticalRange       DD ?
    update              DD ?
SearchArea ENDS

MarkerBeacon STRUCT
    beaconType          DD MARKER_NONE
    position            LATLONALT <>
    direction           DD 0
MarkerBeacon ENDS

MarkerRecord STRUCT
    beaconType          DB ?
    recordSize          DB ?
    position            PackedPosition <>
    direction           DB ?
MarkerRecord ENDS

TimeZoneRecord STRUCT
    recordType          DB ?
    recordSize          DB ?
    bounds              DB ZONE_BOUNDS_BYTES DUP (?)
    utcOffset           DW ?
    level               DB ?
    daylightRule        DB ?
TimeZoneRecord ENDS

DaylightRule STRUCT
    firstDay            DW ?
    endDay              DW ?
    minutes             DW ?
DaylightRule ENDS

FieldTransfer STRUCT
    fieldCount          DD ?
    sourceType          DD ?
    targetType          DD ?
    target              DD ?
FieldTransfer ENDS

StationOffset STRUCT
    east                DD ?
    up                  DD ?
    north               DD ?
StationOffset ENDS

SpeedDigits STRUCT
    hundreds            DB ?
    tens                DB ?
    ones                DB ?
SpeedDigits ENDS

DistanceDigits STRUCT
    tens                DB ?
    ones                DB ?
    point               DB ?
    tenths              DB ?
DistanceDigits ENDS

; Check a single search box against the current position.
CheckArea MACRO area
    push    OFFSET area
    call    CheckSearchArea
ENDM

; Pack the thousands and tenths of a kHz from CX into CL for FE.DLL.
PackAdfExtension MACRO
    shl     ch, BCD_DIGIT_BITS
    and     cl, BCD_DIGIT_MASK
    or      cl, ch
ENDM

; FE.DLL starts with zero and continues with one. Only the low word is passed.
ReadSceneryRecord MACRO cursor, record, recordBytes
    ALIGN_STACK
    push    OFFSET recordBytes
    push    OFFSET record
    PushWordSlot cursor
    CALL_LINK facilities, FacilityLinkage, nextSceneryRecord
    RESTORE_STACK
ENDM

; Notify SOUND.DLL of a station's Morse identification.
PlayIdent MACRO channel
    CALL_MODULE sound, SoundLinkage, control, \
                SOUND_STATION_IDENT, OFFSET g_stationIdents[channel * SIZEOF StationIdent]
ENDM

DME_SEPARATE_POSITION   EQU 01h
MAX_SLOPE_Q17           EQU 7FFFh

SquaredDistance STRUCT
    lowPart             DD ?
    highPart            DD ?
SquaredDistance ENDS

; Service volume breakpoints. Heights and minimum distances are in meters.
SHORT_RANGE_MILES       EQU 25
HIGH_RANGE_MILES        EQU 50
LOW_HEIGHT              EQU 244
FAR_REFERENCE_HEIGHT    EQU 152
SHORT_BAND_HEIGHT       EQU 2896
MEDIUM_BAND_HEIGHT      EQU 3810
HIGH_BAND_HEIGHT        EQU 4420
HIGH_CEILING            EQU 9601
LOW_MIN_RANGE           EQU 5556
SHORT_MIN_RANGE         EQU 46300
MEDIUM_MIN_RANGE        EQU 74080
HIGH_MIN_RANGE          EQU 83340
HIGH_UPPER_MIN_RANGE    EQU 185200
NOISE_BIAS_BITS         EQU 4

; Pass both range lines in near-to-far order. The slopes are signed Q16.
TestVolume MACRO nearH, nearRate, nearMeters, farH, farRate, farMeters
    lea     eax, received
    push    eax
    push    height
    push    distance
    push    farMeters
    push    farRate
    push    farH
    push    nearMeters
    push    nearRate
    push    nearH
    call    TestReception
ENDM

; Q16 range slopes and base distances in meters.
HIGH_LOWER_NEAR_SLOPE       EQU 2615940
HIGH_LOWER_FAR_SLOPE        EQU 2702100
HIGH_LOWER_FAR_BASE         EQU 92600
HIGH_MIDDLE_NEAR_SLOPE      EQU 468476
HIGH_MIDDLE_NEAR_BASE       EQU 250020
HIGH_MIDDLE_FAR_SLOPE       EQU 936952
HIGH_MIDDLE_FAR_BASE        EQU 259280
HIGH_UPPER_NEAR_SLOPE       EQU -419672
HIGH_UPPER_NEAR_BASE        EQU 287060
HIGH_UPPER_FAR_SLOPE        EQU -698603
HIGH_UPPER_FAR_BASE         EQU 333360
MEDIUM_LOWER_NEAR_SLOPE     EQU 457706
MEDIUM_LOWER_FAR_SLOPE      EQU 829729
MEDIUM_UPPER_NEAR_SLOPE     EQU -99135
MEDIUM_UPPER_NEAR_BASE      EQU 101877
MEDIUM_UPPER_FAR_SLOPE      EQU -99135
MEDIUM_UPPER_FAR_BASE       EQU 120310
SHORT_LOWER_NEAR_SLOPE      EQU 663783
SHORT_LOWER_FAR_SLOPE       EQU 885044
SHORT_UPPER_NEAR_SLOPE      EQU -199135
SHORT_UPPER_FAR_SLOPE       EQU -99135
LOW_NEAR_SLOPE              EQU 22398988
LOW_FAR_SLOPE               EQU 39820427

; Marker cone. Height in meters, spread in units of 1/256.
MARKER_CEILING          EQU 3048
MARKER_ALONG_SCALE      EQU 307
MARKER_ACROSS_SCALE     EQU 460

SetMarkers MACRO inner, middle, outer, soundEvent
    mov     [edi].GLOBAL.marker_beacon_inner, inner
    mov     [edi].GLOBAL.marker_beacon_middle, middle
    mov     [edi].GLOBAL.marker_beacon_outer, outer
    CALL_MODULE sound, SoundLinkage, control, soundEvent, 0
ENDM

; Course sectors in BAM16. The ambiguous band spans 80 to 100 degrees.
FROM_LIMIT              EQU 14563
AMBIGUOUS_LIMIT         EQU 18204
TO_REVERSAL             EQU BAM_HALF_TURN - 1
DEVIATION_NO_SIGNAL     EQU -120
DEVIATION_NO_BACK_COURSE EQU -1000
NEEDLE_LIMIT            EQU 127
RECEPTION_CHECK_CALLS   EQU 64

; Q17 glide slope error and Q16 conversion factors.
APPROACH_LIMIT          EQU BAM_QUARTER_TURN - 1
GLIDE_ERROR_LIMIT       EQU 1601
GLIDE_NEEDLE_SCALE      EQU 4912
BEAM_INCLINE_SCALE      EQU -5216

; The DME reads every two seconds at 6 Hz. Speed uses four readings.
DME_UPDATE_CALLS        EQU 12
DME_SPEED_UPDATES       EQU 4
DME_UNAVAILABLE         EQU -1
DME_REDRAW              EQU 150
METERS_PER_MILE         EQU 1852
DME_MILE_LIMIT          EQU 100
DME_MAX_SPEED           EQU 999
NORMAL_SIM_SPEED        EQU 256
DME_KNOT_SCALE          EQU 127392
DME_KNOT_BITS           EQU 19
ASCII_ZERO              EQU '0'
ASCII_ZERO_PAIR         EQU '00'
DME_BLANK_PAIR          EQU 3B3Bh  ; Two semicolons fill the first two display digits.
HUNDREDS                EQU 100
TENS                    EQU 10

; Measure from a station to the aircraft. Both outputs are caller locals.
MeasureBearing MACRO station, bearingOut, distanceOut
    lea     eax, distanceOut
    push    eax
    lea     eax, bearingOut
    push    eax
    lea     eax, [edi].GLOBAL.plane0time.lla
    push    eax
    push    OFFSET station
    call    ComputeBearing
ENDM

; Expand a packed scenery position into a LATLONALT.
ExpandPosition MACRO packedLla, destination
    CALL_MODULE utilities, UtilityLinkage, convertPosition24, packedLla, destination
ENDM

; Transfer the fields described by a code-segment table.
UnpackStation MACRO buffer, table
    CALL_MODULE utilities, UtilityLinkage, transferFields, buffer, OFFSET table, table&Count
ENDM

; EBX and ECX point to the two positions. Pass the address of the local result.
MeasureOffset MACRO resultAddress
    push    resultAddress
    push    ecx
    push    ebx
    call    MeasureStationOffset
ENDM

; Center the search box before querying the scenery.
CenterSearch MACRO area
    push    OFFSET area
    call    RecordSearchPosition
ENDM
