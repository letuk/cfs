; Finds the strongest VOR or ILS. The record keeps the data of the last station if
; none is in range.
; FUNCTION: FE 0x20734a3e
FindVorStation PROC USES ebx esi edi, frequency:DWORD, position:DWORD, output:DWORD
    LOCK_DATABASE
    mov     ax, WORD PTR frequency
    mov     g_stationFrequency, ax
    mov     eax, position
    mov     g_searchPosition, eax
    call    BeginSearch
    mov     edx, VOR_SCAN_RADIUS
    mov     edi, ImportTable.global.state
    lea     eax, [edi].GLOBAL.far_scan_bound.N
    push    eax
    push    edx
    push    g_searchPosition
    call    SetSearchBounds
    mov     g_vorResult.signal, 0

nextFile:
    call    NextSceneryFile
    jae     testFile

    ; Suppress a weak ILS and clear its conflict indication.
    mov     ecx, SIZEOF VorResult
    test    g_vorResult.flags, STATION_ILS
    je      copyResult
    cmp     g_vorResult.signal, MIN_RESULT_ILS_SIGNAL
    jge     copyResult
    mov     edi, ImportTable.global.state
    mov     g_vorResult.signal, 0
    mov     [edi].GLOBAL.loc_conflict, 0

copyResult:
    mov     esi, OFFSET g_vorResult
    mov     edi, output
    rep movsb
    xor     eax, eax
    mov     ax, g_vorResult.signal
    UNLOCK_DATABASE
    ret

testFile:
    call    FileInScanBounds
    jb      nextFile
    mov     ebx, [esi].SceneryFile.vorSection
    or      ebx, ebx
    je      nextFile
    mov     g_sectionOffset, ebx
    mov     bx, g_stationFrequency
    call    GetFrequencyIndex
    cmp     ax, [esi].SceneryFile.firstVorFrequency
    jb      nextFile
    cmp     ax, [esi].SceneryFile.lastVorFrequency
    ja      nextFile
    call    OpenSceneryFile
    mov     ebx, g_sectionOffset
    xor     eax, eax

    ; Skip the type byte of the selected frequency entry.
    mov     al, g_frequencyIndex
    sub     al, BYTE PTR [esi].SceneryFile.firstVorFrequency
    mul     g_frequencyEntrySize
    add     ax, 1
    add     ebx, eax
    mov     g_frequencyEntryPosition, ebx
    CALL_API file_position_set_abort, g_databaseFile, \
        g_frequencyEntryPosition, POSITION_BEGINNING
    CALL_API file_read_abort, g_databaseFile, \
        OFFSET g_bandPosition, SIZEOF g_bandPosition, OFFSET g_bytesRead
    mov     eax, g_bandPosition
    or      eax, eax
    jne     firstBand

closeFile:
    call    CloseDatabaseFile
    jmp     nextFile

firstBand:
    add     eax, g_sectionOffset
    mov     g_bandPosition, eax

readBand:
    call    ReadLatitudeBand
    je      closeFile
    mov     edi, ImportTable.global.state

    ; Compare in units of 512 meters, excluding the northern boundary.
    mov     eax, [edi].GLOBAL.far_scan_bound.N
    shr     eax, LATITUDE_SHIFT
    cmp     ax, g_record.latitudeBand.south
    jle     nextBand
    mov     eax, [edi].GLOBAL.far_scan_bound.S
    shr     eax, LATITUDE_SHIFT
    cmp     ax, g_record.latitudeBand.north
    jle     startStations

nextBand:
    add     g_bandPosition, BAND_HEADER_SIZE
    jmp     readBand

startStations:
    mov     eax, g_record.latitudeBand.sectionOffset
    add     eax, g_sectionOffset
    mov     g_recordPosition, eax

readStation:
    ; Clear both possible DME tags before reading past the station.
    mov     (DmeRecord PTR g_record[VOR_RECORD_SIZE]).recordType, 0
    mov     (DmeRecord PTR g_record[ILS_RECORD_SIZE]).recordType, 0
    mov     ecx, ILS_RECORD_SIZE + SIZEOF DmeRecord
    mov     esi, OFFSET g_recordPosition
    call    ReadSceneryRecord
    je      nextBand
    call    ConsiderVorStation
    jmp     readStation
