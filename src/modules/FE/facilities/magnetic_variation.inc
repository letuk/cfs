; Return the signed sample from the highest priority grid, or zero if none.
; FUNCTION: FE 0x20735269
GetMagneticVariation PROC USES ebx esi edi, position:DWORD
    LOCK_DATABASE
    mov     eax, position
    mov     g_searchPosition, eax
    xor     eax, eax
    mov     g_variationPriority, eax
    mov     g_variation, ax
    call    BeginSearch

nextFile:
    call    NextSceneryFile
    jae     readHeader
    movsx   eax, g_variation
    UNLOCK_DATABASE
    ret

readHeader:
    mov     eax, [esi].SceneryFile.variationSection
    mov     g_recordOffset, eax
    or      eax, eax
    je      nextFile
    call    OpenSceneryFile
    CALL_API file_position_set_abort, g_databaseFile, g_recordOffset, POSITION_BEGINNING
    CALL_API file_read_abort, g_databaseFile, OFFSET g_record, \
        SIZEOF VariationHeader, OFFSET g_bytesRead

    ; Later files win ties.
    mov     eax, (VariationHeader PTR g_record).priority
    cmp     g_variationPriority, eax
    jg      closeFile
    mov     g_variationPriority, eax
    call    ReadVariationSample
    mov     g_variation, ax

closeFile:
    call    CloseDatabaseFile
    jmp     nextFile
GetMagneticVariation ENDP

; DX:AX arithmetic wraps at 32 bits. Retail's DIV faults if the quotient
; exceeds 16 bits, which happens within 200 m of the north pole. The exception
; filter of COMBATFS.EXE then continues with the largest quotient.
; The sample replaces the column count in the record buffer.
; Uses g_searchPosition and the header in g_record. EAX returns the unsigned
; sample. Advances g_recordOffset to its file position. Carry is unspecified.
; FUNCTION: FE 0x2073538b
ReadVariationSample PROC
    mov     esi, g_searchPosition
    mov     ax, (WordPair PTR [esi].LATLONALT.lat.i).lowPart
    mov     dx, (WordPair PTR [esi].LATLONALT.lat.i).highPart

    ; Measure latitude from the south pole and scale by 128.
    add     ax, LOWWORD SOUTH_POLE_BIAS
    adc     dx, HIGHWORD SOUTH_POLE_BIAS
    add     ax, ax
    adc     dx, dx
    add     ax, ax
    adc     dx, dx
    add     ax, ax
    adc     dx, dx
    add     ax, ax
    adc     dx, dx
    add     ax, ax
    adc     dx, dx
    add     ax, ax
    adc     dx, dx
    add     ax, ax
    adc     dx, dx
    div     g_latitudeDivisor

    ; Round to the nearest row, including both poles.
    mov     cx, (VariationHeader PTR g_record).rows
    dec     cx
    mul     cx
    add     ax, GRID_ROUND
    adc     dx, 0
    mov     di, dx

    ; Round the longitude to a column and wrap at the meridian.
    mov     ax, (WordPair PTR [esi].LATLONALT.lon.hi).highPart
    mul     (VariationHeader PTR g_record).columns
    add     ax, GRID_ROUND
    adc     dx, 0
    cmp     dx, (VariationHeader PTR g_record).columns
    jl      haveColumn
    xor     dx, dx

haveColumn:
    ; Skip the header and index the words by column * rows + row.
    mov     ax, (VariationHeader PTR g_record).rows
    mul     dx
    add     ax, di
    adc     dx, 0
    add     ax, ax
    adc     dx, dx
    add     ax, SIZEOF VariationHeader
    adc     dx, 0

    add     (WordPair PTR g_recordOffset).lowPart, ax
    adc     (WordPair PTR g_recordOffset).highPart, dx
    CALL_API file_position_set_abort, g_databaseFile, g_recordOffset, POSITION_BEGINNING
    CALL_API file_read_abort, g_databaseFile, OFFSET g_record, SIZEOF WORD, OFFSET g_bytesRead
    movzx   eax, (VariationHeader PTR g_record).columns
    ret
ReadVariationSample ENDP
