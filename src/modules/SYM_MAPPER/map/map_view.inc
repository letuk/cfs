; Layouts from fs6/global.h, view_block.h, app_window.h and module/services.h.
; Only the fields used by the map renderer are listed.

.486
.MODEL FLAT, STDCALL
OPTION CASEMAP:NONE

INCLUDE fs6\module_calls.inc

Fixed48 STRUCT
    padding DW ?
    fraction DW ?
    whole DD ?
Fixed48 ENDS

ROTMTRX STRUCT
    m1 DW ?
    m2 DW ?
    m3 DW ?
    m4 DW ?
    m5 DW ?
    m6 DW ?
    m7 DW ?
    m8 DW ?
    m9 DW ?
ROTMTRX ENDS

AWIND STRUCT
    reserved DB 1ch DUP (?)
    viewblock DD ?
AWIND ENDS

VIEWBLOCK STRUCT
    reserved DB 0c8h DUP (?)
    centerLocation DB 24 DUP (?)
    searchBound DD ?
    zoomLevel DW ?
VIEWBLOCK ENDS

GLOBAL STRUCT
    reserved00 DB 20h DUP (?)
    ground_alt DD ?
    reserved24 DB (280h - 24h) DUP (?)
    panel_lights DB ?
    reserved281 DB (37ch - 281h) DUP (?)
    generate_horizon DD ?
    reserved380 DD ?
    ground_texture DW ?
    reserved386 DB (396h - 386h) DUP (?)
    map_ground_textures DW ?
    reserved398 DB (3a4h - 398h) DUP (?)
    gndcol DD ?
    scolor_var DD ?
    reserved3ac DD ?
    watcol DD ?
    reserved3b4 DD 2 DUP (?)
    c_water_map DD ?
    c_ground_map DD ?
    reserved3c4 DB (580h - 3c4h) DUP (?)
    aircraftHeading DD ?
    reserved584 DB (5b0h - 584h) DUP (?)
    visualLatitude Fixed48 <>
    visualLongitude Fixed48 <>
    visualAltitude Fixed48 <>
    reserved5c8 DB (82eh - 5c8h) DUP (?)
    crash_flag DW ?
    reserved830 DB (0b34h - 830h) DUP (?)
    shadow_density DW ?
    reservedb36 DB (0cbah - 0b36h) DUP (?)
    brightness DW ?
    reservedcbc DB (0cdch - 0cbch) DUP (?)
    visualX DD ?
    visualY DD ?
    visualZ DD ?
    reservedce8 DB (0d1ah - 0ce8h) DUP (?)
    xfrm_zoom_c DW ?
    xfrm_zoom_f DW ?
    reservedd1e DB (0dbeh - 0d1eh) DUP (?)
    map_view DW ?
    reserveddc0 DB (0e78h - 0dc0h) DUP (?)
    filteredVisibility DW ?
    reservede7a DB (115eh - 0e7ah) DUP (?)
    time_of_day_master DW ?
    reserved1160 DW ?
    time_of_day DW ?
    reserved1164 DB (1184h - 1164h) DUP (?)
    pcurrent_awind DD ?
    pcurrent_viewblock DD ?
    reserved118c DB (11ech - 118ch) DUP (?)
    surface_type DB ?
    surface_condition DB ?
GLOBAL ENDS

FS6API STRUCT
    reserved DD 135 DUP (?)
    memory_copy DD ?
FS6API ENDS

Graphics3DLinkage STRUCT
    header DD 7 DUP (?)
    drawObject DD ?
    reserved DD 15 DUP (?)
    setViewMatrix DD ?
Graphics3DLinkage ENDS

MainLinkage STRUCT
    header DD 19 DUP (?)
    checkSearchArea DD ?
MainLinkage ENDS

UtilityLinkage STRUCT
    header DD 11 DUP (?)
    sinCos DD ?
UtilityLinkage ENDS

WindowLinkage STRUCT
    header DD 11 DUP (?)
    scaleViewMatrix DD ?
    reserved DD 27 DUP (?)
    drawView DD ?
WindowLinkage ENDS

ImportLink STRUCT
    module DD ?
    link DD ?
ImportLink ENDS

ImportState STRUCT
    module DD ?
    state DD ?
ImportState ENDS

SymMapperImports STRUCT
    api ImportLink <>
    global ImportState <>
    events ImportLink <>
    scenery ImportLink <>
    graphics2D ImportLink <>
    graphics3D ImportLink <>
    main ImportLink <>
    multiplayer ImportLink <>
    numeric ImportLink <>
    utility ImportLink <>
    window ImportLink <>
    terminator ImportLink <>
SymMapperImports ENDS

SearchArea STRUCT
    latitude DD ?
    longitude DD ?
    altitude DD ?
    horizontalRange DD ?
    verticalRange DD ?
    update DD ?
SearchArea ENDS

EXTERNDEF C ImportTable:SymMapperImports
UpdateSearchArea PROTO
UpdateMap PROTO :DWORD
DrawMapGrid PROTO :DWORD
DrawAirports PROTO :DWORD

SEARCH_HORIZONTAL EQU 9000
SEARCH_VERTICAL EQU 300
Q15_ONE EQU 7fffh
QUARTER_TURN EQU 4000h
ZOOM_INTERVAL EQU 128
ZOOM_MASK EQU 0ff80h
ZOOM_INDEX_SHIFT EQU 5 ; 128 zoom units per four-byte table entry
MATRIX_FRAME_SIZE EQU (SIZEOF ROTMTRX + 3) AND NOT 3
ALL_PANEL_LIGHTS EQU 0ffh
MAP_ZOOM_WHOLE EQU 1
DAYLIGHT EQU 1
HALF_BRIGHTNESS EQU 8000h
PANEL_SHADE EQU 6800h
PANEL_DENSITY EQU 9000h
MAP_VISIBILITY EQU 7f00h

; G3D command stream shared with WINDOW's panel lighting routine.
; The vertex format and the argument of the final face command are unknown.
DEFINE_VERTICES EQU 1ah
VERTEX_FORMAT EQU 2
BEGIN_FACE EQU 5
FIRST_VERTEX EQU 0fh
NEXT_VERTEX EQU 10h
END_FACE EQU 8
END_OBJECT EQU 22h
PANEL_EXTENT EQU 10

; The caller passes a 16-bit turn in a four-byte argument slot. UTIL
; preserves DX and CX across the call, including the remaining angles.
MapSinCos MACRO angle, sine, cosine
    ALIGN_STACK
    push    OFFSET cosine
    push    OFFSET sine
    sub     esp, 2
    push    angle
    CALL_LINK utility, UtilityLinkage, sinCos
    RESTORE_STACK
ENDM

; DX receives the signed product truncated to Q15. In the two cases
; where AX already holds the first factor, the retail macro loads AX
; from AX just as it does for the other operands.
MultiplyQ15 MACRO factor, multiplier
    mov     ax, factor
    imul    multiplier
    add     ax, ax
    adc     dx, dx
ENDM

; Convert the packed DX:AX height to the visual altitude format.
; The low eight fraction bits are set to all ones.
ExpandAltitude MACRO
    shl     edx, 8
    mov     dl, ah
    shl     ax, 8
    mov     al, 0ffh
ENDM
