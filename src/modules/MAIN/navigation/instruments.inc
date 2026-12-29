; NAV indicators, glide slope and DME.

; Update NAV1, its autopilot beam, glide slope and DME. Bearings and deviations are BAM16.
; All registers preserved.
; FUNCTION: MAIN 0x20944883
UpdateNav1 PROC USES eax ebx ecx edx esi edi
    LOCAL bearing:WORD
    LOCAL distance:DWORD
    LOCAL deviation:WORD
    LOCAL toFrom:BYTE
    LOCAL height:DWORD

    mov     edi, ImportTable.global.state
    mov     [edi].GLOBAL.vor1_back_course_flags, 0
    cmp     g_nav1.signalStrength, 0
    jne     stationActive

    ; Without a signal the indicator goes off. The last TO/FROM side stays cached.
    xor     ax, ax
    mov     bx, DEVIATION_NO_SIGNAL
    or      g_nav1.code, VOR_NO_SIGNAL
    jmp     showFlag

stationActive:
    and     g_nav1.code, NOT VOR_NO_SIGNAL
    or      [edi].GLOBAL.vor1_back_course_flags, COURSE_STATION_ACTIVE
    MeasureBearing g_nav1.lla, bearing, distance
    mov     cx, bearing

    ; The shifted distance in EDX is unused. The reception check takes the full meters.
    mov     eax, distance
    shld    edx, eax, WORD_BITS
    test    g_nav1.code, VOR_LOCALIZER
    je      checkVor

    ; Use the true localizer direction. Allow the reverse course unless restricted.
    or      [edi].GLOBAL.vor1_back_course_flags, COURSE_LOCALIZER
    test    g_nav1.code, VOR_FRONT_COURSE_ONLY
    jne     localizerCourse
    or      [edi].GLOBAL.vor1_back_course_flags, COURSE_BACK_COURSE

localizerCourse:
    cmp     [edi].GLOBAL.land_me, LAND_ME_ACTIVE
    je      localizerDirection

    ; Set a level beam through the glide slope transmitter until the slope is available.
    ExpandPosition OFFSET g_nav1.glideSlopeLla, ADDR [edi].GLOBAL.landme_vars.beam_target.lat.filler
    mov     ax, g_nav1.localizerDirection
    add     ax, BAM_HALF_TURN
    mov     [edi].GLOBAL.landme_vars.beam_direction, ax
    mov     [edi].GLOBAL.landme_vars.beam_incline, 0

localizerDirection:
    mov     ax, g_nav1.localizerDirection
    jmp     compareCourse

checkVor:
    ; The flag was cleared at stationActive. The no-signal branch is unreachable.
    test    g_nav1.code, VOR_NO_SIGNAL
    je      checkReception
    xor     ax, ax
    mov     bx, DEVIATION_NO_SIGNAL
    jmp     showFlag

checkReception:
    ; Sample the VOR service volume every 64 updates. A loss clears signal strength now.
    ; The course flag still uses this update's bearing.
    cmp     g_nav1ReceptionCheck, 0
    jne     advanceReception
    mov     eax, [edi].GLOBAL.plane0time.lla.alt.whole
    sub     eax, g_nav1.lla.alt.whole
    mov     height, eax
    push    height
    push    OFFSET g_nav1
    push    distance
    call    CheckVorReception

advanceReception:
    inc     g_nav1ReceptionCheck
    cmp     g_nav1ReceptionCheck, RECEPTION_CHECK_CALLS
    jne     magneticCourse
    mov     g_nav1ReceptionCheck, 0

magneticCourse:
    ; Add magnetic variation to the radial. Convert the OBS setting from degrees to BAM16.
    ; At 360 degrees or above the simulator recovers from division overflow with AX = 0FFFFh.
    add     cx, g_nav1.magvar
    mov     dx, [edi].GLOBAL.vor1_obi
    xor     ax, ax
    div     g_degreesPerTurn

    ; When LAND ME is inactive, aim the beam along the reciprocal of the selected course.
    ; Only the horizontal target changes.
    push    ax
    cmp     [edi].GLOBAL.land_me, LAND_ME_ACTIVE
    je      restoreCourse
    add     ax, BAM_HALF_TURN
    mov     [edi].GLOBAL.landme_vars.beam_direction, ax
    mov     edx, g_nav1.lla.lat.whole
    mov     ax, g_nav1.lla.lat.fraction
    mov     [edi].GLOBAL.landme_vars.beam_target.lat.whole, edx
    mov     [edi].GLOBAL.landme_vars.beam_target.lat.fraction, ax
    mov     edx, g_nav1.lla.lon.whole
    mov     ax, g_nav1.lla.lon.fraction
    mov     [edi].GLOBAL.landme_vars.beam_target.lon.whole, edx
    mov     [edi].GLOBAL.landme_vars.beam_target.lon.fraction, ax

