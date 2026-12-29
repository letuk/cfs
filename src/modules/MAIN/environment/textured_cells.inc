; Drawing of one cell and of the rows of a column.

; Draw one occupied cell at EAX, ECX, EDX (X, Y, Z in G3D coordinates).
; BX holds the texture column and row. Preserve position and EBP.
; Clobbers ESI, DI and the high half of EBX. A gap only changes ESI and EBX.
; FUNCTION: MAIN 0x20938f80
DrawCloudCell PROC
    push    eax
    mov     al, g_cloudThreshold.drawing
    movzx   ebx, bx
    mov     esi, g_textureMap
    cmp     [esi+ebx], al
    pop     eax
    jae     drawCell
    ret

drawCell:
    ; Preserve the caller's position and loop counter only for occupied cells.
    push    ebp
    push    eax
    push    ecx
    push    edx
    push    ebx

    ; Select the palette block by height and whether the viewer is inside.
    push    eax
    mov     al, [esi+ebx]
    CloudLevel g_cloudThreshold.drawing
    mov     di, ax
    movzx   ebp, ax
    add     ebp, ebp
    push    ebp
    add     ebp, ebp
    mov     eax, ImportTable.global.state
    cmp     [eax].GLOBAL.inside_clouds, 0
    je      chooseParity
    add     ebp, HEIGHT_COUNT * PARITY_COUNT

chooseParity:
    ; Column parity is the high bit of the pair, row parity the low bit.
    mov     ax, bx
    and     ax, CELL_PARITY_MASK
    add     al, al
    or      al, ah
    movzx   eax, al
    add     ebp, eax
    mov     al, g_cloudPalette[ebp]
    mov     BYTE PTR cellColor.value, al

    ; The saved index is twice the level. Scale it again for a DWORD pointer.
    pop     ebp
    mov     ebp, g_heightVectors[ebp * TYPE WORD]

    mov     g_cellFaces.south, 1
    mov     g_cellFaces.north, 1
    mov     g_cellFaces.east, 1
    mov     g_cellFaces.west, 1
    mov     g_cellFaces.top, 1

    ; getVertices leaves ECX and EDX intact here, so only X needs reloading.
    CALL_MODULE graphics3d, Graphics3DLinkage, getVertices
    mov     esi, eax
    pop     eax

    ; Walk the four corners in order. Each supplies two wall endpoints,
    ; one top point before lifting and one fixed bottom point.
    StorePoint 0
    StorePoint 7
    StorePoint 8
    StorePoint 12

    ; Points 100 to 104 duplicate corner 8. Points 105 to 108 duplicate
    ; corner 11. No cell polygon uses them. The flat cloud patches define
    ; their own points starting at 100. The purpose of the copies is unknown.
    StorePoint 100
    StorePoint 101
    StorePoint 102
    StorePoint 103
    StorePoint 104

    AddVector eax, ecx, edx, g_columnStep
    StorePoint 1
    StorePoint 2
    StorePoint 9
    StorePoint 13

    AddVector eax, ecx, edx, g_rowStep
    StorePoint 3
    StorePoint 4
    StorePoint 10
    StorePoint 14

    SubtractVector eax, ecx, edx, g_columnStep
    StorePoint 5
    StorePoint 6
    StorePoint 11
    StorePoint 15

    StorePoint 105
    StorePoint 106
    StorePoint 107
    StorePoint 108

    ; Raise the top and its copies by the selected height vector.
    LoadVector eax, ecx, edx, [ebp].XYZ32
    AddToPoint 8
    AddToPoint 9
    AddToPoint 10
    AddToPoint 11

    AddToPoint 100
    AddToPoint 101
    AddToPoint 102
    AddToPoint 103
    AddToPoint 104
    AddToPoint 105
    AddToPoint 106
    AddToPoint 107
    AddToPoint 108

    ; Suppress the top when the height limit minus the viewer's Y is
    ; nonnegative. The scenery draws the bottom for negative Y.
    push    ebx
    movzx   ebx, di
    shl     ebx, DWORD_INDEX_BITS
    mov     eax, g_heightLimits[ebx]
    push    edi
    mov     edi, ImportTable.global.state
    sub     eax, [edi].GLOBAL.visual_position.y
    pop     edi
    js      checkSides
    mov     g_cellFaces.top, 0

checkSides:
    pop     ebx

    ; Each byte wraps independently at the edge of the texture.
    CheckNeighbor  0, -1, north, 0
    CheckNeighbor  1,  0, east,  2
    CheckNeighbor  0,  1, south, 4
    CheckNeighbor -1,  0, west,  6

    CALL_MODULE graphics3d, Graphics3DLinkage, runScenery, OFFSET g_cellScenery
    pop     ebx
    pop     edx
    pop     ecx
    pop     eax
    pop     ebp
    ret
DrawCloudCell ENDP

; Draw rows -16 through -1 relative to the viewer, in increasing order.
; EAX, ECX, EDX hold the center position in G3D coordinates and BX the cell.
; Preserve those inputs. Clobber BP, ESI and DI.
; FUNCTION: MAIN 0x209394c0
DrawForwardRows PROC USES eax ecx edx ebx
    mov     g_cellFaces.leadingRow, 1
    mov     g_cellFaces.trailingRow, 0
    mov     bp, GRID_RADIUS
    SubtractVector eax, ecx, edx, g_rowSpan
    sub     bh, GRID_RADIUS

nextRow:
    call    DrawCloudCell
    AddVector eax, ecx, edx, g_rowStep
    inc     bh
    dec     bp
    jg      nextRow
    ret
DrawForwardRows ENDP

; Draw rows +16 through 0 relative to the viewer, in decreasing order.
; EAX, ECX, EDX hold the center position in G3D coordinates and BX the cell.
; Preserve those inputs. Clobber BP, ESI and DI.
; FUNCTION: MAIN 0x20939511
DrawReverseRows PROC USES eax ecx edx ebx
    mov     g_cellFaces.leadingRow, 0
    mov     g_cellFaces.trailingRow, 1
    mov     bp, GRID_RADIUS
    AddVector eax, ecx, edx, g_rowSpan
    add     bh, GRID_RADIUS

nextRow:
    call    DrawCloudCell
    SubtractVector eax, ecx, edx, g_rowStep
    dec     bh
    dec     bp
    jge     nextRow
    ret
DrawReverseRows ENDP
