; Carry set means the boxes are disjoint. EAX holds a difference from the test.
; No caller is known.
; FUNCTION: FE 0x20732e2a
BoundsOverlap PROC USES ebx esi edi, a:DWORD, b:DWORD
    mov     ebx, a
    mov     edi, b
    call    BoundsIntersect
    ret
BoundsOverlap ENDP

; EBX and EDI point to boxes A and B. Carry is set if they do not meet.
; FUNCTION: FE 0x20732e42
BoundsIntersect PROC

    ; The south edge of A must lie strictly below the north edge of B.
    mov     eax, [ebx].BOUNDBOX.N
    sub     eax, [edi].BOUNDBOX.S
    js      disjoint
    mov     eax, [ebx].BOUNDBOX.S
    sub     eax, [edi].BOUNDBOX.N
    jns     disjoint

    ; Measure eastward from the west edge of B so that longitude can wrap.
    mov     ecx, [edi].BOUNDBOX.W
    mov     esi, [ebx].BOUNDBOX.W
    mov     edx, [ebx].BOUNDBOX.E
    sub     esi, ecx
    sub     edx, ecx
    sub     edx, esi
    jb      overlap
    mov     eax, [edi].BOUNDBOX.E
    sub     eax, ecx
    sub     eax, esi
    ret

overlap:
    clc
    ret

disjoint:
    stc
    ret
BoundsIntersect ENDP

; EBX points to packed bounds. Carry is set outside the far scan bounds.
; FUNCTION: FE 0x20732e6d
Bounds24InScanBounds PROC
    mov     edi, ImportTable.global.state

    ; Compare latitudes in units of two meters.
    mov     edx, [edi].GLOBAL.far_scan_bound.N
    sar     edx, 1
    mov     al, [ebx].MapBounds24.south.highByte
    cbw
    shl     eax, 16
    mov     ax, [ebx].MapBounds24.south.lowPart
    sub     edx, eax
    js      disjoint
    mov     edx, [edi].GLOBAL.far_scan_bound.S
    sar     edx, 1
    mov     al, [ebx].MapBounds24.north.highByte
    cbw
    shl     eax, 16
    mov     ax, [ebx].MapBounds24.north.lowPart
    sub     edx, eax
    jns     disjoint

    ; Each longitude load includes the preceding byte. Mask it off.
    mov     ecx, DWORD PTR [ebx].MapBounds24.east.highByte
    and     ecx, LONGITUDE_MASK
    mov     edx, [edi].GLOBAL.far_scan_bound.W
    mov     eax, [edi].GLOBAL.far_scan_bound.E
    sub     edx, ecx
    sub     eax, ecx
    sub     eax, edx
    jb      overlap
    mov     eax, DWORD PTR [ebx].MapBounds24.south.highByte
    and     eax, LONGITUDE_MASK
    sub     eax, ecx
    sub     eax, edx
    ret

overlap:
    clc
    ret

disjoint:
    stc
    ret
Bounds24InScanBounds ENDP

; ESI points to the file. Carry is set if the file is outside the far scan bounds.
; FUNCTION: FE 0x20732ed0
FileInScanBounds PROC
    mov     edi, ImportTable.global.state
    lea     ebx, [edi].GLOBAL.far_scan_bound
    lea     edi, [esi].SceneryFile.bounds
    push    esi
    call    BoundsIntersect
    pop     esi
    ret
FileInScanBounds ENDP

; Return one in EAX for a point inside the bounds, including the edges.
; FUNCTION: FE 0x20732eea
BoundsContain PROC USES ebx esi edi, bounds:DWORD, point:DWORD
    mov     esi, bounds
    mov     edi, point
    call    PointInBounds
    jb      outside
    mov     eax, 1
    jmp     done

outside:
    mov     eax, 0

done:
    ret
BoundsContain ENDP

; ESI points to the bounds and EDI to the point. Carry is set if it is outside.
; FUNCTION: FE 0x20732f10
PointInBounds PROC
    mov     eax, [esi].BOUNDBOX.N
    sub     eax, [edi].MapPoint.latitude
    js      outside
    mov     eax, [edi].MapPoint.latitude
    sub     eax, [esi].BOUNDBOX.S
    js      outside

    ; Compare unsigned distances from the west edge.
    mov     ecx, [edi].MapPoint.longitude
    mov     eax, [esi].BOUNDBOX.E
    sub     eax, [esi].BOUNDBOX.W
    sub     ecx, [esi].BOUNDBOX.W
    sub     eax, ecx
    ret

outside:
    stc
    ret
PointInBounds ENDP

; ESI points to the bounds and EDI to the point. Carry is set if it is outside.
; The north test uses only the sign of the 24-bit difference.
; FUNCTION: FE 0x20732f2e
Point24InBounds PROC
    mov     ax, WORD PTR [esi].BOUNDBOX.N
    mov     dx, WORD PTR [esi].BOUNDBOX.N+2
    sar     dx, 1
    rcr     ax, 1
    sub     ax, [edi].MapPoint24.latitude.lowPart
    sbb     dl, [edi].MapPoint24.latitude.highByte
    js      outside

    ; Double the signed latitude for the south test in meters.
    mov     al, [edi].MapPoint24.latitude.highByte
    cbw
    mov     dx, ax
    mov     ax, [edi].MapPoint24.latitude.lowPart
    add     ax, ax
    adc     dx, dx
    sub     ax, WORD PTR [esi].BOUNDBOX.S
    sbb     dx, WORD PTR [esi].BOUNDBOX.S+2
    js      outside

    ; Form the longitude in BX:CX with its low byte clear.
    mov     ch, BYTE PTR [edi].MapPoint24.longitude.lowPart
    xor     cl, cl
    mov     bx, WORD PTR [edi].MapPoint24.longitude.lowPart+1
    mov     ax, WORD PTR [esi].BOUNDBOX.E
    mov     dx, WORD PTR [esi].BOUNDBOX.E+2
    sub     ax, WORD PTR [esi].BOUNDBOX.W
    sbb     dx, WORD PTR [esi].BOUNDBOX.W+2
    sub     cx, WORD PTR [esi].BOUNDBOX.W
    sbb     bx, WORD PTR [esi].BOUNDBOX.W+2
    sub     ax, cx
    sbb     dx, bx
    ret

outside:
    stc
    ret
Point24InBounds ENDP

; ESI and EDI are the zero-based row and column. Returns the cell address in EBX.
; FUNCTION: FE 0x20732f88
GetGridCell PROC
    mov     eax, g_gridColumns
    mul     esi
    add     eax, edi
    mov     ebx, SIZEOF GridCell
    mul     ebx
    mov     ebx, g_grid
    add     ebx, eax
    ret
GetGridCell ENDP