restoreCourse:
    pop     ax

compareCourse:
    ; Save the radial and split its difference from the course into deviation and side.
    mov     [edi].GLOBAL.nav1_vorrad, cx
    mov     bx, cx
    sub     bx, ax
    lea     eax, toFrom
    push    eax
    lea     eax, deviation
    push    eax
    PushWordSlot bx
    call    SplitCourseDeviation
    mov     bx, deviation
    mov     al, toFrom
    mov     g_nav1ToFrom, al
    cmp     al, TO_FROM_FROM
    jne     selectFlag
    or      [edi].GLOBAL.vor1_back_course_flags, COURSE_FROM

selectFlag:
    test    [edi].GLOBAL.vor1_back_course_flags, COURSE_LOCALIZER
    je      showFlag
    mov     al, TO_FROM_TO

showFlag:
    ; A localizer displays TO. A front-only station suppresses the flag outside TO.
    mov     [edi].GLOBAL.vor1_tf_flag, al
    test    g_nav1.code, VOR_LOCALIZER
    je      showNeedle
    test    g_nav1.code, VOR_FRONT_COURSE_ONLY
    je      showNeedle
    cmp     g_nav1ToFrom, TO_FROM_TO
    je      showNeedle
    mov     [edi].GLOBAL.vor1_tf_flag, TO_FROM_OFF
    mov     bx, DEVIATION_NO_BACK_COURSE

showNeedle:
    mov     g_nav1Deviation, bx
    mov     al, g_nav1.code
    push    eax
    PushWordSlot bx
    call    ScaleDeviation
    mov     [edi].GLOBAL.vor1_needle, al
    call    UpdateGlideSlope

    ; Use the separate transmitter if present. The display runs every two seconds.
    mov     ax, g_nav1.dmeFlags
    mov     ecx, OFFSET g_nav1.dmeLla
    call    UpdateDmeDistance
    dec     [edi].GLOBAL.dme1_update
    jne     done
    call    UpdateDme1

done:
    ret
UpdateNav1 ENDP

; Refresh DME1 in tenths of a nautical mile and knots. The input is g_stationDistance in meters.
; All registers preserved.
; FUNCTION: MAIN 0x20944ad0
UpdateDme1 PROC USES eax ebx ecx edx esi edi
    mov     edi, ImportTable.global.state
    mov     [edi].GLOBAL.dme1_update, DME_UPDATE_CALLS
    cmp     [edi].GLOBAL.pp_nav, 0
    jne     noDme
    cmp     g_nav1.signalStrength, 0
    je      noDme
    test    g_nav1.code, VOR_HAS_DME
    jne     haveDme

noDme:
    ; Blank both displays once. Leave the decimal point to the panel.
    cmp     g_dme1Off, 1
    je      off
    mov     g_dme1Off, 1
    mov     g_dme1Distance, DME_UNAVAILABLE
    mov     g_dme1Speed, DME_UNAVAILABLE
    mov     ax, DME_BLANK_PAIR
    mov     WORD PTR [edi].GLOBAL.dme1_spd, ax
    mov     [edi].GLOBAL.dme1_spd[SpeedDigits.ones], al
    mov     WORD PTR [edi].GLOBAL.dme1_dst, ax
    mov     [edi].GLOBAL.dme1_dst[DistanceDigits.tenths], al

off:
    ret

haveDme:
    ; Force a redraw on the first reading after signal recovery.
    shr     g_dme1Off, 1
    jae     convertDistance
    mov     g_dme1Miles, DME_REDRAW