FindVorStation ENDP

; Limits a VOR to its standard service volume, the result is 0 outside of it. The
; constants are meters for these limits, straight lines connect them:
;   terminal (range up to 25)   25 nm at 500 feet, 45 nm at 9500, 23 nm at 53600
;   low altitude (up to 49)     40 nm at 500 feet, 65 nm at 12500, 51 nm at 68300
;   high altitude               50 nm at 500 feet, 145 nm at 14500, then from 140 nm
;                               to 180 nm at 31500 and 89 nm at 83300
; Without a range there is no limit, within 25, 40, 50 or 100 nm only the height counts.
; AX holds the signal.
; Uses g_vorOffset in meters and the low word of range. AX returns the signal
; or zero outside the service volume. Carry is unspecified.
; FUNCTION: FE 0x20734c7f
LimitVorRange PROC USES ebx esi edi, range:DWORD

    ; Check height before the range class, even for an unlimited station.
    cmp     g_vorOffset.height, VOR_CEILING
    jg      outside
    cmp     g_vorOffset.height, VOR_LOW_HEIGHT
    jle     nearGround
    cmp     WORD PTR range, 0
    je      done
    cmp     WORD PTR range, TERMINAL_LIMIT
    jbe     terminalRange
    cmp     WORD PTR range, HIGH_MIN_RANGE
    jb      lowRange

    ; High altitude class. Interpolate the limit in three segments.
    cmp     g_vorOffset.distance, HIGH_PEAK
    jg      outside
    cmp     g_vorOffset.height, HIGH_FIRST_HEIGHT
    jg      highMiddle
    cmp     g_vorOffset.distance, HIGH_BASE
    jle     done

    ; EDX:EAX holds the product of height above the base and the 16.16 slope.
    push    eax
    mov     eax, g_vorOffset.height
    sub     eax, VOR_LOW_HEIGHT
    mov     ebx, HIGH_RISE
    imul    ebx
    shl     edx, SLOPE_BITS
    shr     eax, SLOPE_BITS
    mov     dx, ax
    add     edx, HIGH_BASE
    pop     eax
    mov     ebx, g_vorOffset.distance
    cmp     edx, ebx
    jl      outside
    jmp     done

highMiddle:
    cmp     g_vorOffset.height, HIGH_SECOND_HEIGHT
    jg      highDescent
    cmp     g_vorOffset.distance, HIGH_INNER
    jle     done
    push    eax
    mov     eax, g_vorOffset.height
    sub     eax, HIGH_FIRST_HEIGHT

    ; The middle segment starts at 140 nm, with a 100 nm shortcut.
    mov     ebx, HIGH_CLIMB
    imul    ebx
    shl     edx, SLOPE_BITS
    shr     eax, SLOPE_BITS
    mov     dx, ax
    add     edx, HIGH_MIDDLE
    pop     eax
    mov     ebx, g_vorOffset.distance
    cmp     edx, ebx
    jl      outside
    jmp     done

highDescent:
    cmp     g_vorOffset.height, VOR_CEILING
    jg      outside
    cmp     g_vorOffset.distance, HIGH_INNER
    jle     done
    push    eax
    mov     eax, g_vorOffset.height
    sub     eax, HIGH_SECOND_HEIGHT
    mov     ebx, HIGH_FALL
    imul    ebx
    shl     edx, SLOPE_BITS
    shr     eax, SLOPE_BITS
    mov     dx, ax
    add     edx, HIGH_PEAK
    pop     eax
    mov     ebx, g_vorOffset.distance
    cmp     edx, ebx
    jl      outside
    jmp     done

