; Returns the next group of facilities from all scenery files. The record starts
; with the values for BeginFacilityGroup. UpdateDatabase restarts the search.
; The returned size counts only the data.
; FUNCTION: FE 0x2073563f
NextFacilityGroup PROC USES ebx esi edi, output:DWORD, recordSize:DWORD
    LOCK_DATABASE

dispatch:
    mov     ax, g_searchState
    or      ax, ax
    je      nextFile
    cmp     al, SEARCH_SECTION
    je      readGroup

finished:
    mov     g_searchState, SEARCH_DONE
    xor     eax, eax

done:
    UNLOCK_DATABASE
    ret

nextFile:
    call    NextSceneryFile
    jb      finished
    mov     eax, [esi].SceneryFile.facilitySection
    mov     g_sectionOffset, eax
    mov     g_facilityGroupPosition, eax
    or      eax, eax
    je      closeFile
    call    OpenSceneryFile
    mov     g_searchState, SEARCH_SECTION
    jmp     dispatch

readGroup:
    ; Keep the group cursor separate from the cursor used by NextFacility.
    mov     ecx, SIZEOF FacilityGroupHeader
    mov     esi, OFFSET g_facilityGroupPosition
    call    ReadSceneryRecord
    je      closeFile
    add     g_facilityGroupPosition, SIZEOF FacilityGroupHeader
    CALL_API file_position_set_abort, g_databaseFile, \
        g_facilityGroupPosition, POSITION_BEGINNING

    xor     ecx, ecx
    mov     cx, (FacilityGroupHeader PTR g_record).byteCount
    sub     ecx, SIZEOF FacilityGroupHeader
    push    ecx
    CALL_API file_read_abort, g_databaseFile, \
        OFFSET (FacilityGroup PTR g_record).data, ecx, OFFSET g_bytesRead

    ; Replace the disk header with the area, file and absolute position.
    mov     eax, g_sectionOffset
    add     eax, (FacilityGroupHeader PTR g_record).facilities
    mov     (FacilityGroup PTR g_record).facilities, eax
    mov     eax, g_areaIndex
    mov     (FacilityGroup PTR g_record).area, eax
    mov     eax, g_fileIndex
    mov     (FacilityGroup PTR g_record).file, eax

    pop     ecx
    add     g_facilityGroupPosition, ecx

    mov     esi, OFFSET g_record
    mov     ebx, output
    mov     [ebx], esi
    mov     ebx, recordSize
    mov     ecx, g_bytesRead
    mov     [ebx], ecx
    xor     eax, eax
    inc     eax
    jmp     done

closeFile:
    call    CloseDatabaseFile
    mov     g_searchState, SEARCH_FILES
    jmp     dispatch
NextFacilityGroup ENDP

; Selects the group whose facilities NextFacility returns.
; FUNCTION: FE 0x207357ca
BeginFacilityGroup PROC USES ebx esi edi, position:DWORD, area:DWORD, file:DWORD
    LOCK_DATABASE
    mov     eax, position
    mov     g_recordPosition, eax
    call    BeginSearch
    mov     eax, area
    mov     g_areaIndex, eax
    mov     eax, file
    mov     g_fileIndex, eax
    UNLOCK_DATABASE
    ret
BeginFacilityGroup ENDP

; Return the next facility in the selected group. EAX is one on success, zero at end.
; FUNCTION: FE 0x2073583c
NextFacility PROC USES ebx esi edi, output:DWORD, recordSize:DWORD
    LOCK_DATABASE

dispatch:
    mov     ax, g_searchState
    or      ax, ax
    je      openFile
    cmp     al, SEARCH_FACILITIES
    je      readHeader
    mov     g_searchState, SEARCH_DONE
    xor     eax, eax

done:
    UNLOCK_DATABASE
    ret

openFile:
    call    OpenSceneryFile
    mov     g_searchState, SEARCH_FACILITIES
    jmp     dispatch

readHeader:
    ; Read ahead to check the type, then return only the bytes after the header.
    mov     ecx, FACILITY_LOOKAHEAD
    mov     esi, OFFSET g_recordPosition
    call    ReadSceneryRecord
    je      closeFile
    add     g_recordPosition, SIZEOF FacilityHeader
    CALL_API file_position_set_abort, g_databaseFile, g_recordPosition, POSITION_BEGINNING

    ; The count on disk includes the type and length.
    movzx   ecx, (FacilityHeader PTR g_record).byteCount
    sub     ecx, SIZEOF FacilityHeader
    push    ecx
    CALL_API file_read_abort, g_databaseFile, OFFSET g_record, ecx, OFFSET g_bytesRead

    pop     ecx
    add     g_recordPosition, ecx
    mov     esi, OFFSET g_record
    mov     ebx, output
    mov     [ebx], esi
    mov     ebx, recordSize
    mov     ecx, g_bytesRead
    mov     [ebx], ecx
    xor     eax, eax
    inc     eax
    jmp     done

closeFile:
    call    CloseDatabaseFile
    mov     g_searchState, SEARCH_DONE
    jmp     dispatch
NextFacility ENDP
