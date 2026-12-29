; Advance the indices, skipping empty areas. CF set at end of list. On success
; CF is clear, EDI points to the area and ESI to the file.
; FUNCTION: FE 0x20733412
NextSceneryFile PROC
    mov     eax, g_areaIndex
    cmp     eax, g_areaCount
    jae     noFile
    mov     ebx, SIZEOF SceneryArea
    mul     ebx
    mov     edi, eax
    add     edi, g_areas
    inc     g_fileIndex

checkCount:
    mov     esi, [edi].SceneryArea.fileCount
    cmp     g_fileIndex, esi
    jae     nextArea
    mov     esi, [edi].SceneryArea.files
    jmp     selectFile

nextArea:
    mov     esi, g_areaCount
    inc     g_areaIndex
    cmp     g_areaIndex, esi
    je      noFile
    mov     g_fileIndex, 0
    add     edi, SIZEOF SceneryArea
    jmp     checkCount
NextSceneryFile ENDP

; Select by the current indices. Returns EDI, ESI and CF as NextSceneryFile.
; FUNCTION: FE 0x2073346a
SelectSceneryFile PROC
    mov     eax, g_areaIndex
    cmp     eax, g_areaCount
    jae     noFile
    mov     ebx, SIZEOF SceneryArea
    mul     ebx
    mov     edi, eax
    add     edi, g_areas
    mov     eax, [edi].SceneryArea.fileCount
    mov     esi, [edi].SceneryArea.files
    cmp     g_fileIndex, eax
    jae     noFile

    ; Shared entry with EDI at the area and ESI at its file array.
selectFile::
    mov     eax, SIZEOF SceneryFile
    mul     g_fileIndex
    add     esi, eax
    mov     g_currentArea, edi
    mov     g_currentFile, esi
    mov     eax, [edi].SceneryArea.path
    mov     g_currentAreaPath, eax
    clc
    ret

noFile::
    stc
    ret
SelectSceneryFile ENDP

; Reads the head of a scenery file and adds it to an area. The result is 0 if the
; area is unknown or inactive or if the file belongs to another world set.
; EAX is one on success. Preserve the open file across this temporary read.
; FUNCTION: FE 0x207334b8
AddSceneryFile PROC USES ebx esi edi, area:DWORD, fileName:DWORD
    LOCAL previousFile:DWORD
    LOCAL newFile:PTR SceneryFile
    LOCAL areaEntry:PTR SceneryArea

    LOCK_DATABASE
    mov     eax, g_databaseFile
    mov     previousFile, eax

    ; Reject inactive slots before opening the file.
    mov     ebx, area
    cmp     ebx, g_areaCount
    jae     failed
    mov     eax, SIZEOF SceneryArea
    mul     ebx
    add     eax, g_areas
    mov     areaEntry, eax
    mov     ebx, [eax].SceneryArea.path
    or      ebx, ebx
    je      failed
    CALL_API file_path_make, OFFSET g_path, 0, [eax].SceneryArea.path, OFFSET g_sceneryDirectory
    CALL_API file_path_make, OFFSET g_path, 0, OFFSET g_path, fileName
    CALL_API file_open_abort, OFFSET g_databaseFile, OFFSET g_path, TYPE_BGL, OPEN_READ
    CALL_API file_read_abort, g_databaseFile, OFFSET g_record, SIZEOF SceneryHeader, \
        OFFSET g_bytesRead

    ; The header overlays g_record. The world set list ends with a zero word.
    mov     ax, (SceneryHeader PTR g_record).worldSet
    mov     edi, ImportTable.global.state
    lea     ebx, [edi].GLOBAL.world_set_id

checkWorldSet:
    mov     cx, WORD PTR [ebx]
    or      cx, cx
    je      rejectFile
    cmp     ax, cx
    je      checkOptional
    add     bx, SIZEOF WORD
    jmp     checkWorldSet

checkOptional:
    cmp     g_loadAllWorldSets, 0
    jne     allocateFiles
    cmp     ax, FIRST_OPTIONAL_WORLD_SET
    jb      allocateFiles
    cmp     ax, LAST_OPTIONAL_WORLD_SET + 1
    jb      rejectFile

    ; Allocate five entries at a time. ESI holds a byte offset until the list is stable.