terminalRange:
    mov     ebx, g_vorOffset.distance
    cmp     ebx, TERMINAL_PEAK
    jg      outside
    cmp     g_vorOffset.height, TERMINAL_HEIGHT
    jg      terminalDescent
    cmp     ebx, TERMINAL_BASE
    jle     done
    push    eax
    mov     eax, g_vorOffset.height
    sub     eax, VOR_LOW_HEIGHT

    ; Interpolate above the 25 nm inner limit.
    mov     ebx, TERMINAL_RISE
    imul    ebx
    shl     edx, SLOPE_BITS
    shr     eax, SLOPE_BITS
    mov     dx, ax
    add     edx, TERMINAL_BASE
    pop     eax
    mov     ebx, g_vorOffset.distance
    cmp     edx, ebx
    jl      outside
    jmp     done

terminalDescent:
    cmp     g_vorOffset.height, TERMINAL_CEILING
    jg      outside
    push    eax
    mov     eax, g_vorOffset.height
    sub     eax, TERMINAL_HEIGHT
    mov     ebx, TERMINAL_FALL
    imul    ebx
    shl     edx, SLOPE_BITS
    shr     eax, SLOPE_BITS
    mov     dx, ax
    add     edx, TERMINAL_PEAK
    pop     eax
    mov     ebx, g_vorOffset.distance
    cmp     edx, ebx
    jl      outside
    jmp     done

lowRange:
    mov     ebx, g_vorOffset.distance
    cmp     ebx, LOW_PEAK
    jg      outside
    cmp     g_vorOffset.height, LOW_HEIGHT
    jg      lowDescent
    cmp     ebx, LOW_BASE
    jle     done
    push    eax
    mov     eax, g_vorOffset.height
    sub     eax, VOR_LOW_HEIGHT

    ; Interpolate above the 40 nm inner limit.
    mov     ebx, LOW_RISE
    imul    ebx
    shl     edx, SLOPE_BITS
    shr     eax, SLOPE_BITS
    mov     dx, ax
    add     edx, LOW_BASE
    pop     eax
    mov     ebx, g_vorOffset.distance
    cmp     edx, ebx
    jl      outside
    jmp     done

lowDescent:
    cmp     g_vorOffset.height, LOW_CEILING
    jg      outside
    push    eax
    mov     eax, g_vorOffset.height
    sub     eax, LOW_HEIGHT
    mov     ebx, LOW_FALL
    imul    ebx
    shl     edx, SLOPE_BITS
    shr     eax, SLOPE_BITS
    mov     dx, ax
    add     edx, LOW_PEAK
    pop     eax
    mov     ebx, g_vorOffset.distance
    cmp     edx, ebx
    jl      outside
    jmp     done

nearGround:
    mov     ebx, g_vorOffset.distance

    ; Within 3 nm accept any height. Otherwise require a minimum height and slope.
    cmp     ebx, GROUND_RANGE
    jle     done
    cmp     g_vorOffset.height, GROUND_HEIGHT
    jle     outside
    push    eax
    xor     eax, eax
    mov     edx, g_vorOffset.height
    div     ebx
    mov     edx, eax
    pop     eax
    cmp     edx, GROUND_RATIO
    jb      outside
    jmp     done

outside:
    xor     eax, eax

done:
    ret
LimitVorRange ENDP

; Limits a localizer to a wedge of about 3 degrees above the ground. EAX holds the
; signal.
; Uses g_stationOffset in meters. EAX returns the signal or zero. Carry is unspecified.
; FUNCTION: FE 0x20734f3b
LimitLocalizer PROC USES ebx esi edi
    LOCAL signal:DWORD

    mov     signal, eax
    cmp     g_stationOffset.distance, LOC_MAX_DISTANCE
    ja      outside
    cmp     g_stationOffset.height, LOC_MAX_HEIGHT
    ja      outside
    cmp     g_stationOffset.height, 0
    jb      outside

    ; The high half of the product gives the rise in meters.
    mov     eax, g_stationOffset.distance
    mov     ebx, LOC_SLOPE
    mul     ebx
    add     edx, LOC_UPPER_BIAS
    cmp     g_stationOffset.height, edx
    ja      outside

    ; Below the wedge, accept only distant aircraft high enough above the station.
    sub     edx, LOC_WIDTH
    cmp     edx, 0
    jl      inside
    cmp     g_stationOffset.height, edx
    jge     inside
    cmp     g_stationOffset.distance, LOC_FAR_DISTANCE
    jl      outside
    cmp     g_stationOffset.height, LOC_FAR_HEIGHT
    jl      outside

