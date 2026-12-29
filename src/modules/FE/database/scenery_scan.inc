; Returns to the file of the scan if a search has used the file list or if the file
; was removed. In the latter case the result is 0 and the scan has to go on with
; the next file.
; EAX is one if the scan can resume. CF has no defined result.
; FUNCTION: FE 0x20733c58
ResumeScan PROC
    cmp     g_scanInterrupted, 0
    je      restoreSection
    mov     eax, g_scanFile
    mov     g_fileIndex, eax
    mov     eax, g_scanArea
    mov     g_areaIndex, eax
    mov     g_scanInterrupted, 0
    cmp     g_scanFileValid, 0
    je      fileRemoved
    call    OpenSceneryFile

restoreSection:
    mov     eax, g_scanSectionOffset
    mov     g_sectionOffset, eax
    mov     eax, 1

done:
    ret

    ; Back up so the next advance selects the replacement at this index.
fileRemoved:
    dec     g_fileIndex
    mov     eax, 0
    jmp     done
ResumeScan ENDP

; Test the band in g_record against the far bounds. CF set on a miss.
; FUNCTION: FE 0x20733caa
SkipLatitudeBand PROC
    ; Convert signed band limits to latitude units, 512 units per cell.
    movsx   eax, g_record.latitudeBand.south
    shl     eax, BAND_SHIFT
    mov     edi, ImportTable.global.state
    sub     eax, [edi].GLOBAL.far_scan_bound.N
    js      checkNorth

    ; This advances the search cursor even when the caller uses the scan cursor.
skipBand:
    add     g_bandPosition, BAND_RECORD_SIZE
    stc
    ret

checkNorth:
    movsx   eax, g_record.latitudeBand.north
    shl     eax, BAND_SHIFT
    mov     edi, ImportTable.global.state
    sub     eax, [edi].GLOBAL.far_scan_bound.S
    js      skipBand
    clc
    ret
SkipLatitudeBand ENDP

; Main entry of the database. Each call returns the next piece of scenery in the
; scan bounds of GLOBAL: first all objects, then the ground. The result is 1 with
; the size of the data in used, which can be 0, or -1 with the required size if the
; buffer is too small, or 0 at the end of the scan. SetGridDetail starts a new one.
;
; The call that publishes the border seeds leaves one register too many on the
; stack in retail, so that EBX, ESI and EDI return shifted by one register.
; The state persists across calls. Only object returns set the area path.
; FUNCTION: FE 0x20733ce5
ReadScenery PROC USES ebx esi edi, buffer:DWORD, capacity:DWORD, used:DWORD, path:DWORD
    LOCK_DATABASE

    ; Dispatch on the low byte, except that only a full zero word starts a scan.
dispatch:
    mov     ax, g_scanState
    or      ax, ax
    je      startScan
    cmp     al, SCAN_OBJECT_BANDS
    je      resumeBands
    cmp     al, SCAN_OBJECTS
    je      resumeObjects
    cmp     al, SCAN_BORDER
    je      publishBorder
    cmp     al, SCAN_SURFACE
    je      scanSurface
    cmp     al, SCAN_RELEASE
    je      releaseSurface
    cmp     al, SCAN_SEED_FILE
    je      startSeedFile
    cmp     al, SCAN_SEED_LEVEL
    je      nextLevel
    cmp     al, SCAN_SEEDS
    je      resumeSeeds

finishScan:
    mov     g_scanState, SCAN_END
    xor     eax, eax
    jmp     done

startScan:
    call    BeginScan

    ; Save both indices before testing the carry from NextSceneryFile.
nextFile:
    call    NextSceneryFile
    mov     eax, g_fileIndex
    mov     g_scanFile, eax
    mov     eax, g_areaIndex
    mov     g_scanArea, eax
    mov     g_scanFileValid, 1
    jae     checkFile
    mov     edi, ImportTable.global.state
    test    [edi].GLOBAL.fe_mode, SCAN_WITHOUT_GROUND
    jne     finishScan
    mov     g_scanState, SCAN_BORDER
    jmp     dispatch

checkFile:
    call    FileInScanBounds
    jb      nextFile
    mov     eax, [esi].SceneryFile.objectSection
    call    SetScanSection
    or      eax, eax
    je      startSeeds
    mov     edi, ImportTable.global.state
    test    [edi].GLOBAL.fe_mode, SCAN_WITHOUT_OBJECTS
    jne     startSeeds
    call    OpenSceneryFile
    mov     g_scanState, SCAN_OBJECT_BANDS
    jmp     dispatch

    ; Limit the work between returns even if no object is visible.
resumeBands:
    call    ResumeScan
    test    eax, eax
    je      nextFile
    mov     g_scanCount, 0

