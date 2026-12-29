; Zero ends the surface scan and releases the grid. A nonzero word ends record search.
; Both paths close the current file.
; FUNCTION: FE 0x2073474d
ResetSearches PROC USES ebx esi edi, recordsOnly:DWORD
    LOCK_DATABASE
    mov     ax, WORD PTR recordsOnly
    or      ax, ax
    jne     endRecords
    mov     g_scanState, SCAN_END
    call    ReleaseGrid
    jmp     closeFile

endRecords:
    mov     g_searchState, SEARCH_END

closeFile:
    call    CloseDatabaseFile
    UNLOCK_DATABASE
    ret
ResetSearches ENDP

; Modes 2 and 3 change the world set filter without disturbing the iterator or outputs.
; Mode 0 starts a search and 1 continues it. Return one for a record, zero at the end.
; The returned buffer is valid until the next database read.
; FUNCTION: FE 0x207347c9
NextSceneryRecord PROC USES ebx esi edi, next:DWORD, output:DWORD, recordSize:DWORD
    LOCK_DATABASE
    mov     ax, WORD PTR next
    or      ax, ax
    je      startSearch

    ; Decode the successive modes 1, 2 and 3.
    dec     ax
    je      dispatch
    dec     ax
    je      includeOptional
    dec     ax
    je      setFilter
    xor     eax, eax
    jmp     done

    ; Mode 2 sets the filter to one. Mode 3 leaves AX zero.
includeOptional:
    inc     ax

setFilter:
    mov     g_loadAllWorldSets, ax
    mov     eax, 1
    jmp     done

startSearch:
    call    BeginSearch

dispatch:
    mov     ax, g_searchState
    or      ax, ax
    je      nextFile
    cmp     al, SEARCH_BANDS
    je      nextBand
    cmp     al, SEARCH_RECORDS
    je      nextRecord

finishSearch:
    mov     g_searchState, SEARCH_END
    xor     eax, eax
    jmp     done

nextFile:
    call    NextSceneryFile
    jb      finishSearch
    call    FileInScanBounds
    jb      nextFile
    mov     eax, [esi].SceneryFile.recordSection
    mov     g_sectionOffset, eax
    mov     g_bandPosition, eax
    or      eax, eax
    je      nextFile
    call    OpenSceneryFile
    mov     g_searchState, SEARCH_BANDS
    jmp     dispatch

    ; Resolve the band offset against the start of the section.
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

    ; Advance past the whole record before checking its location.
nextRecord:
    mov     ecx, SIZEOF DynamicHeader
    mov     esi, OFFSET g_recordPosition
    call    ReadSceneryRecord
    je      endBand
    mov     eax, g_recordPosition
    mov     g_recordOffset, eax
    xor     eax, eax
    mov     al, (DynamicHeader PTR g_record).recordSize
    add     g_recordPosition, eax
    cmp     g_record.recordType, FIRST_BOUNDED_RECORD
    jae     checkBounds

    ; Subtract the 24-bit longitude from the high three bytes of each bound.
    mov     edi, ImportTable.global.state
    mov     ax, WORD PTR [edi].GLOBAL.far_scan_bound.E
    mov     dx, WORD PTR [edi].GLOBAL.far_scan_bound.E[2]
    sub     ah, (DynamicHeader PTR g_record).point.longitude
    sbb     dx, WORD PTR (DynamicHeader PTR g_record).point.longitude[1]
    js      nextRecord
    mov     ax, WORD PTR [edi].GLOBAL.far_scan_bound.W
    mov     dx, WORD PTR [edi].GLOBAL.far_scan_bound.W[2]
    sub     ah, (DynamicHeader PTR g_record).point.longitude
    sbb     dx, WORD PTR (DynamicHeader PTR g_record).point.longitude[1]
    jns     nextRecord

    ; Double the signed latitude. The west and south edges are open.
    mov     al, (DynamicHeader PTR g_record).point.latitudeHigh
    cbw
    shl     eax, 16
    mov     ax, (DynamicHeader PTR g_record).point.latitudeLow
    adc     eax, eax
    mov     edx, [edi].GLOBAL.far_scan_bound.N
    sub     edx, eax
    js      nextRecord
    mov     edx, [edi].GLOBAL.far_scan_bound.S
    sub     edx, eax
    jns     nextRecord
    jmp     readRecord

checkBounds:
    mov     ebx, OFFSET (DynamicHeader PTR g_record).bounds
    call    Bounds24InScanBounds
    jb      nextRecord

    ; Read the full record and return the actual byte count.
readRecord:
    CALL_API file_position_set_abort, g_databaseFile, g_recordOffset, POSITION_BEGINNING
    xor     ecx, ecx
    mov     cl, (DynamicHeader PTR g_record).recordSize
    CALL_API file_read_abort, g_databaseFile, OFFSET g_record, ecx, OFFSET g_bytesRead
    mov     esi, OFFSET g_record
    mov     ebx, output
    mov     [ebx], esi
    mov     ebx, recordSize
    mov     edx, g_bytesRead
    mov     [ebx], edx
    xor     eax, eax
    inc     eax
    jmp     done

endBand:
    add     g_bandPosition, BAND_RECORD_SIZE
    mov     g_searchState, SEARCH_BANDS
    jmp     dispatch

done:
    UNLOCK_DATABASE
    ret
NextSceneryRecord ENDP
