; Flight path of the EFIS in the forward view: gates along the radial of a VOR or along the
; glide slope of an ILS, and a line of gates from the path to the aircraft.
;
; The commands of G3D.DLL draw the gates and report the distance to the drawing origin in
; GLOBAL.rbias. The code uses that to find the gate next to the aircraft.

INCLUDE module\common.inc
INCLUDE environment\efis_definitions.inc

.data

PUBLIC g_efis, g_efisOrigin, g_efisMarker

; GLOBAL: MAIN 0x2094c9c0
g_efis EfisState <>

; Probe the distance at the current point with a one-meter visibility radius.
; GLOBAL: MAIN 0x2094ca8e
g_efisOrigin LABEL EfisCommands
    BglVariables g_efis
    BglScaledPosition EfisState.point, EFIS_UNIT_SCALE, 0, EFIS_ORIGIN_RADIUS, endProbe
endProbe LABEL WORD
    BglReturn

; Place the gate without a range or radius test. The action word can
; return immediately when the point is below ground.
; GLOBAL: MAIN 0x2094caa6
g_efisMarker LABEL EfisCommands
    BglVariables g_efis
    BglScaledPosition EfisState.point, EFIS_UNIT_SCALE, 0, 0, endMarker
    BglCallTurned selectShape, EfisState.attitude
endMarker LABEL WORD
    BglReturn

selectShape LABEL WORD
    SelectEfisShape EfisState.markerType, outlineGate, outlineGate, crossGate, filledGate

; The outline is 50 meters wide and 40 meters high.
outlineGate LABEL WORD
    BglPoints EFIS_FIRST_POINT, EFIS_GATE_CORNERS
    BglXyz  25,  20, 0
    BglXyz -25,  20, 0
    BglXyz -25, -20, 0
    BglXyz  25, -20, 0
    EfisLineColor EFIS_OUTLINE_COLOR
    EfisLine EFIS_FIRST_POINT, EFIS_FIRST_POINT + 1, EFIS_FIRST_POINT + 2, \
        EFIS_FIRST_POINT + 3, EFIS_FIRST_POINT
    BglReturn

; The filled gate spans 20 by 70 meters in the xz plane. Three lines mark its center.
filledGate LABEL WORD
    BglPoints EFIS_FIRST_POINT, EFIS_GATE_POINTS
    BglXyz  10,   0,  35
    BglXyz -10,   0,  35
    BglXyz -10,   0, -35
    BglXyz  10,   0, -35

    BglXyz   0,   0,  16
    BglXyz   0,   0,   8
    BglXyz   0,   0,   4
    BglXyz   0,   0,  -4
    BglXyz   0,   0,  -8
    BglXyz   0,   0, -16

    BglBrightColor EFIS_FILL_COLOR
    EfisLineColor EFIS_BAR_COLOR
    EfisGateFace EFIS_NORMAL
    EfisGateFace -EFIS_NORMAL
    EfisLine EFIS_FIRST_POINT + 4, EFIS_FIRST_POINT + 5
    EfisLine EFIS_FIRST_POINT + 6, EFIS_FIRST_POINT + 7
    EfisLine EFIS_FIRST_POINT + 8, EFIS_FIRST_POINT + 9
    BglReturn

; The crossbar is five meters above the origin. The stem extends down.
crossGate LABEL WORD
    BglPoints EFIS_FIRST_POINT, EFIS_CROSS_POINTS
    BglXyz  10,   5, 0
    BglXyz -10,   5, 0
    BglXyz   0,   5, 0
    BglXyz   0, -25, 0
    EfisLineColor EFIS_OUTLINE_COLOR
    EfisLine EFIS_FIRST_POINT, EFIS_FIRST_POINT + 1
    EfisLine EFIS_FIRST_POINT + 2, EFIS_FIRST_POINT + 3
    BglReturn
    DW 0                         ; Unused word after the last return.

.code

; Draw the path in the forward cockpit or virtual cockpit view.
; Reads GLOBAL through ImportTable. Preserves EBX, ESI and EDI.
; Clobbers EAX, ECX, EDX and flags. No register result.
; FUNCTION: MAIN 0x20936180
DrawEfis PROC USES ebx esi edi
    mov     edi, ImportTable.global.state

    ; Only a normal forward view has a path.
    mov     esi, [edi].GLOBAL.pcurrent_viewblock
    cmp     esi, 0
    je      done
    cmp     [esi].VIEWBLOCK.view_type, VIEW_TYPE_NORMAL
    jne     done
    cmp     [esi].VIEWBLOCK.view_mode, VIEW_MODE_VIRTUAL_COCKPIT
    je      checkDirection
    cmp     [esi].VIEWBLOCK.view_mode, VIEW_MODE_COCKPIT
    jne     done

