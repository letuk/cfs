; Reads size bytes behind the header in g_record, the file position is still there.
; ECX holds the size.
; FUNCTION: FE 0x20735e09
ReadComArea PROC buffer:DWORD
    add     g_recordOffset, SIZEOF ComArea
    CALL_API file_read_abort, g_databaseFile, buffer, ecx, OFFSET g_bytesRead
    ret
ReadComArea ENDP

; Advance g_recordPosition by the header and signed data length in g_record.
; EAX returns the total length. Carry is set on offset wrap.
; FUNCTION: FE 0x20735e4b
SkipComArea PROC
    movsx   eax, (ComArea PTR g_record).byteCount
    add     eax, SIZEOF ComArea
    add     g_recordPosition, eax
    ret
SkipComArea ENDP

; Test the area in g_record against the far scan bounds. Carry set means outside.
; FUNCTION: FE 0x20735e5c
ComAreaInScanBounds PROC
    mov     edi, ImportTable.global.state

    ; Latitudes are signed in units of 512 meters.
    mov     ax, (ComArea PTR g_record).south
    cwde
    shl     eax, LATITUDE_SHIFT
    sub     eax, [edi].GLOBAL.far_scan_bound.N
    js      testNorth

outside:
    stc
    ret

testNorth:
    mov     ax, (ComArea PTR g_record).north
    cwde
    shl     eax, LATITUDE_SHIFT
    sub     eax, [edi].GLOBAL.far_scan_bound.S
    js      outside

    ; Longitudes supply the high word of a full turn.
    mov     ax, (ComArea PTR g_record).west
    shl     eax, LONGITUDE_SHIFT
    sub     eax, [edi].GLOBAL.far_scan_bound.E
    jns     outside
    mov     ax, (ComArea PTR g_record).east
    shl     eax, LONGITUDE_SHIFT
    sub     eax, [edi].GLOBAL.far_scan_bound.W
    js      outside
    clc
    ret
ComAreaInScanBounds ENDP

; Reads the data of the next communication area in the scan bounds. Mode 0 starts a
; search and mode 1 continues it, any other mode continues with the second record
; type. If the buffer is too small the result is -1 and required receives the size.
; In mode 1 of GLOBAL::fe_mode the same area is returned again then.
;
; Retail forgets to pass the buffer when it is too small: it reads the data to the
; address in the caller's EDI and returns with shifted registers. No caller is known.
; FUNCTION: FE 0x20735eac
NextComArea PROC USES ebx esi edi, mode:DWORD, buffer:DWORD, capacity:DWORD, required:DWORD
    LOCK_DATABASE
    mov     ax, WORD PTR mode
    mov     bl, COM_AREA_FIRST
    cmp     ax, 1
    jbe     selectType
    mov     bl, COM_AREA_SECOND

selectType:
    mov     g_comAreaType, bl
    or      ax, ax
    jne     dispatch
    call    BeginSearch

dispatch:
    mov     ax, g_searchState
    or      ax, ax
    je      nextFile
    cmp     al, SEARCH_SECTION
    je      readBand
    cmp     al, SEARCH_RECORDS
    je      readHeader

finished:
    mov     g_searchState, SEARCH_DONE
    xor     eax, eax

done:
    UNLOCK_DATABASE
    ret

nextFile:
    call    NextSceneryFile
    jb      finished
    call    FileInScanBounds
    jb      nextFile
    mov     eax, [esi].SceneryFile.comSection
    mov     g_sectionOffset, eax
    mov     g_bandPosition, eax
    or      eax, eax
    je      nextFile
    call    OpenSceneryFile
    mov     g_searchState, SEARCH_SECTION
    jmp     dispatch

readBand:
    call    ReadLatitudeBand
    je      closeFile

    ; A skipped band already advances the band cursor.
    call    SkipLatitudeBand
    jb      readBand
    mov     eax, g_record.latitudeBand.sectionOffset
    add     eax, g_sectionOffset
    mov     g_recordPosition, eax
    mov     g_searchState, SEARCH_RECORDS
    jmp     dispatch

closeFile:
    call    CloseDatabaseFile
    mov     g_searchState, SEARCH_FILES
    jmp     dispatch

readHeader:
    mov     ecx, SIZEOF ComArea
    mov     esi, OFFSET g_recordPosition
    call    ReadSceneryRecord
    je      nextBand
    push    eax

    ; Save the header position before advancing the record cursor.
    mov     eax, g_recordPosition
    mov     g_recordOffset, eax
    pop     eax
    cmp     al, g_comAreaType
    jne     skipArea
    call    ComAreaInScanBounds
    jae     checkSize

skipArea:
    call    SkipComArea
    jmp     readHeader

checkSize:
    xor     ebx, ebx
    mov     eax, capacity
    mov     ecx, eax
    mov     bx, (ComArea PTR g_record).byteCount
    sub     eax, ebx
    jae     readData

    ; The short-buffer path omits the push of buffer. See above.
    call    ReadComArea
    mov     edi, ImportTable.global.state
    test    [edi].GLOBAL.fe_mode, FE_RETRY_READ
    jne     reportSize
    call    SkipComArea

reportSize:
    movzx   eax, (ComArea PTR g_record).byteCount
    mov     ebx, required
    mov     [ebx], eax
    call    CloseDatabaseFile
    xor     eax, eax
    dec     eax
    jmp     done

readData:
    call    SkipComArea

    ; Read the entire area into the supplied buffer.
    movsx   ecx, (ComArea PTR g_record).byteCount
    push    buffer
    call    ReadComArea
    call    CloseDatabaseFile
    xor     eax, eax
    inc     eax
    jmp     done

nextBand:
    add     g_bandPosition, BAND_HEADER_SIZE
    mov     g_searchState, SEARCH_SECTION
    jmp     dispatch
NextComArea ENDP
