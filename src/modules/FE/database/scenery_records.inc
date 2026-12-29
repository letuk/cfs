; ESI points to the file offset and ECX gives the byte count. Returns the type in AL
; and sets ZF at end of section. EBX receives the offset pointer. Carry is clear.
; FUNCTION: FE 0x207321f5
ReadSceneryRecord PROC
readRecord:
    push    ecx
    push    esi
    CALL_API file_position_set_abort, g_databaseFile, DWORD PTR [esi], POSITION_BEGINNING
    pop     esi
    pop     ecx
    push    ecx
    push    esi
    CALL_API file_read_abort, g_databaseFile, OFFSET g_record, ecx, OFFSET g_bytesRead
    pop     ebx
    push    ebx
    mov     al, g_record.recordType
    cmp     al, RECORD_REDIRECT
    clc
    jne     testRedirect

    ; A redirect is relative to the section. Retail seeks here and again on retry.
    mov     edx, g_record.redirect
    add     edx, g_sectionOffset
    mov     DWORD PTR [ebx], edx
    CALL_API file_position_set_abort, g_databaseFile, edx, POSITION_BEGINNING
    stc

    ; Carry distinguishes a redirect from an ordinary record.
testRedirect:
    pop     esi
    pop     ecx
    jb      readRecord
    cmp     al, RECORD_END
    ret
ReadSceneryRecord ENDP

; Read the band at g_bandPosition. Returns AL, ZF and CF as ReadSceneryRecord.
; FUNCTION: FE 0x207322b4
ReadLatitudeBand PROC
    mov     ecx, BAND_RECORD_SIZE
    mov     esi, OFFSET g_bandPosition
    jmp     ReadSceneryRecord
ReadLatitudeBand ENDP

; Read the band at g_scanBandPosition. Returns AL, ZF and CF as ReadSceneryRecord.
; FUNCTION: FE 0x207322c3
ReadScanLatitudeBand PROC
    mov     ecx, BAND_RECORD_SIZE
    mov     esi, OFFSET g_scanBandPosition
    jmp     ReadSceneryRecord
ReadScanLatitudeBand ENDP