checkDirection:
    cmp     [esi].VIEWBLOCK.view_dir, VIEW_DIR_FORWARD
    jne     done

    ; CheckEfisStation sets the rebuild bit on a change. Retail ignores carry.
    ; A failed refresh leaves the request pending for the next frame.
    call    CheckEfisStation
    test    [edi].GLOBAL.efis_init_flag, EFIS_REBUILD
    je      drawPath
    call    RefreshEfis
    jb      done

drawPath:
    mov     ax, [edi].GLOBAL.efis_type
    mov     g_efis.markerType, ax

    ; Cancel the saved line if the user released the lock.
    cmp     g_efis.drifting, 0
    je      setAltitude
    test    [edi].GLOBAL.efis_init_flag, EFIS_DRIFT
    jne     drawDrift
    mov     g_efis.drifting, 0
    jmp     setAltitude

drawDrift:
    call    DrawEfisDrift

setAltitude:
    cmp     [edi].GLOBAL.efis_mode, EFIS_VOR
    jne     drawCenter
    movsx   eax, [edi].GLOBAL.efis_altit
    mov     g_efis.station.alt.whole, eax

drawCenter:
    ; Compare the first gate on each side with the same center distance.
    ; A marker below ground returns before placement, leaving rbias stale.
    SetEfisPoint OFFSET g_efis.station
    call    DrawEfisMarker

    push    [edi].GLOBAL.rbias
    DrawNextGate addPositions, OFFSET g_efis.direction

    ; An equally near or nearer gate requests a new search after drawing.
    pop     edx
    push    edx
    cmp     edx, [edi].GLOBAL.rbias
    jb      selectDepth
    mov     g_efis.refresh, 1

selectDepth:
    ; The dialog limits depth to 0 through 2. Outside that range retail uses
    ; ECX left by the preceding calls. A zero count wraps in LOOP.
    cmp     [edi].GLOBAL.efis_depth, EFIS_SHORT_PATH
    jne     checkMediumPath
    mov     ecx, SHORT_GATE_COUNT

checkMediumPath:
    cmp     [edi].GLOBAL.efis_depth, EFIS_MEDIUM_PATH
    jne     checkLongPath
    mov     ecx, MEDIUM_GATE_COUNT

checkLongPath:
    cmp     [edi].GLOBAL.efis_depth, EFIS_LONG_PATH
    jne     saveCount
    mov     ecx, LONG_GATE_COUNT

saveCount:
    push    ecx

drawAhead:
    push    ecx
    DrawNextGate addPositions, OFFSET g_efis.direction
    pop     ecx
    loop    drawAhead

    ; Start the reverse pass at the center again.
    SetEfisPoint OFFSET g_efis.station
    DrawNextGate subtractPositions, OFFSET g_efis.direction

    pop     ecx
    pop     edx
    cmp     edx, [edi].GLOBAL.rbias
    jb      drawBehind
    mov     g_efis.refresh, 1

drawBehind:
    push    ecx
    DrawNextGate subtractPositions, OFFSET g_efis.direction
    pop     ecx
    loop    drawBehind

    ; Keep the gate sequence stable until both passes finish.
    cmp     g_efis.refresh, 0
    je      done
    call    FindEfisOrigin

done:
    ret
DrawEfis ENDP

; Rebuild the path from the selected receiver and start a drift if enabled.
; EDI = GLOBAL. Carry set if the station is unavailable. On success, clear
; the rebuild request and carry. Clobbers EAX, EBX, ECX, EDX and ESI.
; FUNCTION: MAIN 0x209363ca
RefreshEfis PROC
    call    SaveEfisStation
    jb      done

    ; Find the origin before applying the selected VOR altitude in meters.
    call    SetEfisDirection
    call    FindEfisOrigin

    ; The drift line starts at the adjusted origin.
    test    [edi].GLOBAL.efis_init_flag, EFIS_DRIFT
    je      clearRequest
    cmp     [edi].GLOBAL.efis_mode, EFIS_VOR
    jne     startDrift
    movsx   eax, [edi].GLOBAL.efis_altit
    mov     g_efis.station.alt.whole, eax

