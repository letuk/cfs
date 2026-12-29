; Close the current scenery file if open. Clears g_databaseFile.
; CF comes from stack restoration if open.
; FUNCTION: FE 0x207312fb
CloseDatabaseFile PROC
    mov     eax, g_databaseFile
    or      eax, eax
    je      done
    CALL_API file_close_abort, g_databaseFile
    mov     g_databaseFile, 0

done:
    ret
CloseDatabaseFile ENDP

; Free the surface grid if allocated. Clears g_grid. CF comes from stack restoration if allocated.
; FUNCTION: FE 0x2073133a
ReleaseGrid PROC
    mov     eax, g_grid
    or      eax, eax
    je      done
    CALL_API memory_free, OFFSET g_grid
    mov     g_grid, 0

done:
    ret
ReleaseGrid ENDP

; Reads the area table of the world file. An area is stored as the byte 1, its
; type, an active flag, its path and its title. "=:" in front of a path is
; skipped and "\=\" stands for the directory of the program. Position 0 selects
; the scenery directory of the program as the first area. The position arrives
; in CX.
; Returns with g_areaIndex past the last slot. CF reflects the terminating byte comparison.
; FUNCTION: FE 0x20731378
LoadAreas PROC
    or      cx, cx
    jne     seekTable
        ; Build the default wildcard. This path bypasses the area count increment.
    mov     BYTE PTR g_areaFiles, 0
    CALL_API file_app_dir, OFFSET g_path
    CALL_API resource_string_get, IDS_SCENERY_DIRECTORY, OFFSET g_sceneryDirectory, \
        SIZEOF g_sceneryDirectory
    CALL_API file_path_make, OFFSET g_path, 0, OFFSET g_path, OFFSET g_sceneryDirectory
    mov     g_splitType, TYPE_BGL
    mov     g_splitName, '*'
    mov     g_splitName[1], 0
    xor     edi, edi
    mov     esi, OFFSET g_path
    call    InsertAreaText
    jmp     addArea

seekTable:
    xor     edx, edx
    mov     dx, cx
    CALL_API file_position_set_abort, g_worldFile, edx, POSITION_BEGINNING

nextArea:
    call    ReadWorldByte
    cmp     al, AREA_RECORD
    je      readArea
    ret

    ; Skip the type and read the active flag. An equals sign skips one more byte.
readArea:
    call    ReadWorldByte
    call    ReadWorldByte
    mov     g_areaActive, al
    xor     edi, edi
    call    ReadWorldByte
    cmp     al, '='
    jne     storeChar
    call    ReadWorldByte

nextChar:
    call    ReadWorldByte

storeChar:
    mov     BYTE PTR g_areaFiles[edi], al
    inc     edi
    or      al, al
    jne     nextChar

skipTitle:
    call    ReadWorldByte
    or      al, al
    jne     skipTitle

    ; Strip the three-character application directory prefix.
    mov     edi, OFFSET g_areaFiles
    cmp     WORD PTR [edi], APP_DIR_PREFIX
    jne     splitPath
    call    RemoveAreaCharacter
    call    RemoveAreaCharacter
    call    RemoveAreaCharacter
    CALL_API file_app_dir, OFFSET g_path
    CALL_API file_path_make, OFFSET g_path, 0, OFFSET g_path, OFFSET g_areaFiles
    CALL_API file_path_make, OFFSET g_areaFiles, 0, 0, OFFSET g_path

    ; Keep the area path separately from the directory searched for BGL files.
splitPath:
    CALL_API file_path_split, OFFSET g_areaFiles, OFFSET g_splitDrive, OFFSET g_splitDirectory, \
        OFFSET g_splitName, OFFSET g_splitType
    CALL_API file_path_make, OFFSET g_path, OFFSET g_splitDrive, OFFSET g_splitDirectory, \
        OFFSET g_sceneryDirectory
    CALL_API file_path_make, OFFSET g_areaDirectory, OFFSET g_splitDrive, OFFSET g_splitDirectory, 0
    CALL_API string_copy, OFFSET g_areaFiles, OFFSET g_path
    inc     g_areaCount
    cmp     g_areaActive, 0
    je      advanceArea

    ; Allocate the path only for active areas. Inactive slots stay empty.
addArea:
    mov     eax, SIZEOF SceneryArea
    mul     g_areaIndex
    add     eax, g_areas
    lea     esi, [eax].SceneryArea.path
    CALL_API string_length, OFFSET g_areaDirectory
    inc     eax
    CALL_API memory_alloc, 1, eax, esi, 0
    CALL_API string_copy, DWORD PTR [esi], OFFSET g_areaDirectory
    call    FindAreaFiles

    ; Grow the table in groups of ten and clear the new slots.
advanceArea:
    inc     g_areaIndex
    mov     eax, SIZEOF SceneryArea
    mul     g_areaIndex
    cmp     eax, g_areasSize
    jb      continueTable
    add     g_areasSize, AREA_GROWTH
    CALL_API memory_realloc, 1, g_areasSize, OFFSET g_areas
    mov     eax, g_areas
    add     eax, g_areasSize
    sub     eax, AREA_GROWTH
    CALL_API memory_set, eax, 0, AREA_GROWTH

