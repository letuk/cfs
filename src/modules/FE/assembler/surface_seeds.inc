; Convert the grid limits to the current seed level in g_seedShift.
; The first read starts at the row index.
; FUNCTION: FE 0x207322d2
BeginSeedScan PROC
    mov     eax, NO_SEED_ROW
    mov     g_objectPosition, eax
    mov     ecx, g_seedShift
    mov     eax, g_gridNorth
    sar     eax, cl
    mov     g_seedNorth, eax
    mov     eax, g_gridSouth
    sar     eax, cl
    mov     g_seedSouth, eax
    mov     eax, g_gridEast
    sar     eax, cl
    mov     g_seedEast, eax
    mov     eax, g_gridWest
    sar     eax, cl
    mov     g_seedWest, eax
    ret
BeginSeedScan ENDP

; EAX holds the first column, EDX the last one.
; Advance g_objectPosition past the header and all seeds, including both endpoints.
; FUNCTION: FE 0x20732313
SkipSeedRange PROC
    sub     edx, eax
    inc     edx
    mov     eax, SIZEOF SurfaceSeed
    mul     edx
    add     eax, SIZEOF SeedRange
    add     g_objectPosition, eax
    ret
SkipSeedRange ENDP

; Finds the next record with visible seeds. A single seed stays in g_record, of a
; range only the visible part is read. Gives up after 15 records so that the
; caller can continue later.
; Carry clear means a seed or run is ready. With carry set, ZF set means the
; section ended and ZF clear means the scan was interrupted.
; FUNCTION: FE 0x20732327
ReadSeeds PROC
    mov     g_scanCount, 0
    mov     eax, g_objectPosition
    cmp     eax, NO_SEED_ROW
    jne     nextRecord

readRow:
    ; Look for a row in the visible latitude band.
    mov     ecx, SIZEOF SeedRow
    mov     esi, OFFSET g_scanBandPosition
    call    ReadSceneryRecord
    jne     checkRow
    sub     eax, eax
    stc
    ret

checkRow:
    movsx   eax, (SeedRow PTR g_record).row
    cmp     eax, g_seedSouth
    jl      nextRow
    cmp     eax, g_seedNorth
    jle     openRow

nextRow:
    add     g_scanBandPosition, SIZEOF SeedRow
    jmp     readRow

openRow:
    mov     g_seedRow, eax
    mov     eax, (SeedRow PTR g_record).sectionOffset
    add     eax, g_sectionOffset
    mov     g_objectPosition, eax

nextRecord:
    ; Yield before reading another record if this call has reached its limit.
    inc     g_scanCount
    cmp     g_scanCount, SCAN_LIMIT
    jle     readRecord
    xor     ax, ax
    inc     ax
    stc
    ret

readRecord:
    mov     ecx, SIZEOF SingleSeed
    mov     esi, OFFSET g_objectPosition
    call    ReadSceneryRecord
    je      nextRow
    cmp     al, SEED_SINGLE
    je      singleSeed
    cmp     al, SEED_RANGE
    je      clipRange
    xor     eax, eax
    stc
    ret

clipRange:
    movzx   eax, (SeedRange PTR g_record).first
    movzx   edx, (SeedRange PTR g_record).last
    mov     ebx, g_seedWest
    mov     ecx, g_seedEast
    push    edx
    push    eax
    call    ClipSeedRange
    jae     readRun
    pop     eax
    pop     edx
    call    SkipSeedRange
    jmp     nextRecord

readRun:
    ; EDI counts visible seeds. ESI counts the seeds skipped at the start.
    sub     edx, esi
    inc     edx
    mov     edi, edx
    sub     esi, eax
    mov     eax, SIZEOF SurfaceSeed
    mul     esi
    add     eax, SIZEOF SeedRange
    add     eax, g_objectPosition
    mov     g_recordOffset, eax
    mov     eax, SIZEOF SurfaceSeed
    mul     edi
    push    eax
    CALL_API file_position_set_abort, g_databaseFile, g_recordOffset, POSITION_BEGINNING
    pop     ecx
    CALL_API file_read_abort, g_databaseFile, \
        OFFSET (SeedRun PTR g_record).seeds, ecx, OFFSET g_bytesRead
    pop     eax
    pop     edx

    ; Leave the file offset at the header for the second half of a split range.
    cmp     g_rangeSplit, WEST_PENDING
    je      returnRun
    call    SkipSeedRange

returnRun:
    mov     g_seedColumn, SEED_RUN_COLUMN
    clc
    ret

singleSeed:
    add     g_objectPosition, SIZEOF SingleSeed
    movzx   eax, (SingleSeed PTR g_record).column
    mov     ebx, g_seedWest
    mov     ecx, g_seedEast

    ; Across the date line either end of the longitude range is visible.
    cmp     ecx, ebx
    jge     checkColumn
    cmp     eax, ecx
    jle     returnSingle
    cmp     eax, ebx
    jl      nextRecord
    jge     returnSingle