startDrift:
    call    StartEfisDrift

clearRequest:
    and     [edi].GLOBAL.efis_init_flag, NOT EFIS_REBUILD
    clc

done:
    ret
RefreshEfis ENDP

; Save the receiver position for change detection and as the initial path origin.
; EDI = GLOBAL. Carry set on failure, clear on success. Clobbers EAX, EBX, ECX, EDX and ESI.
; FUNCTION: MAIN 0x2093640b
SaveEfisStation PROC
    call    GetEfisStation
    jb      done

    ; Keep the original coordinates separate from the movable origin.
    mov     g_efis.depth, cx
    mov     g_efis.attitude.heading, eax
    CALL_MODULE utilities, UtilityLinkage, copyPosition, OFFSET g_efis.lastStation, ebx
    CALL_MODULE utilities, UtilityLinkage, copyPosition, OFFSET g_efis.station, ebx
    clc

done:
    ret
SaveEfisStation ENDP

; Resolve the VOR radial or the ILS glide slope. EDI = GLOBAL.
; Carry set if unavailable. Otherwise EBX = LATLONALT, EAX = BAM32 bearing,
; CX = vertical step in Q12 meters before density scaling. Clobbers EDX and ESI.
; FUNCTION: MAIN 0x20936470
GetEfisStation PROC
    ; ILS always uses NAV1. VOR can also use NAV2.
    mov     esi, [edi].GLOBAL.vor_info_ptr
    movsx   eax, [edi].GLOBAL.vor1_obi
    mov     ebx, [esi].ReceiverTable.nav1
    xor     edx, edx
    cmp     [edi].GLOBAL.efis_mode, EFIS_ILS
    je      checkSignal
    cmp     [edi].GLOBAL.efis_mode, EFIS_VOR
    jne     unavailable
    cmp     [edi].GLOBAL.efis_navaid, EFIS_NAV1
    je      checkSignal
    movsx   eax, [edi].GLOBAL.vor2_obi
    mov     ebx, [esi].ReceiverTable.nav2

checkSignal:
    cmp     ebx, 0
    je      unavailable

    ; The unsigned product gives the radial in BAM16. Its high half supplies
    ; VOR depth and is zero for valid courses. The initial EDX clear is redundant.
    mul     g_efis.bearingScale
    cmp     [ebx].VorInfo.signalStrength, 0
    je      unavailable
    movsx   ecx, [ebx].VorInfo.magvar
    sub     eax, ecx

    cmp     [edi].GLOBAL.efis_mode, EFIS_ILS
    je      useLocalizer

    ; A localizer cannot supply a VOR radial.
    test    [ebx].VorInfo.code, VOR_LOCALIZER
    jne     unavailable
    jmp     returnStation

useLocalizer:
    test    [ebx].VorInfo.code, VOR_LOCALIZER
    je      unavailable

    ; Use the Q17 glide slope and the localizer course instead of the radial.
    ; A negative slope wraps when the low word is later zero-extended.
    movsx   eax, [ebx].VorInfo.glideSlopeQ17
    imul    g_efis.depthScale
    mov     edx, eax
    sar     edx, SLOPE_SHIFT
    movsx   eax, [ebx].VorInfo.localizerDirection

    ; ConvertPosition24 expands the packed glide slope position and preserves EDX.
    push    eax
    lea     esi, [ebx].VorInfo.glideSlopeLla
    CALL_MODULE utilities, UtilityLinkage, convertPosition24, esi, OFFSET g_efis.convertedStation
    pop     eax
    mov     ebx, OFFSET g_efis.convertedStation

returnStation:
    mov     ecx, edx
    shl     eax, BAM16_BITS
    clc
    jmp     done

unavailable:
    stc

done:
    ret
GetEfisStation ENDP

; Compute the step between gates. EDI = GLOBAL. Reads the saved bearing and depth.
; Writes latitude and altitude in Q16 meters and longitude as a binary angle.
; Clobbers EAX, EBX, ECX, EDX and flags. No register result.
; FUNCTION: MAIN 0x2093652c
SetEfisDirection PROC
    ; The dialog settings give 1024, 512 or 256 meters between gates.
    ; Other values leave the shift at zero for 128 meters.
    mov     ecx, 0
    cmp     [edi].GLOBAL.efis_density, EFIS_SPARSE
    jne     checkMediumDensity
    mov     ecx, SPARSE_SHIFT

