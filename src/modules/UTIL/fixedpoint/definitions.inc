; Structures and constants of the fixed-point functions. The offsets agree with SIF48, ANGL48
; and LATLONALT in include/fs6/global.h.

; 48-bit number with 16 fraction bits. Latitudes and altitudes are in meters, longitudes are
; fractions of a full turn.
FIXED48 STRUCT
    filler DW ?
    fraction DW ? ; +2
    whole DD ? ; +4
FIXED48 ENDS

FIXED64 STRUCT
    lowPart DD ?
    highPart DD ?
FIXED64 ENDS

POSITION STRUCT
    latitude FIXED48 <>
    longitude FIXED48 <> ; +8
    altitude FIXED48 <> ; +10h
POSITION ENDS

; Offsets in the packed position of scenery files. Latitude and longitude have three bytes.
PACKED_LATITUDE EQU 0
PACKED_LONGITUDE EQU 3
PACKED_ALTITUDE EQU 6

POINT32 STRUCT
    east DD ?
    altitude DD ?
    north DD ?
POINT32 ENDS

VECTOR16 STRUCT
    x DW ?
    y DW ?
    z DW ?
VECTOR16 ENDS

VECTOR32 STRUCT
    x DD ?
    y DD ?
    z DD ?
VECTOR32 ENDS

; Angles have 16 bits for a full turn.
QUARTER_TURN EQU 4000h
HALF_TURN EQU 8000h

; Options of ComparePositions and ComparePoints
COMPARE_DISTANCE EQU 1
COMPARE_BEARING EQU 2
COMPARE_PRECISE EQU 4 ; Use fractions of meters if the differences are small.
COMPARE_LEVEL EQU 8 ; Ignore the altitudes.

; C sources of the module
InitializeRandomFraction PROTO
InitializeChecksum PROTO

SinCos PROTO :WORD, :DWORD, :DWORD
SquareRoot64 PROTO :DWORD
SquareRoot32 PROTO :DWORD
VectorAngle PROTO :DWORD, :DWORD
MetersToLongitude PROTO :DWORD, :DWORD, :DWORD
LongitudeToMeters PROTO :DWORD, :DWORD, :DWORD

; EDX:EAX = value with 48 significant bits
LOAD_FIXED48 MACRO source
    mov     edx, source.whole
    shrd    eax, edx, 10h
    sar     edx, 10h
    mov     ax, source.fraction
ENDM

; EDX = product shifted by 16 bits, the integer part of a doubled product with 15 fraction bits
TAKE_PRODUCT MACRO
    add     eax, eax
    adc     edx, edx
    shld    edx, eax, 10h
ENDM
