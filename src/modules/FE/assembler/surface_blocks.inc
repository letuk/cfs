; Start at the cell in EBX, row ESI and column EDI. Mark the selected block as emitted.
; Blended blocks fit within 2 by 2 cells. Otherwise the graphics settings select
; a single cell, the largest square or a rectangle up to the size of the grid.
; FUNCTION: FE 0x20732755
EmitBlock PROC
    mov     ax, [ebx].GridCell.seed.texture
    mov     g_blockSeed.texture, ax
    mov     al, [ebx].GridCell.seed.kind
    mov     g_blockSeed.kind, al
    mov     al, [ebx].GridCell.seed.flags
    mov     g_blockSeed.flags, al
    mov     ax, [ebx].GridCell.seed.elevation
    mov     g_blockSeed.elevation, ax
    mov     al, [ebx].GridCell.seed.elevationHigh
    mov     g_blockSeed.elevationHigh, al

    ; The seed bounds now hold the first cell of the block.
    mov     g_seedSouth, esi
    mov     g_seedWest, edi

    ; Blended textures cover at most two cells on each side.
    mov     ecx, 2
    cmp     g_blockSeed.kind, SURFACE_BLENDED
    je      measure
    mov     edi, ImportTable.global.state
    dec     ecx
    test    [edi].GLOBAL.g2d_flags, G2D_SINGLE_CELL
    jne     measure
    inc     ecx
    cmp     [edi].GLOBAL.image_quality, SQUARE_QUALITY
    jge     trySquare
    mov     ecx, MAXIMUM_BLOCK
    jmp     measure

trySquare:
    ; Grow the square until either dimension falls short.
    mov     g_columnLimit, ecx
    mov     g_rowLimit, ecx
    push    ecx
    call    MeasureBlock
    pop     ecx
    cmp     ecx, g_blockColumns
    jne     usePreviousSize
    cmp     ecx, g_blockRows
    jne     usePreviousSize
    inc     ecx
    jmp     trySquare

usePreviousSize:
    dec     ecx

measure:
    mov     g_columnLimit, ecx
    mov     g_rowLimit, ecx
    call    MeasureBlock
    call    ComputeBlockCorners

    ; Mark each cell so that the scan skips the block on its next pass.
    mov     esi, g_seedSouth
    mov     edi, g_seedWest
    mov     ecx, g_blockRows

markRow:
    call    GetGridCell
    mov     eax, g_blockColumns

markCell:
    mov     [ebx].GridCell.level, SURFACE_EMITTED
    add     ebx, SIZEOF GridCell
    dec     ax
    jne     markCell
    inc     esi
    dec     ecx
    jne     markRow
    ret
EmitBlock ENDP

; Finds the largest rectangle of equal seeds within the limits. It starts at the
; first cell and stays within one texture tile.
; Sets g_blockColumns, g_blockRows and the matching borders in g_blockBorders.
; FUNCTION: FE 0x20732828
MeasureBlock PROC
    mov     esi, g_seedSouth
    mov     edi, g_seedWest
    mov     g_blockRows, 1
    mov     g_blockColumns, MAXIMUM_BLOCK - 1

    ; Convert the first cell to the tile coordinates at eight grid bits.
    mov     eax, esi
    mov     ebx, edi
    add     eax, g_gridSouth
    add     ebx, g_gridWest
    mov     ecx, -BAND_BITS
    add     cx, g_gridBits
    sar     eax, cl
    sar     ebx, cl
    mov     g_blockTileRow, ax
    mov     g_blockTileColumn, bx
    or      ax, ax
    jns     findScale
    not     eax

findScale:
    ; Double the tile mask at each latitude threshold.
    xor     ebx, ebx
    mov     ecx, 1

testScaleLimit:
    cmp     ax, g_scaleLimits[ebx]
    jl      measureFirstRow
    add     ecx, ecx
    add     ebx, TYPE g_scaleLimits
    jmp     testScaleLimit

measureFirstRow:
    ; The first row fixes the width and both side borders.
    mov     g_tileMask, cx
    call    GetVerticalBorders
    mov     g_rowVerticalBorders, cl
    mov     g_blockBorders, cl
    call    MeasureRow
    mov     g_rowSideBorders, al
    or      g_blockBorders, al
    mov     g_blockColumns, ecx

