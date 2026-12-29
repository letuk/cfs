; Return the strongest matching beacon signal in EAX. Only the signal is cleared on a miss.
; FUNCTION: FE 0x20734250
FindNdbStation PROC USES ebx esi edi, frequency:DWORD, extension:DWORD, position:DWORD, output:DWORD
    LOCK_DATABASE
    mov     ax, WORD PTR frequency
    mov     g_stationFrequency, ax
    mov     al, BYTE PTR extension
    mov     g_ndbExtension, al
    mov     eax, position
    mov     g_searchPosition, eax
    call    BeginSearch
    mov     edx, STATION_SEARCH_RADIUS
    mov     edi, ImportTable.global.state
    lea     eax, [edi].GLOBAL.far_scan_bound
    push    eax
    push    edx
    push    g_searchPosition
    call    SetSearchBounds
    mov     g_ndbResult.signal, 0

dispatch:
    mov     ax, g_searchState
    or      ax, ax
    je      nextFile
    cmp     al, SEARCH_BANDS
    je      nextBand
    cmp     al, SEARCH_RECORDS
    je      nextStation
    xor     eax, eax

done:
    UNLOCK_DATABASE
    ret

    ; The caller receives the result without the last two identification bytes.
nextFile:
    call    NextSceneryFile
    jae     checkFile
    mov     esi, OFFSET g_ndbResult
    mov     edi, output
    mov     ecx, SIZEOF NdbResult - 2
    rep movsb
    mov     esi, OFFSET g_ndbResult
    movsx   eax, g_ndbResult.signal
    jmp     done

checkFile:
    call    FileInScanBounds
    jb      nextFile
    mov     eax, [esi].SceneryFile.ndbSection
    mov     g_sectionOffset, eax
    mov     g_bandPosition, eax
    or      eax, eax
    je      nextFile
    call    OpenSceneryFile
    mov     g_searchState, SEARCH_BANDS
    jmp     dispatch

    ; The offset of the first station is relative to the section.
nextBand:
    call    ReadLatitudeBand
    je      closeFile
    call    SkipLatitudeBand
    jb      nextBand
    mov     eax, g_record.latitudeBand.sectionOffset
    add     eax, g_sectionOffset
    mov     g_recordPosition, eax
    mov     g_searchState, SEARCH_RECORDS
    jmp     dispatch

closeFile:
    call    CloseDatabaseFile
    mov     g_searchState, SEARCH_BEGIN
    jmp     dispatch

    ; Match both parts of the frequency before testing the packed coordinates.
nextStation:
    mov     ecx, SIZEOF NdbRecord
    mov     esi, OFFSET g_recordPosition
    call    ReadSceneryRecord
    je      endBand
    add     g_recordPosition, SIZEOF NdbRecord
    mov     ax, g_stationFrequency
    cmp     ax, (NdbRecord PTR g_record).frequency
    jne     nextStation
    mov     al, g_ndbExtension
    cmp     al, (NdbRecord PTR g_record).extension
    jne     nextStation
    mov     edi, ImportTable.global.state
    lea     esi, [edi].GLOBAL.far_scan_bound
    mov     edi, OFFSET (NdbRecord PTR g_record).position
    call    Point24InBounds
    jb      nextStation
    call    ConsiderNdbStation
    jmp     nextStation

endBand:
    add     g_bandPosition, BAND_RECORD_SIZE
    mov     g_searchState, SEARCH_BANDS
    jmp     dispatch
FindNdbStation ENDP

; Evaluate the NDB in g_record. Update g_ndbResult on a stronger signal.
; CF reflects the last comparison or the copy setup.
; FUNCTION: FE 0x20734401
ConsiderNdbStation PROC
    mov     esi, OFFSET (NdbRecord PTR g_record).position
    mov     bl, (NdbRecord PTR g_record).range
    call    DecodeStationPosition
    mov     ax, NDB_EXCLUSION_FLAG
    push    0
    call    GetStationSignal
    cmp     eax, MIN_STATION_SIGNAL
    jb      done
    cmp     ax, g_ndbResult.signal
    jle     done
    mov     g_ndbResult.signal, ax

    ; Copy the three packed coordinates and identification around the signal word.
    mov     esi, OFFSET g_stationPosition
    mov     edi, OFFSET g_ndbResult
    mov     ecx, NdbResult.signal / 2
    rep movsw
    mov     esi, OFFSET (NdbRecord PTR g_record).identification
    mov     edi, OFFSET g_ndbResult.identification
    mov     ecx, NDB_IDENT_SIZE
    rep movsb

done:
    ret
ConsiderNdbStation ENDP

; ESI points to the packed source and BL gives the range in units of 2048 meters.
; Returns ESI at g_stationPosition. CF comes from stack restoration.
; FUNCTION: FE 0x20734456
DecodeStationPosition PROC
    LOCAL position:LATLONALT

    xor     bh, bh
    mov     g_stationPosition.range, bx
    lea     edx, position
    CALL_UTILITY convertPosition24, esi, edx

    ; Strip the leading padding word from each coordinate.
    mov     ax, position.lat.f
    mov     g_stationPosition.latitudeFraction, ax
    mov     eax, position.lat.i
    mov     g_stationPosition.latitude, eax
    mov     ax, position.lon.lo
    mov     g_stationPosition.longitudeFraction, ax
    mov     eax, position.lon.hi
    mov     g_stationPosition.longitude, eax
    mov     ax, position.alt.f
    mov     g_stationPosition.altitudeFraction, ax
    mov     eax, position.alt.i
    mov     g_stationPosition.altitude, eax
    mov     esi, OFFSET g_stationPosition
    ret
DecodeStationPosition ENDP