convertDistance:
    ; Divide meters into whole nautical miles and a Q16 fraction.
    ; The first store in meters is overwritten by the result in tenths.
    mov     eax, g_stationDistance
    mov     g_dme1Distance, eax
    shld    edx, eax, WORD_BITS
    mov     bx, METERS_PER_MILE
    div     bx
    mov     cx, ax
    xor     ax, ax
    div     bx
    mov     dx, cx
    push    eax
    push    edx

    ; Keep the reading in tenths for queries. Limit only the whole display digits to 99.
    movzx   edx, dx
    movzx   eax, ax
    mov     ebx, eax
    mov     eax, edx
    mul     g_distanceUnitsPerMile
    mov     g_dme1Distance, eax
    xor     edx, edx
    mov     eax, ebx
    mul     g_distanceUnitsPerMile
    add     g_dme1Distance, edx
    pop     edx
    pop     eax
    cmp     dx, DME_MILE_LIMIT
    jb      splitDigits
    mov     dx, DME_MILE_LIMIT - 1

splitDigits:
    ; Derive the displayed tenth from the high byte of the fraction.
    mov     al, ah
    mul     g_tenthsPerMile
    mov     dh, dl
    xchg    g_dme1Miles, dl
    mov     al, ah
    xchg    g_dme1Tenth, al

    ; Retail computes the differences but tests the previous digits in AL and DL.
    ; After 0.0 the next text update is skipped.
    xor     dh, dl
    xor     ah, al
    or      al, dl
    je      updateSpeed

    ; Format MM.T and write only the digits if the displayed value differs.
    mov     cl, g_dme1Tenth
    add     cl, ASCII_ZERO
    mov     al, g_dme1Miles
    aam
    add     ax, ASCII_ZERO_PAIR
    xchg    ah, al
    cmp     ax, WORD PTR [edi].GLOBAL.dme1_dst
    jne     writeDistance
    cmp     cl, [edi].GLOBAL.dme1_dst[DistanceDigits.tenths]
    je      updateSpeed

writeDistance:
    mov     [edi].GLOBAL.dme1_dst[DistanceDigits.tenths], cl
    mov     WORD PTR [edi].GLOBAL.dme1_dst, ax

updateSpeed:
    ; Use the absolute distance change over eight seconds, adjusted for simulation speed.
    dec     g_dme1SpeedUpdate
    jne     done
    mov     g_dme1SpeedUpdate, DME_SPEED_UPDATES
    mov     eax, g_stationDistance
    xchg    g_dme1PreviousMeters, eax
    sub     eax, g_stationDistance
    cdq
    xor     eax, edx
    sub     eax, edx
    mov     edx, NORMAL_SIM_SPEED
    mul     edx
    movzx   ecx, [edi].GLOBAL.sim_speed
    div     ecx

    ; Convert to knots using 127392 / 2^19. Limit only the low word to 999 for display.
    mov     edx, DME_KNOT_SCALE
    mul     edx
    shr     eax, DME_KNOT_BITS
    mov     g_dme1Speed, eax
    cmp     ax, DME_MAX_SPEED
    jb      formatSpeed
    mov     ax, DME_MAX_SPEED

formatSpeed:
    lea     ebx, [edi].GLOBAL.dme1_spd
    push    ebx
    PushWordSlot ax
    call    FormatThreeDigits

    ; Both paths return regardless of the change indication.
    cmp     eax, 0
    je      done

done:
    ret
UpdateDme1 ENDP