nextRow:
    inc     esi
    cmp     esi, g_gridRows
    je      done
    call    InOtherTileRow
    jne     done
    call    GetVerticalBorders
    mov     g_rowVerticalBorders, cl
    call    MeasureRow
    cmp     ecx, g_blockColumns
    jne     done
    cmp     al, g_rowSideBorders
    jne     done
    mov     eax, g_rowLimit
    cmp     g_blockRows, eax
    je      done
    inc     g_blockRows

    ; Only the northern border changes as the block grows.
    mov     al, g_rowVerticalBorders
    and     g_blockBorders, NOT SAME_NORTH
    and     al, SAME_NORTH
    or      g_blockBorders, al
    jmp     nextRow

done:
    ret
MeasureBlock ENDP

; ESI holds the row. ZF is set for a row in the same texture tile.
; FUNCTION: FE 0x2073291b
InOtherTileRow PROC USES ecx
    mov     eax, esi
    add     eax, g_gridSouth
    mov     ecx, -BAND_BITS
    add     cx, g_gridBits
    sar     eax, cl
    xor     ax, g_blockTileRow
    test    g_tileMask, ax
    ret
InOtherTileRow ENDP

; Add diagonal matches to the side flags of a blended block in g_blockCorners.
; Cells outside the grid count as equal.
; FUNCTION: FE 0x20732942
ComputeBlockCorners PROC
    cmp     g_blockSeed.kind, SURFACE_BLENDED
    jne     done

    ; Test a corner only when both adjoining sides already match.
    mov     dl, g_blockBorders
    and     dl, SAME_SIDES
    test    dl, SAME_NORTH
    je      checkNorthWest
    test    dl, SAME_EAST
    je      checkNorthWest
    mov     esi, g_seedSouth
    mov     edi, g_seedWest
    add     esi, g_blockRows
    cmp     esi, g_gridRows
    je      setNorthEast
    add     edi, g_blockColumns
    cmp     edi, g_gridColumns
    je      setNorthEast
    call    MatchesBlock
    jb      checkNorthWest

setNorthEast:
    or      dl, SAME_NORTH_EAST

checkNorthWest:
    test    dl, SAME_NORTH
    je      checkSouthEast
    test    dl, SAME_WEST
    je      checkSouthEast
    mov     esi, g_seedSouth
    mov     edi, g_seedWest
    add     esi, g_blockRows
    cmp     esi, g_gridRows
    je      setNorthWest
    sub     edi, 1
    js      setNorthWest
    call    MatchesBlock
    jb      checkSouthEast

setNorthWest:
    or      dl, SAME_NORTH_WEST

checkSouthEast:
    test    dl, SAME_SOUTH
    je      checkSouthWest
    test    dl, SAME_EAST
    je      checkSouthWest
    mov     esi, g_seedSouth
    mov     edi, g_seedWest
    sub     esi, 1
    js      setSouthEast
    add     edi, g_blockColumns
    cmp     edi, g_gridColumns
    je      setSouthEast
    call    MatchesBlock
    jb      checkSouthWest

setSouthEast:
    or      dl, SAME_SOUTH_EAST

checkSouthWest:
    test    dl, SAME_SOUTH
    je      saveCorners
    test    dl, SAME_WEST
    je      saveCorners
    mov     esi, g_seedSouth
    mov     edi, g_seedWest
    sub     esi, 1
    js      setSouthWest
    sub     edi, 1
    js      setSouthWest
    call    MatchesBlock
    jb      saveCorners

setSouthWest:
    or      dl, SAME_SOUTH_WEST

saveCorners:
    mov     g_blockCorners, dl

done:
    ret
ComputeBlockCorners ENDP

; Counts the cells of a row that can join the block. ESI: row, EDI: column, the
; count is returned in ECX and the west and east borders in AL.
; FUNCTION: FE 0x20732a2b
MeasureRow PROC USES edi
    call    GetWestBorder
    mov     g_rowWestBorder, cl
    xor     ecx, ecx

