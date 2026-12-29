; Bearings, slopes and distances between the aircraft and a station.

; Measure the slant distance in meters and bearing in BAM16 from origin to target.
; Write both outputs and save the distance for DME. All registers preserved.
; FUNCTION: MAIN 0x2094524d
ComputeBearing PROC USES eax ebx ecx edx esi edi, \
    origin:DWORD, target:DWORD, bearingOut:DWORD, distanceOut:DWORD
    LOCAL delta:StationOffset

    mov     ebx, origin
    mov     ecx, target
    lea     edx, delta
    MeasureOffset edx
    mov     ebx, distanceOut
    mov     [ebx], eax
    mov     g_stationDistance, eax
    push    delta.north
    push    delta.east
    call    DirectionAngle
    mov     ecx, bearingOut
    mov     [ecx], ax
    ret
ComputeBearing ENDP

; Return the upward slope in AX, Q17. The high word of EAX is unspecified.
; Save the slant distance in meters if the DME stands at the glide slope.
; FUNCTION: MAIN 0x2094528f
GetStationSlope PROC USES ebx ecx edx esi edi, station:DWORD, aircraft:DWORD
    LOCAL delta:StationOffset

    mov     ebx, station
    mov     ecx, aircraft
    lea     eax, delta
    MeasureOffset eax
    test    g_nav1.code, VOR_GLIDE_SLOPE_DME
    je      halfDistance
    mov     g_stationDistance, eax

halfDistance:
    ; Divide height by half the distance for Q17. Only the low words enter the division.
    shr     eax, 1
    mov     cx, ax
    mov     edx, delta.up
    cmp     edx, 0
    jg      checkLimit
    xor     edx, edx

checkLimit:
    xor     ax, ax

    ; Saturate at a slope of 1/4, also when the half distance is zero.
    mov     bx, dx
    add     bx, bx
    jb      steepSlope
    cmp     bx, cx
    jae     steepSlope
    div     cx
    ret

steepSlope:
    mov     ax, MAX_SLOPE_Q17
    ret
GetStationSlope ENDP

; Return the BAM16 bearing clockwise from north in AX for the east and north offsets in meters.
; The high word of EAX is unspecified.
; FUNCTION: MAIN 0x209452f1
DirectionAngle PROC USES ebx ecx edx edi esi, east:DWORD, north:DWORD
    mov     edx, east
    mov     ebx, north
    mov     edi, edx
    or      edi, ebx
    je      getAngle

    ; Double both components until either could overflow. The zero vector bypasses scaling.
    shld    eax, edx, WORD_BITS
    shld    ecx, ebx, WORD_BITS

scaleVector:
    cmp     cx, -BAM_QUARTER_TURN
    jle     joinWords
    cmp     cx, BAM_QUARTER_TURN
    jge     joinWords
    cmp     ax, -BAM_QUARTER_TURN
    jle     joinWords
    cmp     ax, BAM_QUARTER_TURN
    jge     joinWords
    add     bx, bx
    adc     cx, cx
    add     dx, dx
    adc     ax, ax
    jmp     scaleVector

joinWords:
    shl     eax, WORD_BITS
    mov     ax, dx
    mov     edx, eax
    shl     ecx, WORD_BITS
    mov     cx, bx
    mov     ebx, ecx

getAngle:
    CALL_MODULE utilities, UtilityLinkage, angle, edx, ebx
    ret
DirectionAngle ENDP

; Write the east, up and north offsets in whole meters at offsetOut.
; Return the slant distance in meters in EAX.
; FUNCTION: MAIN 0x20945372
MeasureStationOffset PROC USES ebx ecx edx esi edi, station:DWORD, aircraft:DWORD, offsetOut:DWORD
    LOCAL longitudeDelta:FIXED48
    LOCAL eastMeters:FIXED48
    LOCAL squared:SquaredDistance

    mov     edi, ImportTable.global.state
    mov     esi, station
    mov     ebx, aircraft
    mov     ecx, offsetOut

    ; The fraction contributes only the borrow to the whole meters.
    mov     ax, [ebx].LATLONALT.lat.fraction
    mov     edx, [ebx].LATLONALT.lat.whole
    sub     ax, [esi].LATLONALT.lat.fraction
    sbb     edx, [esi].LATLONALT.lat.whole
    mov     [ecx].StationOffset.north, edx

    ; Use the terrain elevation in Q8 for a station with unknown altitude.
    mov     edx, [esi].LATLONALT.alt.whole
    cmp     edx, GROUND_ALTITUDE
    jne     useAltitude
    mov     edx, [edi].GLOBAL.ground_alt
    sar     edx, GROUND_FRACTION_BITS

useAltitude:
    sub     edx, [ebx].LATLONALT.alt.whole
    neg     edx
    mov     [ecx].StationOffset.up, edx

    ; Convert the longitude difference at the aircraft latitude.
    mov     ax, [ebx].LATLONALT.lon.fraction
    mov     edx, [ebx].LATLONALT.lon.whole
    sub     ax, [esi].LATLONALT.lon.fraction
    sbb     edx, [esi].LATLONALT.lon.whole
    mov     longitudeDelta.fraction, ax
    mov     longitudeDelta.whole, edx
    lea     esi, longitudeDelta
    lea     edx, eastMeters
    CALL_MODULE utilities, UtilityLinkage, longitudeToMeters, esi, ebx, edx
    mov     edx, eastMeters.whole
    mov     [ecx].StationOffset.east, edx

    ; Accumulate the three squares in 64 bits before taking the square root.
    mov     eax, [ecx].StationOffset.east
    imul    eax
    mov     squared.lowPart, eax
    mov     squared.highPart, edx
    mov     eax, [ecx].StationOffset.up
    imul    eax
    add     squared.lowPart, eax
    adc     squared.highPart, edx
    mov     eax, [ecx].StationOffset.north
    imul    eax
    add     squared.lowPart, eax
    adc     squared.highPart, edx
    lea     edx, squared
    CALL_MODULE utilities, UtilityLinkage, squareRoot64, edx
    ret
MeasureStationOffset ENDP
