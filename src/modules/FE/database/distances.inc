; ESI points to the station. The vor argument selects the VOR offset and range test.
; Returns the signal in EAX, or zero for an excluded or distant station.
; FUNCTION: FE 0x20732fa1
GetStationSignal PROC USES ebx esi edi, vor:DWORD
    LOCAL longitude:ANGL48

    mov     edi, esi
    call    IsStationExcluded
    jb      noSignal

    ; Convert the longitude difference to meters at the search latitude.
    mov     ebx, g_searchPosition
    mov     ax, [ebx].LATLONALT.lon.lo
    mov     edx, [ebx].LATLONALT.lon.hi
    sub     ax, [esi].StationPosition.longitudeFraction
    sbb     edx, [esi].StationPosition.longitude
    mov     longitude.lo, ax
    mov     longitude.hi, edx
    push    esi
    CALL_UTILITY longitudeToMeters, ADDR longitude, g_searchPosition, OFFSET g_commandLatitude
    pop     esi
    mov     ecx, g_commandLatitude.i
    mov     (StationScratch PTR g_stationPosition).east, ecx
    or      ecx, ecx
    jns     absoluteEast
    neg     ecx

absoluteEast:
    xor     eax, eax
    xor     edx, edx

    ; Double the VOR range for the east-west test only.
    mov     ax, [esi].StationPosition.range
    cmp     vor, 0
    je      checkRange
    shl     ax, 1

checkRange:
    mul     g_rangeUnit
    shl     edx, 16
    mov     dx, ax
    cmp     ecx, edx
    jb      measureDistance

noSignal:
    mov     eax, 0
    ret

measureDistance:
    mov     edi, g_searchPosition
    mov     eax, [edi].LATLONALT.lat.i

    ; The vector routine takes signed words in units of 256 meters.
    shr     eax, VECTOR_SHIFT
    sub     ax, WORD PTR [esi].StationPosition.latitude+1
    mov     cx, WORD PTR (StationScratch PTR g_stationPosition).east+1
    ALIGN_STACK
    sub     esp, 2
    push    cx
    sub     esp, 2
    push    ax
    CALL_LINK utilities, UtilityLinkage, vectorLength
    RESTORE_STACK
    xor     ebx, ebx
    mov     bx, ax
    cmp     vor, 0
    je      storeStationOffset

    ; Convert the distance back to meters and save the altitude difference.
    mov     g_vorOffset.distance, ebx
    shl     g_vorOffset.distance, VECTOR_SHIFT
    mov     eax, [edi].LATLONALT.alt.i
    sub     eax, [esi].StationPosition.altitude
    mov     g_vorOffset.height, eax
    jmp     computeSignal

storeStationOffset:
    mov     g_stationOffset.distance, ebx
    shl     g_stationOffset.distance, VECTOR_SHIFT
    mov     eax, [edi].LATLONALT.alt.i
    sub     eax, [esi].StationPosition.altitude
    mov     g_stationOffset.height, eax

computeSignal:
    xor     eax, eax
    xor     edx, edx
    mov     ax, [esi].StationPosition.range
    mul     g_rangeUnit
    shl     edx, 16
    mov     dx, ax
    mov     eax, edx
    xor     edx, edx

    ; A zero distance here causes a divide exception in the retail code.
    idiv    ebx
    cmp     eax, MAX_SIGNAL
    jbe     done
    mov     eax, MAX_SIGNAL

done:
    ret
GetStationSignal ENDP

; Return the distance from the scan center to the object in g_record in AL.
; Use kilometers up to 100, then steps of 10 kilometers, capped at 255.
; FUNCTION: FE 0x207330f3
GetObjectDistance PROC
    LOCAL square:QWORD

    mov     edi, ImportTable.global.state
    mov     eax, [edi].GLOBAL.far_scan_bound.N
    add     eax, [edi].GLOBAL.far_scan_bound.S
    sar     eax, 1
    mov     (ScanCenter PTR g_scanBandPosition).latitude.f, 0
    mov     (ScanCenter PTR g_scanBandPosition).latitude.i, eax

    ; Keep the extra bit when the scan crosses the date line.
    mov     eax, [edi].GLOBAL.far_scan_bound.E
    xor     dx, dx
    cmp     eax, [edi].GLOBAL.far_scan_bound.W
    jae     averageLongitude
    inc     dx

averageLongitude:
    add     eax, [edi].GLOBAL.far_scan_bound.W
    adc     dx, 0
    sar     dx, 1
    rcr     eax, 1
    mov     (ScanCenter PTR g_scanBandPosition).longitude.hi, eax
    mov     (ScanCenter PTR g_scanBandPosition).longitude.lo, 0

    ; Find north and east offsets in meters from the scan center.
    mov     eax, (ScanObject PTR g_record).position.latitude
    sub     eax, (ScanCenter PTR g_scanBandPosition).latitude.i
    mov     (DistanceWork PTR g_calculation).north, eax
    mov     ecx, (ScanObject PTR g_record).position.longitude
    sub     ecx, (ScanCenter PTR g_scanBandPosition).longitude.hi
    mov     g_commandLongitude.hi, ecx
    mov     g_commandLongitude.lo, 0
    CALL_UTILITY longitudeToMeters, OFFSET g_commandLongitude, \
        OFFSET (ScanCenter PTR g_scanBandPosition).latitude, OFFSET g_commandLatitude
    mov     eax, g_commandLatitude.i
    mov     (DistanceWork PTR g_calculation).east, eax

    ; Square each signed offset separately before adding the 64-bit products.
    mov     ebx, OFFSET (DistanceWork PTR g_calculation).north
    mov     esi, OFFSET (DistanceWork PTR g_calculation).north
    mov     edi, OFFSET (DistanceWork PTR g_calculation).northSquare
    mov     ecx, DWORD PTR [ebx]
    mov     eax, DWORD PTR [esi]
    imul    ecx
    mov     [edi].DwordPair.lowPart, eax
    mov     [edi].DwordPair.highPart, edx
    mov     ebx, OFFSET (DistanceWork PTR g_calculation).east
    mov     esi, OFFSET (DistanceWork PTR g_calculation).east
    mov     edi, OFFSET (DistanceWork PTR g_calculation).eastSquare
    mov     ecx, DWORD PTR [ebx]
    mov     eax, DWORD PTR [esi]
    imul    ecx
    mov     [edi].DwordPair.lowPart, eax
    mov     [edi].DwordPair.highPart, edx
    add     eax, (DwordPair PTR (DistanceWork PTR g_calculation).northSquare).lowPart
    adc     edx, (DwordPair PTR (DistanceWork PTR g_calculation).northSquare).highPart
    mov     (DwordPair PTR square).lowPart, eax
    mov     (DwordPair PTR square).highPart, edx
    CALL_UTILITY squareRoot64, ADDR square

    ; Convert meters to kilometers and compress distances beyond 100 km.
    shld    edx, eax, 16
    mov     bx, METERS_PER_KM
    div     bx
    cmp     ax, FINE_DISTANCE_LIMIT
    jbe     done
    sub     ax, FINE_DISTANCE_LIMIT
    xor     dx, dx
    mov     bx, COARSE_STEP_KM
    div     bx
    cmp     ax, MAX_COARSE_STEPS
    jbe     coarseDistance
    mov     ax, MAX_COARSE_STEPS

coarseDistance:
    add     al, FINE_DISTANCE_LIMIT

done:
    ret
GetObjectDistance ENDP