inside:
    mov     eax, signal
    jmp     done

outside:
    xor     eax, eax

done:
    ret
LimitLocalizer ENDP

; Compares the station in g_record with the result and moves g_recordPosition behind
; the record.
; Uses g_record and updates g_vorResult in place. No register result or carry status.
; FUNCTION: FE 0x20734fb9
ConsiderVorStation PROC
    LOCAL longitude:ANGL48
    LOCAL latitude:SIF48
    LOCAL meters:SIF48
    LOCAL direction:DWORD
    LOCAL signal:WORD

    mov     esi, OFFSET (VorRecord PTR g_record).position
    mov     bl, (VorRecord PTR g_record).range
    test    (VorRecord PTR g_record).flags, STATION_ILS
    je      decodePosition

    ; Scale the ILS range by about 3.5, truncating both intermediate products.
    add     bl, bl
    mov     al, ILS_RANGE_FACTOR
    mul     bl
    add     ax, ax
    mov     bl, ah

decodePosition:
    call    DecodeStationPosition
    call    ReadDmeData
    mov     ax, EXCLUDE_VOR
    test    (VorRecord PTR g_record).flags, STATION_ILS
    je      vorSignal
    push    ILS_SIGNAL
    call    GetStationSignal
    jmp     testSignal

vorSignal:
    push    VOR_SIGNAL
    call    GetStationSignal

testSignal:
    test    (VorRecord PTR g_record).flags, STATION_ILS
    je      testVor
    cmp     eax, MIN_ILS_SIGNAL
    jb      advance

    ; The first eligible ILS replaces a weak result even if the limit zeros AX.
    call    LimitLocalizer
    cmp     g_vorResult.signal, MIN_ILS_SIGNAL
    jb      storeResult
    or      ax, ax
    jne     conflict
    mov     ax, g_vorResult.signal
    jmp     advance

conflict:
    mov     edi, ImportTable.global.state
    mov     [edi].GLOBAL.loc_conflict, 1
    cmp     [edi].GLOBAL.loc_select, LOCALIZER_KEEP_FIRST
    je      advance
    ja      storeResult

    ; Find the eastward distance from this station to the previous result.
    mov     signal, ax
    xor     edx, edx
    lea     ebx, latitude
    mov     dx, (StationPosition PTR g_vorResult.position).longitudeFraction
    mov     eax, (StationPosition PTR g_vorResult.position).longitude
    sub     dx, g_stationPosition.longitudeFraction
    sbb     eax, g_stationPosition.longitude
    lea     ecx, meters
    mov     longitude.lo, dx
    mov     longitude.hi, eax
    mov     dx, g_stationPosition.latitudeFraction
    mov     eax, g_stationPosition.latitude
    mov     latitude.f, dx
    mov     latitude.i, eax
    lea     eax, longitude
    CALL_UTILITY longitudeToMeters, eax, ebx, ecx

    ; Use the same fixed-point scale for both legs of the bearing.
    mov     meters.pad, 0
    fild    QWORD PTR meters
    mov     dx, (StationPosition PTR g_vorResult.position).latitudeFraction
    mov     eax, (StationPosition PTR g_vorResult.position).latitude
    sub     dx, g_stationPosition.latitudeFraction
    sbb     eax, g_stationPosition.latitude
    push    eax
    push    dx
    push    WORD PTR 0
    fild    QWORD PTR [esp]
    add     esp, 8

    ; Convert atan2(east, north) to localizer direction units.
    fpatan
    fmul    g_angleScale
    fistp   direction
    mov     eax, direction
    test    eax, eax
    jns     haveBearing
    add     eax, FULL_CIRCLE

haveBearing:
    xor     edx, edx

    ; Take the absolute difference without wrapping at half a turn.
    mov     dx, (VorRecord PTR g_record).localizerDirection
    sub     eax, edx
    cdq
    xor     eax, edx
    sub     eax, edx
    mov     bx, signal
    mov     cx, g_vorResult.signal

    ; Prefer the stronger signal ahead of the localizer, the weaker one behind.
    cmp     eax, QUARTER_CIRCLE
    jae     compareSignals
    xchg    bx, cx

