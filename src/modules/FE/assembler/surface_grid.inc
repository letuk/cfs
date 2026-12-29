; FUNCTION: FE 0x20731f20
SetGridDetail PROC USES ebx esi edi, bits:DWORD
    LOCK_DATABASE
    mov     g_scanState, SCAN_BEGIN
    mov     ax, WORD PTR bits
    mov     g_gridBits, ax
    call    ComputeGridBounds
    UNLOCK_DATABASE
    ret
SetGridDetail ENDP

; Fills the grid with the default ground, texture 0 around the equator and 9
; elsewhere, unless GLOBAL::fe_mode disables the ground.
; Starts a new search and clears the area marker.
; FUNCTION: FE 0x20731f8d
BeginScan PROC
    call    BeginSearch
    mov     g_scanInterrupted, 0
    mov     edi, ImportTable.global.state
    test    [edi].GLOBAL.fe_mode, SCAN_WITHOUT_GROUND
    jne     done
    call    ComputeGridBounds
    cmp     g_grid, 0
    je      allocateGrid
    jmp     fillGrid

allocateGrid:
    CALL_API memory_alloc, 1, GRID_BYTES, OFFSET g_grid, 1

fillGrid:
    mov     edi, g_grid
    mov     ebx, g_gridSouth
    mov     ecx, FULL_GRID_BITS
    sub     cx, g_gridBits
    mov     edx, g_gridRows

nextRow:
    mov     esi, g_gridColumns

nextCell:
    ; Test the row at full detail. The unsigned test covers both hemispheres.
    mov     eax, DEFAULT_TEXTURE
    push    edx
    mov     edx, ebx
    shl     edx, cl
    add     edx, TROPICAL_HALF_WIDTH
    cmp     edx, 2 * TROPICAL_HALF_WIDTH
    jae     setTexture
    mov     eax, 0

setTexture:
    pop     edx

    ; Write texture, kind and flags, then zero elevation and the default shift.
    stosw
    mov     eax, DEFAULT_KIND
    stosw
    xor     eax, eax
    stosw
    mov     ax, DEFAULT_SHIFT SHL 8
    stosw
    dec     esi
    jne     nextCell
    inc     ebx
    dec     edx
    jne     nextRow

done:
    mov     g_drawnArea, 0
    ret
BeginScan ENDP

; Converts the far scan bounds to cells, rounded outward to even cells. A range
; that does not fit into the grid is replaced by the cells around its center.
; Sets the inclusive grid limits, dimensions and completion flag.
; FUNCTION: FE 0x2073205b
ComputeGridBounds PROC
    mov     edi, ImportTable.global.state
    sub     esp, 2
    push    g_gridBits
    lea     eax, [edi].GLOBAL.far_scan_bound.N
    push    eax
    call    LatitudeToCell
    mov     g_gridNorth, eax
    sub     esp, 2
    push    g_gridBits
    lea     eax, [edi].GLOBAL.far_scan_bound.S
    push    eax
    call    LatitudeToCell
    mov     g_gridSouth, eax
    sub     esp, 2
    push    g_gridBits
    lea     eax, [edi].GLOBAL.far_scan_bound.E
    push    eax
    call    LongitudeToCell
    mov     g_gridEast, eax
    sub     esp, 2
    push    g_gridBits
    lea     eax, [edi].GLOBAL.far_scan_bound.W
    push    eax
    call    LongitudeToCell
    mov     g_gridWest, eax

    ; A turn contains 2 to the power of the grid bits columns.
    movzx   edi, g_gridBits
    mov     g_gridComplete, 0
    mov     ebx, 1
    mov     ecx, edi
    shl     ebx, cl
    mov     g_columnsPerTurn, ebx

roundBounds:
    ; Include both cells of each pair at the edges.
    mov     eax, 0FFFFFFFEh
    and     g_gridSouth, eax
    and     g_gridWest, eax
    mov     eax, 1
    or      g_gridNorth, eax
    or      g_gridEast, eax

    ; Allow for the date line between the west and east edges.
    mov     eax, g_gridEast
    sub     eax, g_gridWest
    jns     countColumns
    add     eax, g_columnsPerTurn

countColumns:
    inc     eax
    mov     g_gridColumns, eax
    mov     ebx, g_gridNorth
    sub     ebx, g_gridSouth
    inc     ebx
    mov     g_gridRows, ebx
    mul     ebx
    or      edx, edx
    jne     reduceGrid
    cmp     eax, MAXIMUM_CELLS
    jb      done

reduceGrid:
    ; Recenter if the product overflows or reaches the allocation limit.
    mov     g_gridComplete, 1
    mov     edi, ImportTable.global.state
    mov     eax, [edi].GLOBAL.far_scan_bound.N
    add     eax, [edi].GLOBAL.far_scan_bound.S
    sar     eax, 1
    mov     g_gridCenterLatitude, eax
    mov     eax, [edi].GLOBAL.far_scan_bound.E
    sub     eax, [edi].GLOBAL.far_scan_bound.W
    shr     eax, 1
    add     eax, [edi].GLOBAL.far_scan_bound.W
    mov     g_gridCenterLongitude, eax
    sub     esp, 2
    push    g_gridBits
    push    OFFSET g_gridCenterLatitude
    call    LatitudeToCell
    add     eax, REDUCED_RADIUS
    mov     g_gridNorth, eax
    sub     eax, 2 * REDUCED_RADIUS
    mov     g_gridSouth, eax
    sub     esp, 2
    push    g_gridBits
    push    OFFSET g_gridCenterLongitude
    call    LongitudeToCell
    add     eax, REDUCED_RADIUS
    mov     ebx, eax
    cmp     eax, g_columnsPerTurn
    jb      setEast
    sub     eax, g_columnsPerTurn

setEast:
    mov     g_gridEast, eax
    sub     ebx, 2 * REDUCED_RADIUS
    jns     setWest
    add     ebx, g_columnsPerTurn

setWest:
    mov     g_gridWest, ebx
    jmp     roundBounds

done:
    ; Zero means the grid was reduced. A full grid leaves 0FFFFh.
    add     g_gridComplete, -1
    ret
ComputeGridBounds ENDP