; Update the NAV1 glide slope and the autopilot beam. The slope error is Q17.
; All registers preserved.
; FUNCTION: MAIN 0x20944c70
UpdateGlideSlope PROC USES eax ebx ecx edx edi esi
    LOCAL bearing:WORD
    LOCAL distance:DWORD

    mov     edi, ImportTable.global.state
    mov     al, 0
    cmp     g_nav1.signalStrength, 0
    je      hideNeedle
    test    g_nav1.code, VOR_GLIDE_SLOPE
    je      hideNeedle
    cmp     g_nav1ToFrom, TO_FROM_TO
    jne     hideNeedle

    ; The two address loads are unused. The converter takes the same addresses directly.
    mov     eax, OFFSET g_nav1.glideSlopeLla
    mov     ebx, OFFSET g_glideSlopePosition
    ExpandPosition OFFSET g_nav1.glideSlopeLla, OFFSET g_glideSlopePosition
    cmp     [edi].GLOBAL.land_me, 0
    jne     measureSlope
    ExpandPosition OFFSET g_nav1.glideSlopeLla, ADDR [edi].GLOBAL.landme_vars.beam_target.lat.filler
    mov     ax, g_nav1.localizerDirection
    add     ax, BAM_HALF_TURN
    mov     [edi].GLOBAL.landme_vars.beam_direction, ax

    ; Convert Q17 slope to a descending BAM16 beam using the small-angle approximation.
    mov     ax, BEAM_INCLINE_SCALE
    imul    g_nav1.glideSlopeQ17
    mov     [edi].GLOBAL.landme_vars.beam_incline, dx

measureSlope:
    lea     eax, [edi].GLOBAL.plane0time.lla
    push    eax
    push    OFFSET g_glideSlopePosition
    call    GetStationSlope
    push    eax

    ; Keep the DME distance selected by GetStationSlope across the bearing calculation.
    push    g_stationDistance
    MeasureBearing g_glideSlopePosition, bearing, distance
    pop     g_stationDistance
    mov     cx, bearing
    pop     eax

    ; Accept only the approach half of the circle opposite the landing direction.
    sub     cx, g_nav1.localizerDirection
    cmp     cx, -APPROACH_LIMIT
    jl      onApproach
    cmp     cx, APPROACH_LIMIT
    jle     hideNeedle

onApproach:
    mov     [edi].GLOBAL.vor1_gs_flag, 1

    ; Limit the Q17 error to about 0.7 degrees for full needle travel.
    sub     ax, g_nav1.glideSlopeQ17
    cmp     ax, GLIDE_ERROR_LIMIT
    jl      checkMinimum
    mov     ax, GLIDE_ERROR_LIMIT

checkMinimum:
    cmp     ax, -GLIDE_ERROR_LIMIT
    jg      scaleNeedle
    mov     ax, -GLIDE_ERROR_LIMIT

scaleNeedle:
    mov     bx, GLIDE_NEEDLE_SCALE
    imul    bx
    mov     ax, dx
    jmp     showNeedle

hideNeedle:
    xor     al, al
    mov     [edi].GLOBAL.vor1_gs_flag, 0

showNeedle:
    mov     [edi].GLOBAL.vor1_gs_needle, al
    ret
UpdateGlideSlope ENDP

; Update NAV2 and DME2. Bearings and deviations are BAM16. NAV2 clears its glide slope flag.
; Clobbers EAX, ECX, EDX.
; FUNCTION: MAIN 0x20944dd2
UpdateNav2 PROC USES ebx esi edi
    LOCAL deviation:WORD    ; Holds the bearing first, then the deviation.
    LOCAL distance:DWORD
    LOCAL toFrom:BYTE
    LOCAL height:DWORD

    mov     edi, ImportTable.global.state
    mov     [edi].GLOBAL.vor2_back_course_flags, 0
    mov     [edi].GLOBAL.vor2_gs_flag, 0
    cmp     g_nav2.signalStrength, 0
    jne     stationActive

    ; Without a signal the indicator goes off. The last TO/FROM side stays cached.
    xor     ax, ax
    mov     bx, DEVIATION_NO_SIGNAL
    or      g_nav2.code, VOR_NO_SIGNAL
    jmp     showFlag

stationActive:
    and     g_nav2.code, NOT VOR_NO_SIGNAL
    or      [edi].GLOBAL.vor2_back_course_flags, COURSE_STATION_ACTIVE

    ; ESI receives the station address but the call uses the immediate address.
    mov     esi, OFFSET g_nav2.lla
    MeasureBearing g_nav2.lla, deviation, distance
    mov     cx, deviation

    ; The shifted distance in EDX is unused. The reception check takes the full meters.
    mov     eax, distance
    shld    edx, eax, WORD_BITS
    test    g_nav2.code, VOR_LOCALIZER
    je      checkVor

    ; Use the true localizer direction. Allow the reverse course unless restricted.
    or      [edi].GLOBAL.vor2_back_course_flags, COURSE_LOCALIZER
    test    g_nav2.code, VOR_FRONT_COURSE_ONLY
    jne     localizerDirection
    or      [edi].GLOBAL.vor2_back_course_flags, COURSE_BACK_COURSE