allocateFiles:
    mov     edi, areaEntry
    cmp     [edi].SceneryArea.files, 0
    jne     checkCapacity
    lea     ebx, [edi].SceneryArea.files
    CALL_API memory_alloc, 1, FILE_GROWTH, ebx, 1
    mov     [edi].SceneryArea.filesSize, FILE_GROWTH

checkCapacity:
    mov     eax, SIZEOF SceneryFile
    mul     [edi].SceneryArea.fileCount
    mov     esi, eax
    cmp     eax, [edi].SceneryArea.filesSize
    jb      appendFile
    mov     ebx, [edi].SceneryArea.filesSize
    add     ebx, FILE_GROWTH
    mov     [edi].SceneryArea.filesSize, ebx
    lea     eax, [edi].SceneryArea.files
    CALL_API memory_realloc, 1, ebx, eax
    mov     eax, [edi].SceneryArea.files
    add     eax, [edi].SceneryArea.filesSize
    sub     eax, FILE_GROWTH
    CALL_API memory_set, eax, 0, FILE_GROWTH

    ; Copy the section directory and, if marked, the facility name index.
appendFile:
    add     esi, [edi].SceneryArea.files
    inc     [edi].SceneryArea.fileCount
    mov     newFile, esi
    lea     eax, [esi].SceneryFile.fileName
    CALL_API string_copy, eax, fileName
    lea     eax, (SceneryHeader PTR g_record).sections
    lea     ebx, [esi].SceneryFile.bounds
    CALL_API memory_copy, ebx, eax, HEADER_SECTIONS_SIZE
    cmp     (SceneryHeader PTR g_record).indexMark, INDEX_MARK
    jne     readExclusions
    lea     eax, (SceneryHeader PTR g_record).index
    lea     ebx, [esi].SceneryFile.id
    CALL_API memory_copy, ebx, eax, HEADER_INDEX_SIZE
    inc     g_indexedFileCount

    ; An optional area record precedes the individual object exclusions.
readExclusions:
    mov     esi, newFile
    mov     [esi].SceneryFile.exclusionFlags, 0
    mov     edx, [esi].SceneryFile.exclusionSection
    or      edx, edx
    je      acceptFile
    CALL_API file_position_set_abort, g_databaseFile, edx, POSITION_BEGINNING
    CALL_API file_read_abort, g_databaseFile, OFFSET g_record, 1, OFFSET g_bytesRead
    cmp     g_record.recordType, EXCLUSION_AREA
    jne     checkObject
    CALL_API file_read_abort, g_databaseFile, OFFSET g_record, EXCLUSION_AREA_SIZE, \
        OFFSET g_bytesRead
    mov     ebx, EXCLUSION_AREA_SIZE - 1

copyBounds:
    mov     al, g_record.recordType[ebx]
    mov     BYTE PTR [esi+ebx].SceneryFile.exclusionFlags, al
    dec     ebx
    jns     copyBounds
    CALL_API file_read_abort, g_databaseFile, OFFSET g_record, 1, OFFSET g_bytesRead

checkObject:
    cmp     g_record.recordType, EXCLUSION_OBJECT
    jne     acceptFile
    CALL_API file_read_abort, g_databaseFile, OFFSET g_record, SIZEOF ObjectExclusion - 1, \
        OFFSET g_bytesRead

    ; Retail tests the sign of the pointer. A null list reaches memory_realloc.
    mov     eax, g_exclusions
    or      eax, eax
    jns     checkSpace
    CALL_API memory_alloc, 1, EXCLUSION_GROWTH, OFFSET g_exclusions, 0
    mov     g_exclusionCount, 0
    mov     g_exclusionsSize, EXCLUSION_GROWTH

    ; The word multiply wraps the byte offset at 64K.
checkSpace:
    mov     eax, SIZEOF ObjectExclusion
    mul     g_exclusionCount
    mov     esi, eax
    cmp     esi, g_exclusionsSize
    jl      storeObject
    mov     eax, SIZEOF ObjectExclusion
    shl     eax, EXCLUSION_BATCH_SHIFT
    add     eax, g_exclusionsSize
    push    eax
    CALL_API memory_realloc, 1, eax, OFFSET g_exclusions
    pop     g_exclusionsSize

    ; Retail uses the offset alone as an address, omitting g_exclusions. The copy
    ; also reads and writes one byte beyond the payload.
