; Structures, constants and macros of the EFIS flight path.

EFIS_VOR               EQU 2
EFIS_ILS               EQU 4
EFIS_NAV1              EQU 0
EFIS_REBUILD           EQU 01h
EFIS_DRIFT             EQU 02h

; The scenery commands address the position, bearing and type in this block.
EfisState STRUCT
    bearingScale       DD 182       ; BAM16 units per degree, rounded down
    depthScale         DD 1030      ; ILS slope multiplier before division by 256
    point              LATLONALT <>
    attitude           PBH32 <>     ; Pitch and bank stay zero. Heading is the path bearing.
    convertedStation   LATLONALT <>
    lastStation        LATLONALT <>
    station            LATLONALT <>
    direction          LATLONALT <>
    drift              LATLONALT <>
    start              LATLONALT <>
    drifting           DD 0
    refresh            DD 0
    depth              DW 0         ; Vertical drop in Q12 meters before density scaling
    markerType         DW 0
    sine               DW 0
    cosine             DW 0
    unknownCC          DW 0         ; Unused by the path routines
EfisState ENDS

; Depth selects the number of additional gates on each side of the first pair.
EFIS_SHORT_PATH        EQU 0
EFIS_MEDIUM_PATH       EQU 1
EFIS_LONG_PATH         EQU 2
SHORT_GATE_COUNT       EQU 3
MEDIUM_GATE_COUNT      EQU 7
LONG_GATE_COUNT        EQU 15

; Density doubles the spacing with each step towards the sparsest setting.
EFIS_SPARSE            EQU 0
EFIS_MEDIUM_DENSITY    EQU 1
EFIS_DENSE             EQU 2
SPARSE_SHIFT           EQU 3
MEDIUM_SHIFT           EQU 2
DENSE_SHIFT            EQU 1

BAM16_BITS             EQU 16
POSITION_FRACTION_BITS EQU 16
TRIG_FRACTION_BITS     EQU 15
BASE_SPACING_BITS      EQU 7        ; 128 meters before the density shift
HORIZONTAL_SHIFT       EQU POSITION_FRACTION_BITS - TRIG_FRACTION_BITS + BASE_SPACING_BITS
SLOPE_SHIFT            EQU 8        ; Reduce the scaled Q17 slope to a word.
DEPTH_FRACTION_BITS    EQU 12
VERTICAL_SHIFT         EQU POSITION_FRACTION_BITS - DEPTH_FRACTION_BITS
DRIFT_SHIFT            EQU 4
DRIFT_SEGMENTS         EQU 1 SHL DRIFT_SHIFT
RENDER_BIAS_BITS       EQU 7        ; G3D stores distance to the drawing origin in Q7 meters.
DRIFT_STOP_BIAS        EQU 2048 SHL RENDER_BIAS_BITS
EFIS_VISIBILITY        EQU 7fffh

; Set the drawing position from a saved point.
SetEfisPoint MACRO source
    CALL_MODULE utilities, UtilityLinkage, copyPosition, OFFSET g_efis.point, source
ENDM

; Advance the drawing position along the path or the drift line.
StepEfisPoint MACRO operation, delta
    CALL_MODULE utilities, UtilityLinkage, operation, OFFSET g_efis.point, OFFSET g_efis.point, delta
ENDM

; Step to the next gate and draw it. The drift line uses the same operation.
DrawNextGate MACRO operation, delta
    StepEfisPoint operation, delta
    call    DrawEfisMarker
ENDM

; The probe updates GLOBAL.rbias without drawing a gate.
ProbeEfisPoint MACRO
    mov     esi, OFFSET g_efisOrigin
    call    DrawEfisCommands
ENDM

; Divide a signed 48-bit component of the drift by the segment count.
ScaleDrift MACRO component
    CALL_MODULE utilities, UtilityLinkage, shiftRight48, OFFSET component, OFFSET component, DRIFT_SHIFT
ENDM

; Store a signed Q16 distance in the two significant fields of a FIXED48.
StoreEfisDistance MACRO component
    mov     component.fraction, ax
    sar     eax, POSITION_FRACTION_BITS
    mov     component.whole, eax
ENDM

; The two streams share a header. DrawEfisMarker changes its last word.
EfisCommands STRUCT 2
    setBase         DW ?
    base            DD ?
    placement       BglScaledPositionCommand <>
    action          DW ?
EfisCommands ENDS

EFIS_DRAW_GATE         EQU 3bh      ; BglCallTurned
EFIS_SKIP_GATE         EQU 22h      ; BglReturn
EFIS_UNIT_SCALE        EQU 1 SHL POSITION_FRACTION_BITS
EFIS_ORIGIN_RADIUS     EQU 1        ; Meter
EFIS_OUTLINE_COLOR     EQU 0f00fh
EFIS_BAR_COLOR         EQU 0f000h
EFIS_FILL_COLOR        EQU 0f014h
EFIS_SHAPE_COUNT       EQU 3
EFIS_FIRST_POINT       EQU 150
EFIS_GATE_CORNERS      EQU 4
EFIS_GATE_POINTS       EQU 10
EFIS_CROSS_POINTS      EQU 4
EFIS_NORMAL            EQU 7fffh    ; Unit normal in Q15

; Command 03h indexes the displacement table by a word at the selected base.
; The first displacement precedes entry zero. G3D selects index 0FFFFh for an
; out-of-range value and reads past the table. The dialog limits the index to 0 through 2.
SelectEfisShape MACRO variable, fallback, outlineShape, crossShape, filledShape
    LOCAL selection
selection DW 3, EFIS_SHAPE_COUNT, variable, fallback - selection
    DW outlineShape - selection, crossShape - selection, filledShape - selection
ENDM

; Command 51h sets the line color. Command 52h sets the surface color.
EfisLineColor MACRO color
    DW 51h, color
ENDM

; Commands 0Fh and 10h start a line and extend it to another point.
EfisLine MACRO first, rest:VARARG
    DW 0fh, first
    FOR vertex, <rest>
        DW 10h, vertex
    ENDM
ENDM

; Command 3Eh draws a face on the visible side of the plane y = 0.
EfisGateFace MACRO normalY
    DW 3eh, EFIS_GATE_CORNERS, 0, normalY, 0
    DD 0
    DW EFIS_FIRST_POINT, EFIS_FIRST_POINT + 1, EFIS_FIRST_POINT + 2, EFIS_FIRST_POINT + 3
ENDM