nextColumn:
    ; Stop at a tile boundary, a width limit or a cell that cannot join.
    mov     eax, edi
    add     eax, g_gridWest
    push    ecx
    mov     ecx, -BAND_BITS
    add     cx, g_gridBits
    sar     ax, cl
    xor     ax, g_blockTileColumn
    test    g_tileMask, ax
    pop     ecx
    jne     endRow
    cmp     ecx, g_columnLimit
    je      endRow
    cmp     ecx, g_blockColumns
    je      endRow
    cmp     edi, g_gridColumns
    je      endRow
    call    MatchesBlock
    jb      endRow
    cmp     [ebx].GridCell.level, SURFACE_EMITTED
    je      endRow
    call    MatchesRowBorders
    jb      endRow
    inc     ecx
    inc     edi
    jmp     nextColumn

endRow:
    ; An empty row leaves AL undefined. Only its count matters.
    or      ecx, ecx
    je      done
    push    ecx
    dec     edi
    call    GetEastBorder
    mov     al, cl
    or      al, g_rowWestBorder
    pop     ecx

done:
    ret
MeasureRow ENDP

; ESI holds the row and EDI the column. CL receives the matching border bits.
; FUNCTION: FE 0x20732aa8
GetVerticalBorders PROC USES ebx
    xor     cl, cl
    cmp     g_blockSeed.kind, SURFACE_BLENDED
    jne     done

    ; Only neighbors in the same tile can match above or below.
    dec     esi
    js      checkNorth
    call    InOtherTileRow
    jne     checkNorth
    call    MatchesBlock
    jb      checkNorth
    or      cl, SAME_SOUTH

checkNorth:
    add     esi, 2
    cmp     esi, g_gridRows
    je      restoreRow
    call    InOtherTileRow
    jne     restoreRow
    call    MatchesBlock
    jb      restoreRow
    or      cl, SAME_NORTH

restoreRow:
    dec     esi

done:
    ret
GetVerticalBorders ENDP

; ESI holds the row and EDI the column. CL receives the matching border bits.
; The east edge of the grid counts as a match.
; FUNCTION: FE 0x20732ae7
GetEastBorder PROC USES ebx
    xor     cl, cl
    cmp     g_blockSeed.kind, SURFACE_BLENDED
    jne     done
    inc     edi
    cmp     edi, g_gridColumns
    je      matchEast
    call    MatchesBlock
    jb      restoreColumn

matchEast:
    or      cl, SAME_EAST

restoreColumn:
    dec     edi

done:
    ret
GetEastBorder ENDP

; ESI holds the row and EDI the column. CL receives the matching border bits.
; The west edge of the grid counts as a match.
; FUNCTION: FE 0x20732b09
GetWestBorder PROC USES ebx
    xor     cl, cl
    cmp     g_blockSeed.kind, SURFACE_BLENDED
    jne     done
    dec     edi
    js      matchWest
    call    MatchesBlock
    jb      restoreColumn

matchWest:
    or      cl, SAME_WEST

restoreColumn:
    inc     edi

done:
    ret
GetWestBorder ENDP

; Compares a cell with g_blockSeed except for the flags. ESI: row, EDI: column, the
; carry flag is set if it differs and EBX returns the cell.
; FUNCTION: FE 0x20732b25
MatchesBlock PROC
    push    edx
    call    GetGridCell
    pop     edx
    mov     ax, g_blockSeed.texture
    cmp     [ebx].GridCell.seed.texture, ax
    jne     different
    mov     al, g_blockSeed.kind
    cmp     [ebx].GridCell.seed.kind, al
    jne     different
    mov     ax, g_blockSeed.elevation
    cmp     [ebx].GridCell.seed.elevation, ax
    jne     different
    mov     al, g_blockSeed.elevationHigh
    cmp     [ebx].GridCell.seed.elevationHigh, al
    jne     different
    clc
    ret

different:
    stc
    ret
MatchesBlock ENDP

; EBX: cell, ESI: row, EDI: column, the carry flag is set if the borders differ.
; FUNCTION: FE 0x20732b5b
MatchesRowBorders PROC
    push    ecx

    ; Only blended cells need the same north and south borders.
    mov     al, g_blockSeed.kind
    cmp     [ebx].GridCell.seed.kind, SURFACE_BLENDED
    jne     match
    call    GetVerticalBorders
    cmp     cl, g_rowVerticalBorders
    jne     different

match:
    pop     ecx
    clc
    ret

different:
    pop     ecx
    stc
    ret
MatchesRowBorders ENDP