storeObject:
    mov     [esi].ObjectExclusion.recordType, EXCLUSION_OBJECT
    xor     ebx, ebx
    mov     bx, SIZEOF ObjectExclusion - 1

copyObject:
    mov     al, g_record.recordType[ebx]
    mov     BYTE PTR [esi+ebx].ObjectExclusion.position, al
    dec     bx
    jns     copyObject
    inc     g_exclusionCount
    CALL_API file_read_abort, g_databaseFile, OFFSET g_record, 1, OFFSET g_bytesRead
    jmp     checkObject

acceptFile:
    CALL_API file_close_abort, g_databaseFile
    mov     g_databaseFile, 0
    mov     eax, 1
    jmp     restoreFile

rejectFile:
    CALL_API file_close_abort, g_databaseFile
    mov     g_databaseFile, 0

failed:
    xor     eax, eax

    ; Restore the caller's file even on rejection.
restoreFile:
    mov     ebx, previousFile
    mov     g_databaseFile, ebx
    UNLOCK_DATABASE
    ret
AddSceneryFile ENDP

; Removes a file from an area. A scan that is reading the file continues with the
; next one.
; The area index must be valid. Shift the entries after the match down one slot.
; FUNCTION: FE 0x20733a96
RemoveSceneryFile PROC USES ebx esi edi, area:DWORD, fileName:DWORD
    LOCAL areaEntry:PTR SceneryArea
    LOCAL fileCount:DWORD

    LOCK_DATABASE
    mov     eax, SIZEOF SceneryArea
    mul     area
    add     eax, g_areas
    mov     areaEntry, eax
    xor     esi, esi
    mov     ebx, [eax].SceneryArea.fileCount
    mov     edi, [eax].SceneryArea.files
    mov     fileCount, ebx

findFile:
    cmp     esi, fileCount
    je      done
    lea     eax, [edi].SceneryFile.fileName
    CALL_API string_compare, eax, fileName
    cmp     eax, 0
    je      adjustScan
    inc     esi
    add     edi, SIZEOF SceneryFile
    jmp     findFile

    ; Keep the scan on its current file unless that file was removed.
adjustScan:
    mov     eax, area
    cmp     eax, g_scanArea
    jne     countRemaining
    cmp     esi, g_scanFile
    ja      countRemaining
    je      interruptScan
    dec     g_scanFile
    jmp     countRemaining

interruptScan:
    mov     g_scanFileValid, 0
    mov     g_scanInterrupted, 1

    ; ESI becomes the number of entries to move.
countRemaining:
    sub     esi, fileCount
    neg     esi
    dec     esi
    jne     moveFiles

clearLast:
    CALL_API memory_set, edi, 0, SIZEOF SceneryFile
    mov     eax, areaEntry
    dec     [eax].SceneryArea.fileCount

done:
    UNLOCK_DATABASE
    ret

moveFiles:
    mov     eax, SIZEOF SceneryFile
    mul     esi
    mov     esi, edi
    add     edi, eax
    lea     ebx, [esi+SIZEOF SceneryFile]
    CALL_API memory_copy, esi, ebx, eax
    jmp     clearLast
RemoveSceneryFile ENDP

; Return the area index in EAX, or -1. Ignore case and skip inactive slots.
; FUNCTION: FE 0x20733bf5
FindAreaByPath PROC USES esi edi, path:DWORD
    xor     esi, esi
    mov     edi, g_areas

checkArea:
    cmp     esi, g_areaCount
    je      notFound
    cmp     [edi].SceneryArea.path, 0
    je      nextArea
    CALL_API string_compare_ignore_case, [edi].SceneryArea.path, path
    or      eax, eax
    je      found

nextArea:
    inc     esi
    add     edi, SIZEOF SceneryArea
    jmp     checkArea

found:
    mov     eax, esi
    ret

notFound:
    mov     eax, 0FFFFFFFFh
    ret
FindAreaByPath ENDP