nextBand:
    inc     g_scanCount
    cmp     g_scanCount, SCAN_LIMIT
    jg      yieldScan
    call    ReadScanLatitudeBand
    je      startSeeds
    call    SkipLatitudeBand
    jae     startObjects
    add     g_scanBandPosition, BAND_RECORD_SIZE
    jmp     nextBand

    ; Band offsets are relative to the object section.
startObjects:
    mov     eax, g_record.latitudeBand.sectionOffset
    add     eax, g_sectionOffset
    mov     g_objectPosition, eax
    mov     g_scanState, SCAN_OBJECTS
    jmp     nextObject

startSeeds:
    mov     g_scanState, SCAN_SEED_FILE
    jmp     dispatch

resumeObjects:
    call    ResumeScan
    test    eax, eax
    je      nextFile
    mov     g_scanCount, 0

    ; The band and object loops share the same count on a new band.
nextObject:
    inc     g_scanCount
    cmp     g_scanCount, SCAN_LIMIT
    jle     readObject

yieldScan:
    xor     ecx, ecx
    jmp     returnObject

    ; Read the largest header. Type 14 bypasses the bounds and distance tests.
readObject:
    mov     ecx, OBJECT_HEADER_SIZE
    mov     esi, OFFSET g_objectPosition
    call    ReadSceneryRecord
    je      endBand
    mov     al, g_record.recordType
    cmp     al, OBJECT_LONG
    je      checkExclusions

    mov     edi, ImportTable.global.state
    lea     esi, [edi].GLOBAL.near_scan_bound
    mov     edi, OFFSET (ScanObject PTR g_record).position
    call    PointInBounds
    mov     al, g_record.recordType
    jb      checkFar
    cmp     al, OBJECT_GROUP3
    jge     checkRange
    cmp     al, OBJECT_GROUP2
    jl      checkDistance
    jge     skipObjectRecord

    ; Types 7 through 9 are far only. Types 10 and up can use either box.
checkFar:
    push    edi
    mov     edi, ImportTable.global.state
    lea     esi, [edi].GLOBAL.far_scan_bound
    pop     edi
    push    ax
    call    PointInBounds
    pop     ax
    jb      skipObjectRecord
    cmp     al, OBJECT_GROUP3
    jge     checkRange
    cmp     al, OBJECT_GROUP2
    jl      skipObjectRecord
    jmp     checkDistance

    ; Type 13 specifies both limits and bypasses the exclusion tests.
checkRange:
    cmp     al, OBJECT_RANGED
    jne     checkDistance
    call    GetObjectDistance
    cmp     al, (ScanObject PTR g_record).distance
    jb      skipObjectRecord
    cmp     al, (ScanObject PTR g_record).farDistance
    ja      skipObjectRecord
    jmp     checkSize

checkDistance:
    call    GetObjectDistance
    cmp     al, (ScanObject PTR g_record).distance
    ja      skipObjectRecord

checkExclusions:
    mov     edi, OFFSET (ScanObject PTR g_record).position
    mov     ax, OBJECT_EXCLUSION_FLAG
    call    IsPointExcluded
    jb      skipObjectRecord
    mov     bl, g_record.recordType
    call    IsObjectExcluded
    jb      skipObjectRecord

    ; Retail requires strictly more space than the total size including the header.
checkSize:
    call    GetObjectSize
    mov     ebx, capacity
    sub     eax, ebx
    js      readPayload
    mov     edi, ImportTable.global.state
    test    [edi].GLOBAL.fe_mode, SCAN_KEEP_OBJECT
    jne     reportSize
    call    SkipObject

reportSize:
    call    GetObjectSize
    mov     ebx, used
    mov     [ebx], eax
    xor     eax, eax
    dec     eax
    jmp     done

    ; CX gives the header length. Return only the bytes that follow it.
readPayload:
    xor     ecx, ecx
    call    GetObjectSize
    add     g_objectPosition, ecx
    sub     eax, ecx
    push    eax
    CALL_API file_position_set_abort, g_databaseFile, g_objectPosition, POSITION_BEGINNING
    pop     ecx
    push    ecx
    CALL_API file_read_abort, g_databaseFile, buffer, ecx, OFFSET g_bytesRead
    pop     ecx
    add     g_objectPosition, ecx

returnObject:
    mov     ebx, used
    mov     [ebx], ecx
    mov     ebx, path
    mov     eax, g_currentAreaPath
    mov     [ebx], eax
    xor     eax, eax
    inc     eax
    jmp     done

skipObjectRecord:
    call    SkipObject
    jmp     nextObject

endBand:
    add     g_scanBandPosition, BAND_RECORD_SIZE
    mov     g_scanState, SCAN_OBJECT_BANDS
    jmp     dispatch

    ; Publish the first four seed bytes at the midpoint of each edge.