checkMediumDensity:
    cmp     [edi].GLOBAL.efis_density, EFIS_MEDIUM_DENSITY
    jne     checkDense
    mov     ecx, MEDIUM_SHIFT

checkDense:
    cmp     [edi].GLOBAL.efis_density, EFIS_DENSE
    jne     projectBearing
    mov     ecx, DENSE_SHIFT

projectBearing:
    ; SinCos takes a BAM16 word in a four-byte stack slot.
    mov     ebx, g_efis.attitude.heading
    sar     ebx, BAM16_BITS
    push    ecx
    ALIGN_STACK
    push    OFFSET g_efis.cosine
    push    OFFSET g_efis.sine
    PushWordSlot bx
    CALL_LINK utilities, UtilityLinkage, sinCos
    RESTORE_STACK
    pop     ecx

    ; Project the spacing onto north and east in Q16 meters using Q15 factors.
    movsx   eax, g_efis.cosine
    shl     eax, cl
    shl     eax, HORIZONTAL_SHIFT
    StoreEfisDistance g_efis.direction.lat
    movsx   eax, g_efis.sine
    shl     eax, cl
    shl     eax, HORIZONTAL_SHIFT
    StoreEfisDistance g_efis.direction.lon

    ; Convert the eastward distance at the aircraft latitude. MetersToLongitude
    ; preserves ECX, so CL still holds the density shift.
    lea     ebx, [edi].GLOBAL.plane0time.lla
    CALL_MODULE utilities, UtilityLinkage, metersToLongitude, \
                OFFSET g_efis.direction.lon, ebx, OFFSET g_efis.direction.lon

    ; Convert the Q12 drop to Q16 meters. A VOR path is level.
    movzx   eax, g_efis.depth
    shl     eax, VERTICAL_SHIFT
    neg     eax
    shl     eax, cl
    StoreEfisDistance g_efis.direction.alt
    ret
SetEfisDirection ENDP

; Save the origin and divide the vector from the aircraft to it into 16 steps.
; EDI = GLOBAL. Clobbers EAX, ECX, EDX, ESI and flags. No register result.
; FUNCTION: MAIN 0x2093661e
StartEfisDrift PROC
    CALL_MODULE utilities, UtilityLinkage, copyPosition, OFFSET g_efis.start, OFFSET g_efis.station
    lea     esi, [edi].GLOBAL.plane0time.lla
    CALL_MODULE utilities, UtilityLinkage, subtractPositions, OFFSET g_efis.drift, OFFSET g_efis.station, esi

    ; Divide all three components, including the longitude angle, by 16.
    ScaleDrift g_efis.drift.lat
    ScaleDrift g_efis.drift.lon
    ScaleDrift g_efis.drift.alt
    mov     g_efis.drifting, 1
    ret
StartEfisDrift ENDP

; Draw the saved drift line towards the aircraft. EDI = GLOBAL.
; Clobbers EAX, EBX, ECX, EDX, ESI and flags. No register result.
; FUNCTION: MAIN 0x20936712
DrawEfisDrift PROC
    SetEfisPoint OFFSET g_efis.start
    call    DrawEfisMarker

    ; Stop after the first gate if the reported distance is at most 2048 meters.
    cmp     [edi].GLOBAL.rbias, DRIFT_STOP_BIAS
    ja      drawSegments
    mov     g_efis.drifting, 0
    jmp     done

drawSegments:
    ; Turn the remaining gates across the path. The last lies one step short
    ; of the aircraft position at the start of the drift.
    push    g_efis.attitude.heading
    add     g_efis.attitude.heading, BAM_QUARTER_TURN SHL BAM16_BITS
    mov     ecx, DRIFT_SEGMENTS - 1

nextSegment:
    push    ecx
    DrawNextGate subtractPositions, OFFSET g_efis.drift
    pop     ecx
    loop    nextSegment
    pop     g_efis.attitude.heading

done:
    ret
DrawEfisDrift ENDP

; Move the path origin to the nearest gate using the distance reported by G3D.
; Loads EDI from ImportTable. Clobbers EAX, EBX, ECX, EDX, ESI and flags.
; Leaves EDI = GLOBAL and clears the pending origin search.
; FUNCTION: MAIN 0x209367b1
FindEfisOrigin PROC
    mov     edi, ImportTable.global.state
    SetEfisPoint OFFSET g_efis.station
    ProbeEfisPoint

    ; ECX tracks the best distance in Q7 meters. EBX records a move forward.
    mov     ecx, [edi].GLOBAL.rbias
    mov     ebx, 0