checkColumn:
    cmp     eax, ecx
    jg      nextRecord
    cmp     eax, ebx
    jl      nextRecord

returnSingle:
    mov     g_seedColumn, eax
    clc
    ret
ReadSeeds ENDP

; Limits a range to the grid and stores the result as the head of a SeedRun. A
; range that covers both edges of a grid across the date line is read twice, the
; eastern part first. EAX, EDX: range, EBX, ECX: west and east edge. Carry is set
; if nothing is visible.
; On success ESI and EDX hold the first and last visible columns.
; FUNCTION: FE 0x207324d7
ClipSeedRange PROC
    cmp     ecx, ebx
    jge     sameTurn

    ; On the second pass only the western part remains.
    cmp     g_rangeSplit, WEST_PENDING
    jne     checkEast
    mov     g_rangeSplit, 0
    jmp     clipWest

checkEast:
    cmp     eax, ecx
    jle     checkSplit
    cmp     edx, ebx
    jge     clipWest

outside:
    stc
    ret

checkSplit:
    ; Check whether the same record also reaches the opposite edge.
    cmp     edx, ebx
    jl      keepFirst
    mov     g_rangeSplit, WEST_PENDING

keepFirst:
    mov     esi, eax
    jmp     clipEast

clipWest:
    mov     esi, eax
    cmp     esi, ebx
    jge     keepLast
    mov     esi, ebx

keepLast:
    jmp     saveRun

sameTurn:
    cmp     eax, ecx
    jg      outside
    cmp     edx, ebx
    jl      outside
    mov     esi, eax
    cmp     esi, ebx
    jge     clipEast
    mov     esi, ebx

clipEast:
    cmp     edx, ecx
    jle     saveRun
    mov     edx, ecx

saveRun:
    mov     (SeedRun PTR g_record).first, si
    mov     (SeedRun PTR g_record).last, dx
    clc
    ret
ClipSeedRange ENDP

; Apply the single seed or clipped run in g_record to the grid.
; g_seedColumn gives the column for a single seed and ends one past a stored run.
; FUNCTION: FE 0x2073253b
StoreSeeds PROC
    ; Build a mask for the grid cells covered by one seed.
    mov     ecx, g_seedShift
    mov     esi, 1
    shl     esi, cl
    dec     esi
    mov     eax, g_seedColumn
    cmp     ax, SEED_RUN_COLUMN
    je      startRun
    mov     eax, DWORD PTR (SingleSeed PTR g_record).seed.texture
    mov     DWORD PTR g_seed.texture, eax
    mov     ax, (SingleSeed PTR g_record).seed.elevation
    mov     g_seed.elevation, ax
    mov     al, (SingleSeed PTR g_record).seed.elevationHigh
    mov     g_seed.elevationHigh, al
    call    StoreSeed
    ret

startRun:
    ; The remaining count excludes the first seed.
    movzx   eax, (SeedRun PTR g_record).first
    mov     g_seedColumn, eax
    movzx   ecx, (SeedRun PTR g_record).last
    sub     ecx, eax
    mov     ebx, SeedRun.seeds

nextSeed:
    push    ecx
    push    ebx
    push    esi
    mov     eax, DWORD PTR (SurfaceSeed PTR g_record[ebx]).texture
    mov     DWORD PTR g_seed.texture, eax
    mov     ax, (SurfaceSeed PTR g_record[ebx]).elevation
    mov     g_seed.elevation, ax
    mov     al, (SurfaceSeed PTR g_record[ebx]).elevationHigh
    mov     g_seed.elevationHigh, al
    call    StoreSeed
    pop     esi
    pop     ebx
    pop     ecx
    inc     g_seedColumn
    add     ebx, SIZEOF SurfaceSeed
    dec     ecx
    jns     nextSeed
    ret
StoreSeeds ENDP

; Stores g_seed in all grid cells that it covers. ESI holds the mask of the cell
; numbers within one seed.
; FUNCTION: FE 0x207325cf
StoreSeed PROC
    LOCAL lastRow:DWORD
    LOCAL firstRow:DWORD
    LOCAL lastColumn:DWORD
    LOCAL firstColumn:DWORD

    mov     edi, g_gridEast
    mov     eax, g_seedColumn
    mov     ecx, g_seedShift
    shl     eax, cl
    mov     edx, eax

    ; Unwrap the east edge and any seed in the low half of the turn.
    cmp     edi, g_gridWest
    ja      clipWest
    push    ecx
    mov     eax, 1
    mov     cl, BYTE PTR g_gridBits
    shl     eax, cl
    add     edi, eax
    pop     ecx
    shr     eax, 1
    cmp     edx, eax
    ja      clipWest
    add     edx, eax
    add     edx, eax