continueTable:
    jmp     nextArea
LoadAreas ENDP

; Enumerate BGL files for g_areaIndex. The search uses g_areaFiles and g_splitName.
; FUNCTION: FE 0x2073178d
FindAreaFiles PROC
    CALL_API file_find_open, OFFSET g_areaSearch, OFFSET g_areaFiles, OFFSET g_splitName, TYPE_BGL
    cmp     eax, 0
    jne     done

nextFile:
    CALL_API file_find_next, g_areaSearch, OFFSET g_areaSearchResult.filename
    cmp     eax, 0
    jne     closeSearch
    push    OFFSET g_areaSearchResult.filename
    push    g_areaIndex
    call    AddSceneryFile
    jmp     nextFile

closeSearch:
    CALL_API file_find_close, OFFSET g_areaSearch

done:
    ret
FindAreaFiles ENDP

; Seek to the signed 16-bit offset in the low word of position.
; FUNCTION: FE 0x2073183a
SeekWorldFile PROC USES ebx esi edi, position:DWORD
    movsx   edx, WORD PTR position
    CALL_API file_position_set_abort, g_worldFile, edx, POSITION_BEGINNING
    ret
SeekWorldFile ENDP

; Return the next world file byte zero-extended in EAX. CF is clear.
; FUNCTION: FE 0x20731879
ReadWorldByte PROC USES ebx esi edi
    LOCAL value:BYTE

    CALL_API file_read_abort, g_worldFile, ADDR value, SIZEOF value, OFFSET g_bytesRead
    xor     eax, eax
    mov     al, value
    ret
ReadWorldByte ENDP

; EDX holds the position, the result is returned in CX.
; Reads two bytes at an absolute offset. Flags come from stack restoration.
; FUNCTION: FE 0x207318c2
ReadWorldWord PROC
    LOCAL value:WORD

    CALL_API file_position_set_abort, g_worldFile, edx, POSITION_BEGINNING
    CALL_API file_read_abort, g_worldFile, ADDR value, SIZEOF value, OFFSET g_bytesRead
    mov     cx, value
    ret
ReadWorldWord ENDP

; Inserts text in front of g_areaFiles. ESI holds the text, EDI the position,
; which is 0 in the only call.
; Advances ESI and DI to the end of the inserted text. AL is zero and CF clear.
; FUNCTION: FE 0x20731932
InsertAreaText PROC
nextChar:
    mov     al, [esi]
    or      al, al
    je      done
    xor     ebx, ebx

    ; Carry each displaced byte in AL until the terminator moves.
shiftRight:
    xchg    BYTE PTR g_areaFiles[edi+ebx], al
    inc     bx
    or      al, al
    jne     shiftRight
    mov     BYTE PTR g_areaFiles[edi+ebx], al
    inc     di
    inc     esi
    jmp     nextChar

done:
    ret
InsertAreaText ENDP

; Removes the first character of g_areaFiles. EDI holds the address.
; Returns ESI just past the new terminator, AL zero and CF clear.
; FUNCTION: FE 0x20731954
RemoveAreaCharacter PROC
    mov     esi, edi

shiftLeft:
    mov     al, [esi+1]
    mov     [esi], al
    inc     esi
    or      al, al
    jne     shiftLeft
    ret

    ; The following byte searches have no known callers. EBX walks to an AL match.
    mov     ecx, 1

findChar:
    add     ebx, ecx
    cmp     [ebx], al
    jne     findChar
    ret
    mov     ecx, -1
    jmp     findChar
RemoveAreaCharacter ENDP

; EDI points to GLOBAL. Refresh the booster list and clear its update bit. CF is clear.
; FUNCTION: FE 0x20731974
UpdateBoosters PROC
    cmp     g_boosters, 0
    je      firstLoad
    call    ReadBoosterOffset

    ; Pass the offset in the low word of a four-byte argument.
    sub     esp, 2
    push    cx
    call    ReloadBoosters
    jmp     closeWorld

firstLoad:
    call    ReadBoosterOffset
    or      cx, cx
    je      closeWorld
    sub     esp, 2
    push    cx
    call    LoadBoosters
    mov     g_boosters, eax

closeWorld:
    CALL_API file_close_abort, g_worldFile
    mov     g_worldFile, 0
    mov     edi, ImportTable.global.state
    and     [edi].GLOBAL.database_reinterrogate, NOT UPDATE_BOOSTERS
    ret
UpdateBoosters ENDP

; Leaves the world file open. The offset is returned in CX.
; EDI points to GLOBAL when opening the file. Flags come from ReadWorldWord.
; FUNCTION: FE 0x207319eb
ReadBoosterOffset PROC
    cmp     g_worldFile, 0
    jne     readOffset
    CALL_API file_app_dir, OFFSET g_path
    CALL_API resource_string_get, IDS_SCENERY_DIRECTORY, OFFSET g_sceneryDirectory, \
        SIZEOF g_sceneryDirectory
    CALL_API file_path_make, OFFSET g_path, 0, OFFSET g_path, ADDR [edi].GLOBAL.world_file
    CALL_API file_open_abort, OFFSET g_worldFile, OFFSET g_path, TYPE_NONE, OPEN_READ