probeAhead:
    push    ecx
    StepEfisPoint addPositions, OFFSET g_efis.direction
    ProbeEfisPoint
    pop     ecx

    ; Keep moving while the distance strictly decreases. A tie ends the search.
    cmp     ecx, [edi].GLOBAL.rbias
    jb      checkReverse
    je      found
    CALL_MODULE utilities, UtilityLinkage, copyPosition, OFFSET g_efis.station, OFFSET g_efis.point
    mov     ecx, [edi].GLOBAL.rbias
    mov     ebx, 1
    jmp     probeAhead

checkReverse:
    ; Try the other direction only if the first forward step increased the distance.
    cmp     ebx, 1
    je      found
    SetEfisPoint OFFSET g_efis.station
    mov     ecx, [edi].GLOBAL.rbias

probeBehind:
    push    ecx
    StepEfisPoint subtractPositions, OFFSET g_efis.direction
    ProbeEfisPoint
    pop     ecx

    ; The reverse search also stops on a tie. Its write to EBX is unused.
    cmp     ecx, [edi].GLOBAL.rbias
    jbe     found
    CALL_MODULE utilities, UtilityLinkage, copyPosition, OFFSET g_efis.station, OFFSET g_efis.point
    mov     ecx, [edi].GLOBAL.rbias
    mov     ebx, 1
    jmp     probeBehind

found:
    mov     g_efis.refresh, 0
    ret
FindEfisOrigin ENDP

; Draw the gate at the current point if it is at or above ground level.
; EDI = GLOBAL. Clobbers EAX, EBX, ECX, EDX, ESI and flags. No register result.
; FUNCTION: MAIN 0x20936943
DrawEfisMarker PROC
    ; Retail reads and shifts the Q8 ground altitude twice. The first result is lost.
    mov     ebx, [edi].GLOBAL.ground_alt
    sar     ebx, GROUND_FRACTION_BITS
    mov     edx, EFIS_DRAW_GATE
    mov     eax, g_efis.point.alt.whole

    ; Compare whole meters. Equality still draws the gate.
    mov     ebx, [edi].GLOBAL.ground_alt
    sar     ebx, GROUND_FRACTION_BITS
    cmp     eax, ebx
    jge     setCommand
    mov     edx, EFIS_SKIP_GATE

setCommand:
    mov     g_efisMarker.action, dx
    mov     esi, OFFSET g_efisMarker
    call    DrawEfisCommands
    ret
DrawEfisMarker ENDP

; Run the scenery stream with visibility forced to its maximum.
; EDI = GLOBAL, ESI = command stream. Clobbers EAX, ECX, EDX and flags.
; Restores visibility. No register result.
; FUNCTION: MAIN 0x20936974
DrawEfisCommands PROC
    push    [edi].GLOBAL.average_visib_filtered.visib
    mov     [edi].GLOBAL.average_visib_filtered.visib, EFIS_VISIBILITY
    CALL_MODULE graphics3d, Graphics3DLinkage, runScenery, esi
    pop     [edi].GLOBAL.average_visib_filtered.visib
    ret
DrawEfisCommands ENDP

; Compare the current receiver with the saved station. EDI = GLOBAL.
; Carry set and rebuild requested if the station changed or is unavailable.
; Carry clear on a match. Clobbers EAX, EBX, ECX, EDX and ESI.
; FUNCTION: MAIN 0x209369af
CheckEfisStation PROC
    call    GetEfisStation
    jb      requestRefresh

    ; Preserve the bearing and depth across the position comparison.
    push    eax
    push    ecx
    CALL_MODULE utilities, UtilityLinkage, equalPositions, ebx, OFFSET g_efis.lastStation
    mov     esi, eax
    pop     ecx
    pop     eax

    cmp     esi, 1
    jne     requestRefresh
    cmp     eax, g_efis.attitude.heading
    jne     requestRefresh
    cmp     cx, g_efis.depth
    jne     requestRefresh
    clc
    jmp     done

requestRefresh:
    or      [edi].GLOBAL.efis_init_flag, EFIS_REBUILD
    stc

done:
    ret
CheckEfisStation ENDP

END