localizerDirection:
    mov     ax, g_nav2.localizerDirection
    jmp     compareCourse

checkVor:
    ; The flag was cleared at stationActive. The no-signal branch is unreachable.
    test    g_nav2.code, VOR_NO_SIGNAL
    je      checkReception
    xor     ax, ax
    mov     bx, DEVIATION_NO_SIGNAL
    jmp     showFlag

checkReception:
    ; Sample the VOR service volume every 64 updates. A loss clears signal strength now.
    ; The course flag still uses this update's bearing.
    cmp     g_nav2ReceptionCheck, 0
    jne     advanceReception
    mov     eax, [edi].GLOBAL.plane0time.lla.alt.whole
    sub     eax, g_nav2.lla.alt.whole
    mov     height, eax
    push    height
    push    OFFSET g_nav2
    push    distance
    call    CheckVorReception

advanceReception:
    inc     g_nav2ReceptionCheck
    cmp     g_nav2ReceptionCheck, RECEPTION_CHECK_CALLS
    jne     magneticCourse
    mov     g_nav2ReceptionCheck, 0

magneticCourse:
    ; Add magnetic variation to the radial. Convert the OBS setting from degrees to BAM16.
    ; At 360 degrees or above the simulator recovers from division overflow with AX = 0FFFFh.
    add     cx, g_nav2.magvar
    mov     dx, [edi].GLOBAL.vor2_obi
    xor     ax, ax
    div     g_degreesPerTurn

compareCourse:
    ; Save the radial and split its difference from the course into deviation and side.
    mov     [edi].GLOBAL.nav2_vorrad, cx
    mov     bx, cx
    sub     bx, ax
    lea     eax, toFrom
    push    eax
    lea     eax, deviation
    push    eax
    PushWordSlot bx
    call    SplitCourseDeviation
    mov     bx, deviation
    mov     al, toFrom
    mov     g_nav2ToFrom, al
    cmp     al, TO_FROM_FROM
    jne     selectFlag
    or      [edi].GLOBAL.vor2_back_course_flags, COURSE_FROM

selectFlag:
    test    g_nav2.code, VOR_LOCALIZER
    je      showFlag
    mov     al, TO_FROM_TO

showFlag:
    ; A localizer displays TO. A front-only station suppresses the flag outside TO.
    mov     [edi].GLOBAL.vor2_tf_flag, al
    test    g_nav2.code, VOR_LOCALIZER
    je      showNeedle
    test    g_nav2.code, VOR_FRONT_COURSE_ONLY
    je      showNeedle
    cmp     g_nav2ToFrom, TO_FROM_TO
    je      showNeedle
    mov     [edi].GLOBAL.vor2_tf_flag, TO_FROM_OFF
    mov     bx, DEVIATION_NO_BACK_COURSE

showNeedle:
    mov     g_nav2Deviation, bx
    mov     al, g_nav2.code
    push    eax
    PushWordSlot bx
    call    ScaleDeviation
    mov     [edi].GLOBAL.vor2_needle, al

    ; Use the separate transmitter if present. The display runs every two seconds.
    mov     ax, g_nav2.dmeFlags
    mov     ecx, OFFSET g_nav2.dmeLla
    call    UpdateDmeDistance
    dec     g_dme2Update
    jne     done
    call    UpdateDme2

done:
    ret
UpdateNav2 ENDP

; Refresh DME2 in tenths of a nautical mile and knots. The input is g_stationDistance in meters.
; All registers preserved.
; FUNCTION: MAIN 0x20944f83
UpdateDme2 PROC USES eax ebx ecx edx edi esi
    mov     edi, ImportTable.global.state
    mov     g_dme2Update, DME_UPDATE_CALLS
    cmp     [edi].GLOBAL.pp_nav, 0
    jne     noDme
    cmp     g_nav2.signalStrength, 0
    je      noDme
    test    g_nav2.code, VOR_HAS_DME
    jne     haveDme

