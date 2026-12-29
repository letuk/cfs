; ADF needle and marker beacons.

; Set the ADF needle to the relative bearing in BAM16 when reception is enabled.
; Clobbers EBX, ECX, EDX, ESI, EDI.
; FUNCTION: MAIN 0x2094572e
UpdateAdfNeedle PROC
    LOCAL bearing:WORD
    LOCAL distance:DWORD

    mov     edi, ImportTable.global.state
    cmp     g_adf.signalStrength, 0
    je      done
    test    [edi].GLOBAL.get_adf, ADF_NEEDLE_INHIBIT
    jne     done
    mov     esi, OFFSET g_adf.lla
    lea     ebx, [edi].GLOBAL.plane0time.lla
    lea     ecx, bearing
    lea     edx, distance
    push    edx
    push    ecx
    push    ebx
    push    esi
    call    ComputeBearing

    ; ComputeBearing preserves ECX. The heading low word contributes a borrow.
    ; Reverse the station-to-aircraft bearing to point toward the station.
    mov     cx, [ecx]
    shl     ecx, BAM_BITS
    sub     ecx, [edi].GLOBAL.plane0time.pbh.heading
    shr     ecx, BAM_BITS
    add     cx, BAM_HALF_TURN
    mov     [edi].GLOBAL.adf_needle, cx

done:
    ret
UpdateAdfNeedle ENDP

; Light the first marker whose cone contains the aircraft. Switch the tone only on a change.
; Clobbers EAX, EBX, ECX, EDX, ESI, EDI.
; FUNCTION: MAIN 0x20945784
UpdateMarkerBeacons PROC
    LOCAL projected:LATLONALT
    LOCAL bearing:WORD
    LOCAL distance:DWORD
    LOCAL sine:WORD
    LOCAL cosine:WORD
    LOCAL active:WORD
    LOCAL unusedWord:WORD

    mov     edi, ImportTable.global.state
    mov     esi, OFFSET g_markers

    ; Remember if any lamp was lit so the off event fires only once.
    mov     ax, [edi].GLOBAL.marker_beacon_inner
    or      ax, [edi].GLOBAL.marker_beacon_middle
    or      ax, [edi].GLOBAL.marker_beacon_outer
    mov     active, ax

checkBeacon:
    cmp     [edi].GLOBAL.aircraft_markers_available, 0
    je      clearMarkers
    cmp     DWORD PTR [esi].MarkerBeacon.beaconType, MARKER_NONE
    jne     testHeight

clearMarkers:
    mov     ax, active
    or      ax, ax
    je      noBeacon
    SetMarkers 0, 0, 0, SOUND_MARKERS_OFF

noBeacon:
    ret

testHeight:
    mov     eax, [edi].GLOBAL.plane0time.lla.alt.whole
    sub     eax, [esi].MarkerBeacon.position.alt.whole
    mov     g_markerHeight, ax
    js      nextBeacon
    sub     eax, MARKER_CEILING
    jns     nextBeacon

    ; Project the beacon to aircraft altitude to measure horizontal distance.
    mov     ax, [esi].MarkerBeacon.position.lat.fraction
    mov     projected.lat.fraction, ax
    mov     eax, [esi].MarkerBeacon.position.lat.whole
    mov     projected.lat.whole, eax
    mov     ax, [esi].MarkerBeacon.position.lon.fraction
    mov     projected.lon.fraction, ax
    mov     eax, [esi].MarkerBeacon.position.lon.whole
    mov     projected.lon.whole, eax
    mov     ax, [edi].GLOBAL.plane0time.lla.alt.fraction
    mov     projected.alt.fraction, ax
    mov     eax, [edi].GLOBAL.plane0time.lla.alt.whole
    mov     projected.alt.whole, eax
    lea     eax, distance
    push    eax
    lea     eax, bearing
    push    eax
    lea     eax, [edi].GLOBAL.plane0time.lla
    push    eax
    lea     eax, projected
    push    eax
    call    ComputeBearing
    mov     cx, bearing

    ; The direction has 256 units per turn. Rotate the relative bearing across the course.
    sub     ch, BYTE PTR [esi].MarkerBeacon.direction
    add     ch, BAM_QUARTER_TURN SHR BYTE_BITS
    ALIGN_STACK
    lea     eax, cosine
    push    eax
    lea     eax, sine
    push    eax
    PushWordSlot cx
    CALL_LINK utilities, UtilityLinkage, sinCos
    RESTORE_STACK
    mov     cx, cosine
    or      cx, cx
    jns     coneRadius
    neg     cx

coneRadius:
    ; The Q15 cosine widens the cone across the approach.
    ; Radius in meters is height times (307 + 230 times the absolute cosine) divided by 256.
    mov     ax, MARKER_ACROSS_SCALE
    mul     cx
    mov     ax, dx
    add     ax, MARKER_ALONG_SCALE
    mul     g_markerHeight
    mov     al, ah
    mov     ah, dl

    ; Retail compares the signed low word of the distance minus the radius.
    mov     ebx, distance
    sub     bx, ax
    jns     nextBeacon

    ; Only a change of marker type updates the lamps and sound.
    cmp     BYTE PTR [esi].MarkerBeacon.beaconType, MARKER_MIDDLE
    jg      outerBeacon
    je      middleBeacon
    mov     ax, [edi].GLOBAL.marker_beacon_inner
    or      ax, ax
    jne     innerDone
    SetMarkers 1, 0, 0, SOUND_INNER_MARKER

innerDone:
    ret

middleBeacon:
    mov     ax, [edi].GLOBAL.marker_beacon_middle
    or      ax, ax
    jne     middleDone
    SetMarkers 0, 1, 0, SOUND_MIDDLE_MARKER

middleDone:
    ret

outerBeacon:
    mov     ax, [edi].GLOBAL.marker_beacon_outer
    or      ax, ax
    jne     outerDone
    SetMarkers 0, 0, 1, SOUND_OUTER_MARKER

outerDone:
    ret

nextBeacon:
    add     esi, SIZEOF MarkerBeacon
    jmp     checkBeacon
UpdateMarkerBeacons ENDP