publishBorder:
    xor     esi, esi
    mov     edi, g_gridColumns
    shr     edi, 1
    call    GetGridCell
    push    edi
    mov     edi, ImportTable.global.state
    mov     eax, DWORD PTR [ebx].GridCell.seed
    mov     [edi].GLOBAL.border_seed.S, eax
    pop     edi

    ; Sample the north edge. The saved EDI stays on the stack.
    mov     esi, g_gridRows
    dec     esi
    call    GetGridCell
    push    edi
    mov     edi, ImportTable.global.state
    mov     eax, DWORD PTR [ebx].GridCell.seed
    mov     [edi].GLOBAL.border_seed.N, eax

    ; Use the middle row for the west and east edges.
    mov     esi, g_gridRows
    shr     esi, 1
    xor     edi, edi
    call    GetGridCell
    push    edi
    mov     edi, ImportTable.global.state
    mov     eax, DWORD PTR [ebx].GridCell.seed
    mov     [edi].GLOBAL.border_seed.W, eax
    pop     edi

    mov     edi, g_gridColumns
    dec     edi
    call    GetGridCell
    mov     edi, ImportTable.global.state
    mov     eax, DWORD PTR [ebx].GridCell.seed
    mov     [edi].GLOBAL.border_seed.E, eax
    mov     g_scanState, SCAN_SURFACE
    jmp     dispatch

    ; With retry enabled, check capacity before consuming a block.
scanSurface:
    cmp     capacity, SURFACE_COMMAND_SIZE
    jge     findCell
    mov     edi, ImportTable.global.state
    test    [edi].GLOBAL.fe_mode, SCAN_KEEP_OBJECT
    je      findCell

needCommand:
    mov     ebx, used
    mov     DWORD PTR [ebx], SURFACE_COMMAND_SIZE
    xor     eax, eax
    dec     eax
    jmp     done

    ; Restart at the south-west corner and skip cells already emitted.
findCell:
    mov     edi, 0
    mov     esi, 0
    mov     ebx, g_grid

checkCell:
    cmp     [ebx].GridCell.level, SURFACE_EMITTED
    jne     emitSurface
    add     ebx, SIZEOF GridCell
    inc     edi
    cmp     edi, g_gridColumns
    jl      checkCell
    xor     edi, edi
    inc     esi
    cmp     esi, g_gridRows
    jl      checkCell
    mov     g_scanState, SCAN_RELEASE
    jmp     dispatch

    ; Without retry the block is consumed even if the buffer is too small.
emitSurface:
    call    EmitBlock
    cmp     capacity, SURFACE_COMMAND_SIZE
    jl      needCommand
    push    buffer
    call    WriteSurfaceCommand
    mov     ebx, used
    mov     [ebx], ecx
    xor     eax, eax
    inc     eax
    jmp     done

releaseSurface:
    call    ReleaseGrid
    jmp     finishScan

    ; Start one slot before the first seed level. EBX will be a byte offset.
startSeedFile:
    mov     edi, ImportTable.global.state
    test    [edi].GLOBAL.fe_mode, SCAN_WITHOUT_GROUND
    jne     closeFile
    mov     esi, g_currentFile
    mov     g_seedSectionMember, SceneryFile.seedSections - SIZEOF DWORD
    mov     g_seedLevel, FIRST_SEED_LEVEL - 1
    mov     g_scanState, SCAN_SEED_LEVEL

nextLevel:
    inc     g_seedLevel
    add     g_seedSectionMember, SIZEOF DWORD
    mov     ebx, g_seedSectionMember
    cmp     ebx, LAST_SEED_SECTION
    jle     checkLevel

closeFile:
    call    CloseDatabaseFile
    jmp     nextFile

    ; Ignore absent sections and stop when the level is finer than the grid.
checkLevel:
    mov     esi, g_currentFile
    mov     eax, [esi+ebx].SeedSection.sectionOffset
    mov     ecx, eax
    or      ecx, ecx
    je      nextLevel
    movzx   ecx, g_gridBits
    sub     ecx, g_seedLevel
    js      closeFile
    mov     g_seedShift, ecx
    call    SetScanSection
    cmp     g_databaseFile, 0
    jne     readLevel
    call    OpenSceneryFile

readLevel:
    call    BeginSeedScan
    mov     g_scanState, SCAN_SEEDS
    jmp     dispatch

resumeSeeds:
    call    ResumeScan
    test    eax, eax
    je      nextFile
    call    ReadSeeds
    jb      endSeeds
    call    StoreSeeds

    ; Return control after a seed record without emitting data.
yieldSeeds:
    mov     ebx, used
    mov     DWORD PTR [ebx], 0
    xor     eax, eax
    inc     eax
    jmp     done

endSeeds:
    jne     yieldSeeds
    mov     g_scanState, SCAN_SEED_LEVEL
    jmp     dispatch

done:
    UNLOCK_DATABASE
    ret
ReadScenery ENDP