noDme:
    ; Blank both displays once. Leave the decimal point to the panel.
    cmp     g_dme2Off, 1
    je      off
    inc     g_dme2Off
    mov     g_dme2Distance, DME_UNAVAILABLE
    mov     g_dme2Speed, DME_UNAVAILABLE
    mov     ax, DME_BLANK_PAIR
    mov     WORD PTR [edi].GLOBAL.dme2_spd, ax
    mov     [edi].GLOBAL.dme2_spd[SpeedDigits.ones], al
    mov     WORD PTR [edi].GLOBAL.dme2_dst, ax
    mov     [edi].GLOBAL.dme2_dst[DistanceDigits.tenths], al

off:
    ret

haveDme:
    ; Force a redraw on the first reading after signal recovery.
    shr     g_dme2Off, 1
    jae     convertDistance
    mov     g_dme2Miles, DME_REDRAW

convertDistance:
    ; Divide meters into whole nautical miles and a Q16 fraction.
    ; The first store in meters is overwritten by the result in tenths.
    mov     eax, g_stationDistance
    mov     g_dme2Distance, eax
    shld    edx, eax, WORD_BITS
    mov     bx, METERS_PER_MILE
    div     bx
    mov     cx, ax
    xor     ax, ax
    div     bx
    mov     dx, cx
    push    eax
    push    edx

    ; Keep the reading in tenths for queries. Limit only the whole display digits to 99.
    movzx   edx, dx
    movzx   eax, ax
    mov     ebx, eax
    mov     eax, edx
    mul     g_distanceUnitsPerMile
    mov     g_dme2Distance, eax
    xor     edx, edx
    mov     eax, ebx
    mul     g_distanceUnitsPerMile
    add     g_dme2Distance, edx
    pop     edx
    pop     eax
    cmp     dx, DME_MILE_LIMIT
    jb      splitDigits
    mov     dx, DME_MILE_LIMIT - 1

splitDigits:
    ; Derive the displayed tenth from the high byte of the fraction.
    mov     al, ah
    mul     g_tenthsPerMile
    mov     dh, dl
    xchg    g_dme2Miles, dl
    mov     al, ah
    xchg    g_dme2Tenth, al

    ; Retail computes the differences but tests the previous digits in AL and DL.
    ; After 0.0 the next text update is skipped.
    xor     dh, dl
    xor     ah, al
    or      al, dl
    je      updateSpeed

    ; Format MM.T and write only the digits if the displayed value differs.
    mov     cl, g_dme2Tenth
    add     cl, ASCII_ZERO
    mov     al, g_dme2Miles
    aam
    add     ax, ASCII_ZERO_PAIR
    xchg    ah, al
    cmp     ax, WORD PTR [edi].GLOBAL.dme2_dst
    jne     writeDistance
    cmp     cl, [edi].GLOBAL.dme2_dst[DistanceDigits.tenths]
    je      updateSpeed

writeDistance:
    mov     [edi].GLOBAL.dme2_dst[DistanceDigits.tenths], cl
    mov     WORD PTR [edi].GLOBAL.dme2_dst, ax

updateSpeed:
    ; Use the absolute distance change over eight seconds, adjusted for simulation speed.
    dec     g_dme2SpeedUpdate
    jne     done
    mov     g_dme2SpeedUpdate, DME_SPEED_UPDATES
    mov     eax, g_stationDistance
    xchg    g_dme2PreviousMeters, eax
    sub     eax, g_stationDistance
    cdq
    xor     eax, edx
    sub     eax, edx
    mov     edx, NORMAL_SIM_SPEED
    mul     edx
    movzx   ecx, [edi].GLOBAL.sim_speed
    div     ecx

    ; Convert to knots using 127392 / 2^19. Limit only the low word to 999 for display.
    mov     edx, DME_KNOT_SCALE
    mul     edx
    shr     eax, DME_KNOT_BITS
    mov     g_dme2Speed, eax
    cmp     ax, DME_MAX_SPEED
    jb      formatSpeed
    mov     ax, DME_MAX_SPEED

formatSpeed:
    lea     ebx, [edi].GLOBAL.dme2_spd
    push    ebx
    PushWordSlot ax
    call    FormatThreeDigits

    ; Both paths return. This receiver uses ZF directly.
    je      done

