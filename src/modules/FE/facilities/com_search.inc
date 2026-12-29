; Return the best signal in EAX. On completion output receives the address of the
; shared station buffer even on a miss.
; FUNCTION: FE 0x207344c9
FindComStation PROC USES ebx esi edi, frequency:DWORD, position:DWORD, output:DWORD
    LOCK_DATABASE
    mov     ax, WORD PTR frequency
    mov     g_stationFrequency, ax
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
    mov     g_comSignal, 0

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

    ; The winning station shares g_record with the headers.
nextFile:
    call    NextSceneryFile
    jae     checkFile
    mov     eax, OFFSET g_record.payload[COM_RESULT_OFFSET]
    mov     ebx, output
    mov     [ebx], eax
    xor     eax, eax
    mov     eax, g_comSignal
    jmp     done

checkFile:
    call    FileInScanBounds
    jb      nextFile
    mov     eax, [esi].SceneryFile.comStationSection
    mov     g_sectionOffset, eax
    mov     g_bandPosition, eax
    or      eax, eax
    je      nextFile
    call    OpenSceneryFile
    mov     g_searchState, SEARCH_BANDS
    jmp     dispatch

    ; The band offset is relative to the section.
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

    ; Save the start for a full read and advance by the variable record size.
nextStation:
    mov     ecx, SIZEOF ComHeader
    mov     esi, OFFSET g_recordPosition
    call    ReadSceneryRecord
    je      endBand
    mov     eax, g_recordPosition
    mov     g_recordOffset, eax
    xor     eax, eax
    mov     ax, (ComHeader PTR g_record).recordSize
    add     g_recordPosition, eax
    mov     ax, (ComHeader PTR g_record).frequency
    cmp     ax, g_stationFrequency
    jne     nextStation

    ; Expand the 24-bit longitude. The east edge is inclusive and the west edge open.
    mov     edi, ImportTable.global.state
    mov     eax, [edi].GLOBAL.far_scan_bound.E
    xor     edx, edx
    mov     dx, WORD PTR (ComHeader PTR g_record).longitude[1]
    shl     edx, 16
    mov     dh, (ComHeader PTR g_record).longitude
    sub     eax, edx
    js      nextStation
    mov     eax, [edi].GLOBAL.far_scan_bound.W
    xor     edx, edx
    mov     dx, WORD PTR (ComHeader PTR g_record).longitude[1]
    shl     edx, 16
    mov     dh, (ComHeader PTR g_record).longitude
    sub     eax, edx
    jns     nextStation
    call    ConsiderComStation
    jmp     nextStation

endBand:
    add     g_bandPosition, BAND_RECORD_SIZE
    mov     g_searchState, SEARCH_BANDS
    jmp     dispatch
FindComStation ENDP

; Evaluate the COM header in g_record. A stronger signal replaces the saved record.
; The converter takes the range and the low size byte as altitude. CF is incidental.
; FUNCTION: FE 0x2073468f
ConsiderComStation PROC
    mov     esi, OFFSET (ComHeader PTR g_record).latitude
    mov     bl, (ComHeader PTR g_record).range
    call    DecodeStationPosition
    mov     ax, COM_EXCLUSION_FLAG
    push    0
    call    GetStationSignal
    cmp     eax, MIN_STATION_SIGNAL
    jb      done
    cmp     eax, g_comSignal
    jbe     done
    mov     g_comSignal, eax

    ; Read the full record at the saved offset.
    CALL_API file_position_set_abort, g_databaseFile, g_recordOffset, POSITION_BEGINNING
    xor     ecx, ecx
    mov     cx, (ComHeader PTR g_record).recordSize
    CALL_API file_read_abort, g_databaseFile, OFFSET g_record.payload[COM_RESULT_OFFSET], ecx, \
        OFFSET g_bytesRead

done:
    ret
ConsiderComStation ENDP

; EAX holds the offset.
; Initialize the live and saved section offsets and band cursor. EAX and CF are preserved.
; FUNCTION: FE 0x20734731
SetScanSection PROC
    mov     g_sectionOffset, eax
    mov     g_scanBandPosition, eax
    mov     g_scanSectionOffset, eax
    ret
SetScanSection ENDP

; Advance past the object in g_record. EAX returns its total size, CX its header size.
; CF reports a wrap in the file position.
; FUNCTION: FE 0x20734741
SkipObject PROC
    call    GetObjectSize
    add     g_objectPosition, eax
    ret
SkipObject ENDP