readOffset:
    mov     edx, WorldTables.boosterOffset
    call    ReadWorldWord
    ret
ReadBoosterOffset ENDP

; Rebuild the area list and reload facility data. The final stack adjustment sets CF.
; FUNCTION: FE 0x20731acc
LoadWorld PROC
    call    ReleaseAreas
    mov     edi, ImportTable.global.state
    and     [edi].GLOBAL.database_reinterrogate, NOT UPDATE_WORLD
    CALL_API memory_alloc, 1, 3 * AREA_GROWTH, OFFSET g_areas, 1
    mov     g_areaIndex, 0
    mov     g_fileIndex, 0
    mov     g_areasSize, 3 * AREA_GROWTH

    ; Read the table offsets and the world set IDs before filtering files.
    CALL_API file_app_dir, OFFSET g_path
    CALL_API resource_string_get, IDS_SCENERY_DIRECTORY, OFFSET g_sceneryDirectory, \
        SIZEOF g_sceneryDirectory
    CALL_API file_path_make, OFFSET g_path, 0, OFFSET g_path, ADDR [edi].GLOBAL.world_file
    CALL_API file_open_abort, OFFSET g_worldFile, OFFSET g_path, TYPE_NONE, OPEN_READ
    CALL_API file_read_abort, g_worldFile, OFFSET g_worldTables, SIZEOF WorldTables, 0
    xor     ebx, ebx
    mov     bx, g_worldTables.worldSetOffset
    CALL_API file_position_set_abort, g_worldFile, ebx, POSITION_BEGINNING
    mov     edi, ImportTable.global.state
    lea     eax, [edi].GLOBAL.world_set_id
    CALL_API file_read_abort, g_worldFile, eax, SIZEOF GLOBAL.world_set_id, 0
    mov     cx, g_worldTables.areaOffset
    call    LoadAreas
    CALL_API file_close_abort, g_worldFile
    mov     g_worldFile, 0
    CALL_MODULE facilityData, FacilityDataLinkage, reload
    ret
LoadWorld ENDP

; Free the file lists, paths and exclusions. CF has no defined result.
; FUNCTION: FE 0x20731d04
ReleaseAreas PROC
    mov     edi, g_areas
    or      edi, edi
    je      freeExclusions
    mov     esi, g_areaCount
    or      esi, esi
    je      freeTable

    ; Walk the counted slots, including inactive areas.
nextArea:
    cmp     [edi].SceneryArea.files, 0
    je      freePath
    lea     eax, [edi].SceneryArea.files
    CALL_API memory_free, eax

freePath:
    cmp     [edi].SceneryArea.path, 0
    je      advanceArea
    lea     eax, [edi].SceneryArea.path
    CALL_API memory_free, eax

advanceArea:
    add     edi, SIZEOF SceneryArea
    dec     esi
    jne     nextArea

freeTable:
    CALL_API memory_free, OFFSET g_areas
    mov     g_areas, 0
    mov     g_areasSize, 0
    mov     g_areaCount, 0

freeExclusions:
    mov     eax, g_exclusions
    or      eax, eax
    je      resetIndex
    CALL_API memory_free, OFFSET g_exclusions
    mov     g_exclusions, 0
    mov     g_exclusionCount, 0

resetIndex:
    mov     g_indexedFileCount, 0
    ret
ReleaseAreas ENDP

; Apply pending database updates and interrupt the scan. CF has no defined result.
; FUNCTION: FE 0x20731e17
BeginSearch PROC
    call    CloseDatabaseFile
    mov     edi, ImportTable.global.state
    test    [edi].GLOBAL.database_reinterrogate, UPDATE_BOOSTERS
    je      checkWorld
    call    UpdateBoosters

checkWorld:
    cmp     g_areaCount, 0
    je      reloadWorld
    mov     edi, ImportTable.global.state
    test    [edi].GLOBAL.database_reinterrogate, UPDATE_WORLD
    je      restartList

reloadWorld:
    call    LoadWorld

    ; The first advance wraps the file index to zero.
restartList:
    mov     g_fileIndex, -1
    mov     g_areaIndex, 0
    mov     g_searchState, SEARCH_BEGIN
    mov     g_scanInterrupted, 1
    ret
BeginSearch ENDP

; Open the indexed file. Returns ESI pointing to the file entry. CF comes from
; stack restoration. The caller must supply valid indices.
; FUNCTION: FE 0x20731e79
OpenSceneryFile PROC
    call    SelectSceneryFile
    CALL_API file_path_make, OFFSET g_path, 0, [edi].SceneryArea.path, OFFSET g_sceneryDirectory
    CALL_API file_path_make, OFFSET g_path, 0, OFFSET g_path, ADDR [esi].SceneryFile.fileName
    CALL_API file_open_abort, OFFSET g_databaseFile, OFFSET g_path, TYPE_BGL, OPEN_READ
    mov     esi, g_currentFile
    ret
OpenSceneryFile ENDP