; Write the block at its center and return the command length in ECX.
; FUNCTION: FE 0x20732b7a
WriteSurfaceCommand PROC command:DWORD
    ; Write the command opcodes and lengths. Offset 12h keeps its old value.
    mov     edi, command
    mov     [edi].SurfaceCommand.origin, ORIGIN_OPCODE
    mov     [edi].SurfaceCommand.originSize, ORIGIN_SIZE
    mov     [edi].SurfaceCommand.scale, SCALE_OPCODE
    mov     [edi].SurfaceCommand.scaleEnd, SCALE_END_OPCODE
    mov     [edi].SurfaceCommand.surface, SURFACE_OPCODE
    mov     [edi].SurfaceCommand.surfaceSize, SURFACE_SIZE
    mov     [edi].SurfaceCommand.position, POSITION_OPCODE
    mov     [edi].SurfaceCommand.texture, TEXTURE_OPCODE
    mov     [edi].SurfaceCommand.endOpcode, END_OPCODE
    mov     [edi].SurfaceCommand.unknown0e, 0
    mov     [edi].SurfaceCommand.unknown10, 0
    call    ComputeGridScale
    mov     [edi].SurfaceCommand.gridScale, eax

    ; A blended texture uses its high byte for the neighbor flags.
    mov     ax, g_blockSeed.texture
    mov     dl, g_blockSeed.kind
    mov     dh, g_blockSeed.flags
    cmp     dl, SURFACE_BLENDED
    jne     storeTexture
    mov     ah, g_blockCorners

storeTexture:
    mov     [edi].SurfaceCommand.textureNumber, ax
    mov     WORD PTR [edi].SurfaceCommand.kind, dx

    ; Scale the dimensions by the number of texture units per cell.
    mov     cx, g_gridBits
    sub     cx, g_scaleBits
    mov     eax, TEXTURE_SIZE
    shr     eax, cl
    push    eax
    mul     g_blockColumns
    mov     [edi].SurfaceCommand.blockWidth, eax
    pop     eax
    mul     g_blockRows
    mov     [edi].SurfaceCommand.height, eax

    ; The command always numbers cells at full grid detail.
    mov     cl, FULL_GRID_BITS
    sub     cl, BYTE PTR g_gridBits
    mov     eax, g_gridSouth
    add     eax, g_seedSouth
    shl     eax, cl
    mov     [edi].SurfaceCommand.row, ax
    mov     eax, g_gridWest
    add     eax, g_seedWest
    shl     eax, cl
    mov     [edi].SurfaceCommand.column, ax

    ; Average the south and north borders as signed 48-bit latitudes.
    mov     edx, g_gridSouth
    add     edx, g_seedSouth
    push    OFFSET g_commandLatitude
    sub     esp, 2
    push    g_gridBits
    sub     esp, 2
    push    dx
    call    CellToLatitude
    push    g_commandLatitude.i
    push    g_commandLatitude.f
    mov     edx, g_gridSouth
    add     edx, g_seedSouth
    add     edx, g_blockRows
    push    OFFSET g_commandLatitude
    sub     esp, 2
    push    g_gridBits
    sub     esp, 2
    push    dx
    call    CellToLatitude
    pop     bx
    add     bx, g_commandLatitude.f
    pop     eax
    adc     eax, g_commandLatitude.i
    sar     eax, 1
    rcr     bx, 1
    mov     edi, command
    mov     [edi].SurfaceCommand.latitudeFraction, bx
    mov     [edi].SurfaceCommand.latitude, eax

    ; Take half the unsigned span from the west edge to allow for wraparound.
    mov     edx, g_gridWest
    add     edx, g_seedWest
    push    OFFSET g_commandLongitude
    sub     esp, 2
    push    g_gridBits
    sub     esp, 2
    push    dx
    call    CellToLongitude
    mov     edx, g_commandLongitude.hi
    shr     edx, LONGITUDE_BITS
    push    edx
    mov     edx, g_gridWest
    add     edx, g_seedWest
    add     edx, g_blockColumns
    push    OFFSET g_commandLongitude
    sub     esp, 2
    push    g_gridBits
    sub     esp, 2
    push    dx
    call    CellToLongitude
    mov     edx, g_commandLongitude.hi
    shr     edx, LONGITUDE_BITS
    xor     ax, ax
    xor     cx, cx
    pop     ebx
    sub     dx, bx
    shr     dx, 1
    rcr     ax, 1
    add     dx, bx
    mov     edi, command

    ; Retail writes the fraction twice and leaves longitudeLow untouched.
    ; An odd span puts the half unit in the fraction instead of longitudeLow.
    mov     [edi].SurfaceCommand.longitudeFraction, cx
    mov     [edi].SurfaceCommand.longitudeFraction, ax
    mov     [edi].SurfaceCommand.longitudeHigh, dx
    xor     cl, cl

    ; Expand the signed elevation from units of 1/256 meter.
    mov     ch, BYTE PTR g_blockSeed.elevation
    mov     ax, WORD PTR g_blockSeed.elevation+1
    cwd
    mov     edi, command
    mov     [edi].SurfaceCommand.elevationFraction, cx
    mov     [edi].SurfaceCommand.elevation, ax
    mov     [edi].SurfaceCommand.altitudeFraction, cx
    mov     [edi].SurfaceCommand.altitude, ax
    mov     [edi].SurfaceCommand.altitudeSign, dx
    mov     [edi].SurfaceCommand.unknown40, 0
    mov     ecx, SIZEOF SurfaceCommand
    ret