clipWest:
    ; Clip the inclusive column limits to the grid.
    mov     eax, edx
    mov     ebx, g_gridWest
    cmp     eax, ebx
    ja      setWest
    mov     eax, ebx

setWest:
    mov     firstColumn, eax
    mov     eax, edx
    add     eax, esi
    cmp     eax, edi
    jb      setEast
    mov     eax, edi

setEast:
    mov     lastColumn, eax

    ; Clip the row limits in signed cell numbers.
    mov     eax, g_seedRow
    shl     eax, cl
    mov     ebx, g_gridSouth
    cmp     eax, ebx
    jg      setSouth
    mov     eax, ebx

setSouth:
    mov     firstRow, eax
    mov     eax, g_seedRow
    shl     eax, cl
    add     eax, esi
    mov     ebx, g_gridNorth
    cmp     eax, ebx
    jl      setNorth
    mov     eax, ebx

setNorth:
    mov     lastRow, eax

    ; Convert to zero-based indices for GetGridCell.
    mov     eax, g_gridSouth
    sub     firstRow, eax
    sub     lastRow, eax
    mov     eax, g_gridWest
    sub     firstColumn, eax
    sub     lastColumn, eax
    mov     esi, firstRow

nextRow:
    mov     edi, firstColumn

nextColumn:
    call    GetGridCell

    ; Both paths store the cell even if EBX reaches the allocation limit.
    push    eax
    mov     eax, g_grid
    add     eax, GRID_BYTES
    cmp     ebx, eax
    jl      storeCellValue

storeCellValue:
    pop     eax
    call    StoreCell
    inc     edi
    cmp     edi, lastColumn
    jle     nextColumn
    inc     esi
    cmp     esi, lastRow
    jle     nextRow
    ret
StoreSeed ENDP

; Stores g_seed in a cell unless the present seed takes precedence: one of an
; earlier area, a higher priority, a finer level or a higher elevation. EBX holds
; the cell.
; FUNCTION: FE 0x2073269d
StoreCell PROC
    mov     eax, g_areaIndex
    cmp     eax, g_drawnArea
    je      checkAddress

    ; When the area changes, clear its marker from the grid in reverse order.
    mov     g_drawnArea, eax
    push    esi
    mov     eax, g_gridColumns
    mul     g_gridRows
    mov     edx, SIZEOF GridCell
    mul     edx
    mov     esi, eax
    add     esi, g_grid

clearArea:
    and     [esi-SIZEOF GridCell].GridCell.seed.flags, NOT CELL_CURRENT_AREA
    sub     esi, SIZEOF GridCell
    cmp     esi, g_grid
    jne     clearArea
    pop     esi

checkAddress:
    ; The retail check falls through even for an address below the grid.
    cmp     ebx, g_grid
    jge     checkArea

checkArea:
    ; A cell written by an earlier area takes precedence.
    mov     al, g_seed.flags
    and     al, SEED_PRIORITY_MASK
    mov     ah, [ebx].GridCell.seed.flags
    test    ah, CELL_WRITTEN
    je      comparePriority
    test    ah, CELL_CURRENT_AREA
    je      done

comparePriority:
    ; Priority seeds win ties. Only ordinary seeds compare levels.
    and     ah, SEED_PRIORITY_MASK
    cmp     al, SEED_PRIORITY
    jb      checkLevel
    cmp     ah, SEED_PRIORITY
    jb      replaceSeed
    cmp     al, ah
    jae     replaceSeed
    ret

checkLevel:
    cmp     ah, SEED_PRIORITY
    jae     done
    mov     al, [ebx].GridCell.level
    cmp     al, BYTE PTR g_seedShift
    jl      done
    jg      replaceSeed

    ; At equal levels use the sign of the 24-bit elevation difference.
    mov     ax, [ebx].GridCell.seed.elevation
    mov     dl, [ebx].GridCell.seed.elevationHigh
    sub     ax, g_seed.elevation
    sbb     dl, g_seed.elevationHigh
    jns     done

replaceSeed:
    mov     eax, DWORD PTR g_seed.texture
    mov     DWORD PTR [ebx].GridCell.seed.texture, eax
    mov     ax, g_seed.elevation
    mov     [ebx].GridCell.seed.elevation, ax
    mov     al, g_seed.elevationHigh
    mov     [ebx].GridCell.seed.elevationHigh, al
    mov     eax, g_seedShift
    mov     [ebx].GridCell.level, al
    or      [ebx].GridCell.seed.flags, CELL_WRITTEN OR CELL_CURRENT_AREA

done:
    ret
StoreCell ENDP