compareSignals:
    cmp     bx, cx
    ja      advance
    mov     ax, signal
    jmp     storeResult

testVor:
    cmp     eax, MIN_VOR_SIGNAL
    jb      advance
    sub     esp, 2
    push    [esi].StationPosition.range
    call    LimitVorRange
    cmp     ax, g_vorResult.signal
    jbe     advance

storeResult:
    ; Copy the decoded position up to the range, then the original station fields.
    mov     g_vorResult.signal, ax
    mov     edi, OFFSET g_vorResult
    mov     esi, OFFSET g_stationPosition
    mov     ecx, StationPosition.range / 2
    rep movsw
    mov     ax, (VorRecord PTR g_record).frequency
    mov     g_vorResult.frequency, ax
    mov     al, (VorRecord PTR g_record).flags
    mov     g_vorResult.flags, al
    xor     eax, eax
    mov     al, (VorRecord PTR g_record).range
    mov     g_vorResult.range, ax
    mov     edi, OFFSET g_vorResult.localizerDirection
    mov     esi, OFFSET (VorRecord PTR g_record).localizerDirection
    mov     ecx, VorResult.dmeFlags - VorResult.localizerDirection
    rep movsb
    mov     edi, OFFSET g_vorResult.dmeFlags
    mov     esi, OFFSET g_dmeData
    mov     ecx, SIZEOF g_dmeData
    rep movsb

advance:
    mov     eax, VOR_RECORD_SIZE
    test    (VorRecord PTR g_record).flags, STATION_ILS
    je      haveSize
    mov     eax, ILS_RECORD_SIZE

haveSize:
    add     g_recordPosition, eax
    ret
ConsiderVorStation ENDP

; Check the DME tag and mark in g_record. Clear the flags in g_dmeData on a miss,
; leaving the old coordinates in place. No register result or carry status.
; FUNCTION: FE 0x207351d6
ReadDmeData PROC USES esi
    mov     (DmeData PTR g_dmeData).flags, 0

    ; The optional record starts immediately after the station.
    mov     esi, VOR_RECORD_SIZE
    test    (VorRecord PTR g_record).flags, STATION_ILS
    je      testTag
    mov     esi, ILS_RECORD_SIZE

testTag:
    cmp     (DmeRecord PTR g_record[esi]).recordType, DME_RECORD_TYPE
    jne     done
    cmp     (DmeRecord PTR g_record[esi]).mark, DME_MARK
    jne     done

    add     esi, OFFSET (DmeRecord PTR g_record).flags
    lea     edi, g_dmeData
    mov     ecx, SIZEOF g_dmeData
    rep movsb

done:
    ret
ReadDmeData ENDP

; Index of a frequency in steps of 50 kHz from 108.00 MHz. The frequency is packed
; BCD without the hundreds of megahertz. BX holds it, AX returns the index.
; Also sets g_frequencyIndex. Carry is clear.
; FUNCTION: FE 0x2073521c
GetFrequencyIndex PROC
    LOCAL digitsPerPair:BYTE
    LOCAL stepSize:BYTE

    ; Retail saves the step here but uses the immediate value below.
    mov     digitsPerPair, 100
    mov     stepSize, VOR_FREQ_STEP

    xor     eax, eax
    xor     ecx, ecx
    xor     edx, edx
    mov     edx, ebx

    ; Pair the low nibbles with the rotated high nibbles for AAD.
    rol     dx, 4
    mov     al, bl
    mov     ah, dh
    and     ax, BCD_DIGITS
    aad
    mov     cx, ax

    mov     al, bh
    mov     ah, dl
    and     ax, BCD_DIGITS
    aad

    ; Combine the two decimal pairs in units of 10 kHz.
    mul     digitsPerPair
    add     ax, cx

    sub     ax, VOR_BASE_FREQ
    mov     bx, VOR_FREQ_STEP
    xor     edx, edx
    div     bx
    xor     ah, ah
    mov     g_frequencyIndex, al
    ret
GetFrequencyIndex ENDP
