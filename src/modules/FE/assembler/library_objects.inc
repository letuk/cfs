; Reads the data of a library object. If the buffer is too small the result is -1 and
; size receives the needed capacity. In mode 1 of GLOBAL::fe_mode the file stays open
; then, and a second call with next set reads the object without a new search.
; FUNCTION: FE 0x20735982
ReadLibraryObject PROC USES ebx esi edi, id:DWORD, buffer:DWORD, \
    next:DWORD, capacity:DWORD, recordSize:DWORD
    LOCK_DATABASE
    mov     ax, WORD PTR next
    or      ax, ax
    jne     dispatch
    call    BeginSearch

dispatch:
    mov     ax, g_searchState
    or      ax, ax
    je      nextFile
    cmp     al, SEARCH_SECTION
    je      readEntry
    cmp     al, SEARCH_RECORDS
    je      readHeader
    xor     eax, eax

done:
    UNLOCK_DATABASE
    ret

nextFile:
    call    NextSceneryFile
    jae     checkRange
    xor     eax, eax
    jmp     done

checkRange:
    ; The file index stores only the first eight bytes of each endpoint.
    mov     ebx, id
    mov     edi, SceneryFile.firstLibraryId
    add     edi, esi
    mov     eax, [ebx].GUID.Data1
    sub     eax, [edi].GUID.Data1
    mov     edx, DWORD PTR [ebx].GUID.Data2
    sbb     edx, DWORD PTR [edi].GUID.Data2
    js      nextFile
    mov     edi, SceneryFile.lastLibraryId
    add     edi, esi
    mov     eax, [edi].GUID.Data1
    sub     eax, [ebx].GUID.Data1
    mov     edx, DWORD PTR [edi].GUID.Data2
    sbb     edx, DWORD PTR [ebx].GUID.Data2
    js      nextFile
    mov     eax, [esi].SceneryFile.librarySection
    mov     g_sectionOffset, eax
    mov     g_recordPosition, eax
    call    OpenSceneryFile
    mov     g_searchState, SEARCH_SECTION
    jmp     dispatch

readEntry:
    CALL_API file_position_set_abort, g_databaseFile, g_recordPosition, POSITION_BEGINNING
    CALL_API file_read_abort, g_databaseFile, OFFSET g_record, \
        SIZEOF LibraryEntry, OFFSET g_bytesRead
    add     g_recordPosition, SIZEOF LibraryEntry
    mov     ecx, (LibraryEntry PTR g_record).sectionOffset
    or      ecx, ecx
    je      closeFile
    mov     ebx, id

    ; Subtract the full IDs, but test only the high dword of the difference.
    mov     eax, (LibraryEntry PTR g_record).id.Data1
    sub     eax, [ebx].GUID.Data1
    mov     edx, DWORD PTR (LibraryEntry PTR g_record).id.Data2
    sbb     edx, DWORD PTR [ebx].GUID.Data2
    mov     eax, DWORD PTR (LibraryEntry PTR g_record).id.Data4
    sbb     eax, DWORD PTR [ebx].GUID.Data4
    mov     edx, DWORD PTR (LibraryEntry PTR g_record).id.Data4+4
    sbb     edx, DWORD PTR [ebx].GUID.Data4+4
    jne     readEntry
    add     ecx, g_sectionOffset
    mov     g_recordPosition, ecx
    mov     g_searchState, SEARCH_RECORDS
    jmp     readHeader

closeFile:
    call    CloseDatabaseFile
    mov     g_searchState, SEARCH_FILES
    jmp     dispatch

readHeader:
    CALL_API file_position_set_abort, g_databaseFile, g_recordPosition, POSITION_BEGINNING
    CALL_API file_read_abort, g_databaseFile, OFFSET g_record, \
        LibraryObjectHeader.objectName, OFFSET g_bytesRead

    ; Check the full size against the caller's capacity.
    mov     eax, (LibraryObjectHeader PTR g_record).dataSize
    cmp     eax, capacity
    jbe     readData
    mov     ebx, recordSize
    or      ebx, ebx
    je      checkMode
    mov     [ebx], eax

checkMode:
    mov     edi, ImportTable.global.state
    test    [edi].GLOBAL.fe_mode, FE_RETRY_READ
    jne     tooSmall
    call    CloseDatabaseFile

tooSmall:
    xor     eax, eax
    dec     eax
    jmp     done

readData:
    mov     ecx, (LibraryObjectHeader PTR g_record).dataOffset
    add     g_recordPosition, ecx
    push    eax
    CALL_API file_position_set_abort, g_databaseFile, g_recordPosition, POSITION_BEGINNING
    pop     eax
    xor     ecx, ecx

    ; The actual read uses only the low word of the size.
    mov     cx, ax
    CALL_API file_read_abort, g_databaseFile, buffer, ecx, OFFSET g_bytesRead
    call    CloseDatabaseFile
    mov     ebx, recordSize
    mov     eax, g_bytesRead
    mov     [ebx], eax
    mov     eax, 1
    jmp     done
ReadLibraryObject ENDP

; Reads the header of the next library object of all scenery files.
; FUNCTION: FE 0x20735c56
NextLibraryObject PROC USES ebx esi edi, header:DWORD, restart:DWORD
    LOCAL objectPosition:DWORD

    LOCK_DATABASE
    cmp     restart, 0
    je      readEntry
    call    BeginSearch

nextFile:
    call    NextSceneryFile
    jb      endOfFiles
    mov     eax, [esi].SceneryFile.librarySection
    or      eax, eax
    je      nextFile
    mov     g_sectionOffset, eax
    mov     g_recordPosition, eax
    call    OpenSceneryFile
    mov     g_searchState, SEARCH_SECTION

readEntry:
    cmp     g_searchState, SEARCH_SECTION
    jne     invalidState
    CALL_API file_position_set_abort, g_databaseFile, g_recordPosition, POSITION_BEGINNING
    CALL_API file_read_abort, g_databaseFile, OFFSET g_record, \
        SIZEOF LibraryEntry, OFFSET g_bytesRead
    add     g_recordPosition, SIZEOF LibraryEntry
    mov     ecx, (LibraryEntry PTR g_record).sectionOffset
    or      ecx, ecx
    je      closeFile
    add     ecx, g_sectionOffset

    ; Keep the directory cursor on the next entry.
    mov     objectPosition, ecx
    CALL_API file_position_set_abort, g_databaseFile, objectPosition, POSITION_BEGINNING
    CALL_API file_read_abort, g_databaseFile, header, SIZEOF LibraryObjectHeader, 0

    ; Terminate the name at the start of the object data.
    mov     eax, header
    add     eax, [eax].LibraryObjectHeader.dataOffset
    mov     BYTE PTR [eax], 0
    mov     eax, 1
    jmp     done

closeFile:
    call    CloseDatabaseFile
    mov     g_searchState, SEARCH_FILES
    jmp     nextFile

endOfFiles:
    mov     eax, 0
    jmp     done

invalidState:
    mov     eax, 0

done:
    UNLOCK_DATABASE
    ret
NextLibraryObject ENDP