WriteSurfaceCommand ENDP

; Texture scale for the latitude of the block. Also sets g_scaleBits.
; Returns the scale in EAX.
; FUNCTION: FE 0x20732d78
ComputeGridScale PROC USES edi
    mov     eax, g_gridSouth
    add     eax, g_seedSouth
    jns     findBand

    ; South of the equator use the northernmost cell of the block.
    add     eax, g_blockRows
    dec     eax
    not     eax

findBand:
    mov     cx, g_gridBits
    sub     cx, BAND_BITS
    shr     eax, cl
    push    eax

    ; Each threshold halves the scale and removes a bit of detail.
    mov     g_scaleBits, FULL_GRID_BITS
    mov     ecx, FULL_GRID_SCALE
    mov     edi, OFFSET g_scaleLimits

testLimit:
    cmp     ax, WORD PTR [edi]
    jl      scaleHeight
    add     edi, TYPE g_scaleLimits
    shr     ecx, 1
    dec     g_scaleBits
    cmp     edi, OFFSET g_scaleLimits + SCALE_LEVELS * TYPE g_scaleLimits
    jne     testLimit

scaleHeight:
    ; Divide by the height of the latitude band in meters.
    xor     edx, edx
    xor     ebx, ebx
    pop     ebx
    add     ebx, ebx
    add     ebx, ebx
    mov     eax, g_latitudeBandHeights[ebx]
    xchg    eax, ecx
    div     ecx
    ret
ComputeGridScale ENDP

; Types 7 to 9 and 10 to 12 have the layouts of 4 to 6. EAX receives the size.
; CX receives the header length in bytes. Type 13 has an extra distance byte.
; FUNCTION: FE 0x20732ddd
GetObjectSize PROC
    mov     cx, SIZEOF ObjectRecord
    mov     bl, g_record.recordType
    cmp     bl, OBJECT_RANGED
    je      rangedObject
    cmp     bl, OBJECT_LONG
    je      longSize

    ; Reduce the three groups to the first set of size codes.
    cmp     bl, OBJECT_GROUP3
    jl      checkSecondGroup
    sub     bl, OBJECT_GROUP3 - OBJECT_GROUP1

checkSecondGroup:
    cmp     bl, OBJECT_GROUP2
    jl      readSize
    sub     bl, OBJECT_GROUP2 - OBJECT_GROUP1

readSize:
    ; Fetch four bytes, then trim the size and header for shorter fields.
    mov     eax, (ObjectRecord PTR g_record).size32
    cmp     bl, OBJECT_SIZE16
    jg      done
    je      wordSize
    xor     ah, ah
    dec     cx

wordSize:
    and     eax, 0FFFFh
    sub     cx, 2

done:
    ret

rangedObject:
    xor     eax, eax
    mov     ax, (ObjectRecord PTR g_record).ranged.size16
    dec     cx
    ret

longSize:
    mov     bl, OBJECT_SIZE32
    jmp     readSize
GetObjectSize ENDP