done:
    ret
UpdateDme2 ENDP

; Split radial minus selected course in BAM16 into a signed deviation and TO/FROM flag.
; Write a word to deviationOut and a byte to flagOut. All registers preserved.
; FUNCTION: MAIN 0x20945120
SplitCourseDeviation PROC USES eax ebx ecx edx esi edi, difference:DWORD, deviationOut:DWORD, flagOut:DWORD
    mov     bx, WORD PTR difference
    or      bx, bx
    js      negative
    cmp     bx, FROM_LIMIT
    jle     fromSide
    cmp     bx, AMBIGUOUS_LIMIT
    jle     ambiguous
    jmp     toPositive

negative:
    cmp     bx, -FROM_LIMIT
    jge     fromSide
    cmp     bx, -AMBIGUOUS_LIMIT
    jge     ambiguous
    jmp     toNegative

toPositive:
    ; Retail reverses the TO side by 32767 units instead of a half turn.
    sub     bx, TO_REVERSAL
    neg     bx
    mov     al, TO_FROM_TO
    jmp     storeResult

toNegative:
    add     bx, TO_REVERSAL
    neg     bx
    mov     al, TO_FROM_TO
    jmp     storeResult

fromSide:
    mov     al, TO_FROM_FROM
    jmp     storeResult

ambiguous:
    mov     al, TO_FROM_OFF

storeResult:
    mov     edx, deviationOut
    mov     [edx], bx
    mov     edx, flagOut
    mov     [edx], al
    ret
SplitCourseDeviation ENDP

; Scale a signed BAM16 deviation to a needle deflection using the station code.
; Return signed units in AX. The high word of EAX is unspecified.
; FUNCTION: MAIN 0x20945185
ScaleDeviation PROC USES ebx ecx edx esi edi, deviation:DWORD, stationCode:DWORD
    mov     bx, WORD PTR deviation
    mov     cl, BYTE PTR stationCode
    mov     ax, bx
    test    cl, VOR_LOCALIZER
    je      vorScale
    imul    g_localizerNeedleScale
    jmp     roundNeedle

vorScale:
    imul    g_vorNeedleScale

roundNeedle:
    ; Round the Q16 product to the nearest needle unit and limit it to full travel.
    add     ax, ax
    adc     dx, 0
    mov     ax, dx
    or      ax, ax
    js      negative
    cmp     ax, NEEDLE_LIMIT
    jle     reverseNeedle
    mov     ax, -NEEDLE_LIMIT
    ret

negative:
    cmp     ax, -NEEDLE_LIMIT
    jge     reverseNeedle
    mov     ax, -NEEDLE_LIMIT

reverseNeedle:
    ; The needle points back toward the course.
    neg     ax
    ret
ScaleDeviation ENDP

; Write the three decimal digits of a value between 0 and 999 at text.
; Return a change indication in EAX. ZF is set for no change.
; FUNCTION: MAIN 0x209451e4
FormatThreeDigits PROC USES ebx ecx edx esi edi, number:DWORD, text:DWORD
    mov     ax, WORD PTR number
    mov     ebx, text
    mov     dl, ASCII_ZERO

countHundreds:
    cmp     ax, HUNDREDS
    jl      writeHundreds
    sub     ax, HUNDREDS
    inc     dl
    jmp     countHundreds

writeHundreds:
    mov     cl, [ebx].SpeedDigits.hundreds
    sub     cl, dl
    mov     [ebx].SpeedDigits.hundreds, dl
    mov     dl, ASCII_ZERO

countTens:
    cmp     ax, TENS
    jl      writeTens
    sub     ax, TENS
    inc     dl
    jmp     countTens

writeTens:
    mov     ch, [ebx].SpeedDigits.tens
    sub     ch, dl
    or      cl, ch
    mov     [ebx].SpeedDigits.tens, dl
    add     al, ASCII_ZERO

    ; Retail compares the old units digit with the new tens digit in DL.
    mov     ch, [ebx].SpeedDigits.ones
    sub     ch, dl
    mov     [ebx].SpeedDigits.ones, al
    or      cl, ch
    jne     changed
    mov     eax, 0
    ret

changed:
    mov     eax, 1
    ret
FormatThreeDigits ENDP
