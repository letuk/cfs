; Windshield overlay. EDI points to GLOBAL except when it holds the
; starting Y coordinate. DrawStroke preserves both endpoints.
INCLUDE module\common.inc
INCLUDE crash\crash_cracks.inc

PUBLIC DrawCracks, cracks, maxX, maxY

.data
; Negative Y lifts the pen. Negative X ends the list.
; GLOBAL: REALITY 0x20a640d0
cracks CrackPoint <8, PEN_UP + 2>
       CrackPoint <19, 57>
       CrackPoint <9, 96>
       CrackPoint <27, 147>
       CrackPoint <20, PEN_UP + 229>
       CrackPoint <16, 173>
       CrackPoint <46, 96>
       CrackPoint <40, 28>
       CrackPoint <32, 2>
       CrackPoint <48, PEN_UP + 2>
       CrackPoint <40, 28>
       CrackPoint <40, PEN_UP + 256>
       CrackPoint <49, 205>
       CrackPoint <64, 256>
       CrackPoint <238, PEN_UP + 169>
       CrackPoint <240, 256>
       CrackPoint <83, PEN_UP + 72>
       CrackPoint <88, 120>
       CrackPoint <105, 89>
       CrackPoint <108, 26>
       CrackPoint <129, 2>
       CrackPoint <99, PEN_UP + 173>
       CrackPoint <121, 120>
       CrackPoint <12, PEN_UP + 256>
       CrackPoint <49, 161>
       CrackPoint <105, PEN_UP + 89>
       CrackPoint <121, 120>
       CrackPoint <144, 67>
       CrackPoint <160, 147>
       CrackPoint <188, 164>
       CrackPoint <153, PEN_UP + 106>
       CrackPoint <182, 99>
       CrackPoint <163, PEN_UP + 147>
       CrackPoint <150, 188>
       CrackPoint <158, 205>
       CrackPoint <158, 256>
       CrackPoint <150, PEN_UP + 188>
       CrackPoint <131, 217>
       CrackPoint <134, 253>
       CrackPoint <121, PEN_UP + 120>
       CrackPoint <99, 173>
       CrackPoint <107, 217>
       CrackPoint <104, 256>
       CrackPoint <68, PEN_UP + 57>
       CrackPoint <83, 72>
       CrackPoint <91, 48>
       CrackPoint <99, PEN_UP + 173>
       CrackPoint <84, 217>
       CrackPoint <88, 256>
       CrackPoint <99, PEN_UP + 173>
       CrackPoint <80, 144>
       CrackPoint <182, PEN_UP + 99>
       CrackPoint <185, 45>
       CrackPoint <232, 2>
       CrackPoint <185, PEN_UP + 45>
       CrackPoint <177, 2>
       CrackPoint <187, PEN_UP + 144>
       CrackPoint <227, 101>
       CrackPoint <187, PEN_UP + 144>
       CrackPoint <185, 217>
       CrackPoint <176, 256>
       CrackPoint <185, PEN_UP + 217>
       CrackPoint <195, 256>
       CrackPoint <248, PEN_UP + 2>
       CrackPoint <232, 53>
       CrackPoint <200, 108>
       CrackPoint <232, PEN_UP + 53>
       CrackPoint <248, 96>
       CrackPoint <233, 144>
       CrackPoint <238, 169>
       CrackPoint <200, 256>
       CrackPoint <49, PEN_UP + 205>
       CrackPoint <49, 161>
       CrackPoint <73, 24>
       CrackPoint <54, 28>
       CrackPoint <56, 2>
       CrackPoint <233, PEN_UP + 144>
       CrackPoint <256, 164>
       CrackPoint <-1, -1>
; GLOBAL: REALITY 0x20a6420c
maxX DD 0
; GLOBAL: REALITY 0x20a64210
maxY DD 0
; Align the following C data to eight bytes.
alignmentGap DD 0

.code
; FUNCTION: REALITY 0x20a61870
DrawCracks PROC USES ebx esi edi
    LOCAL previousX:DWORD, previousY:DWORD
    mov     edi, ImportTable.global.link
    mov     [edi].GLOBAL.lcolor_intensity, FULL_INTENSITY
    mov     edx, [edi].GLOBAL.pcurrent_viewblock
    cmp     [edx].VIEWBLOCK.view_mode, COCKPIT
    jne     done
    cmp     [edx].VIEWBLOCK.view_type, VIEW_MAP
    je      done

    mov     eax, [edx].VIEWBLOCK.size_x
    add     eax, eax
    dec     eax
    mov     maxX, eax
    mov     eax, [edx].VIEWBLOCK.size_y
    add     eax, eax
    neg     eax
    dec     eax
    mov     maxY, eax
    mov     esi, OFFSET cracks
nextPoint:
    movsx   ebx, [esi].CrackPoint.x
    movsx   ecx, [esi].CrackPoint.y
    add     esi, SIZEOF CrackPoint
    or      ebx, ebx
    js      done
    or      ecx, ecx
    jns     segmentTo
    and     ecx, COORD_MASK
    call    ScalePoint
    mov     previousX, ebx
    mov     previousY, ecx
    jmp     nextPoint

segmentTo:
    push    esi
    push    edi
    call    ScalePoint
    mov     [edi].GLOBAL.color_var, DARK_EDGE
    mov     esi, previousX
    mov     edi, previousY

    ; Four dark strokes at the corners of a two-pixel square.
    dec     ebx
    dec     esi
    call    DrawStroke
    add     ebx, 2
    add     esi, 2
    call    DrawStroke
    dec     ebx
    dec     ecx
    dec     esi
    dec     edi
    call    DrawStroke
    add     ecx, 2
    add     edi, 2
    call    DrawStroke

    ; Highlight the center and carry the unshifted endpoint forward.
    mov     eax, ImportTable.global.link
    mov     [eax].GLOBAL.color_var, LIGHT_EDGE
    dec     ecx
    dec     edi
    call    DrawStroke
    mov     previousX, ebx
    mov     previousY, ecx
    pop     edi
    pop     esi
    jmp     nextPoint
done:
    ret
DrawCracks ENDP

; ESI, EDI = start. EBX, ECX = end. Clip each coordinate independently.
; FUNCTION: REALITY 0x20a61948
DrawStroke PROC USES ebx ecx esi edi
    mov     edx, ImportTable.global.link
    mov     eax, [edx].GLOBAL.pcurrent_viewblock
    mov     edx, [edx].GLOBAL.pcurrent_awind
    lea     edx, [edx].AWIND.offscreen
    mov     eax, ebx
    call    ClipX
    mov     ebx, eax
    mov     eax, ecx
    call    ClipY
    mov     ecx, eax
    mov     eax, esi
    call    ClipX
    mov     esi, eax
    mov     eax, edi
    call    ClipY
    mov     edi, eax
    CALL_MODULE graphics2D, Graphics2DLinkage, drawLine, edx, esi, edi, ebx, ecx
    ret
DrawStroke ENDP

; EAX = pixel coordinate, returns clamped EAX. EDX holds the image.
; FUNCTION: REALITY 0x20a619b4
ClipX PROC
    or      eax, eax
    jns     nonnegative
    mov     eax, 0
nonnegative:
    cmp     eax, maxX
    jb      done
    mov     eax, maxX
done:
    ret
ClipX ENDP

; EAX = pixel coordinate, returns clamped EAX. EDX holds the image.
; FUNCTION: REALITY 0x20a619cb
ClipY PROC
    or      eax, eax
    jns     nonnegative
    mov     eax, 0
nonnegative:
    cmp     eax, maxY
    jb      done
    mov     eax, maxY
done:
    ret
ClipY ENDP

; EDI = GLOBAL. EBX, ECX = point in view units, returned in pixels.
; The view has a negative half-height and a bias at its center.
; FUNCTION: REALITY 0x20a619e2
ScalePoint PROC USES esi
    mov     esi, [edi].GLOBAL.pcurrent_viewblock
    mov     eax, [esi].VIEWBLOCK.size_x
    shl     eax, 1
    mul     ebx
    shr     eax, VIEW_SHIFT
    add     eax, [esi].VIEWBLOCK.bias_x
    sub     eax, [esi].VIEWBLOCK.size_x
    mov     ebx, eax
    mov     eax, [esi].VIEWBLOCK.size_y
    neg     eax
    shl     eax, 1
    mul     ecx
    shr     eax, VIEW_SHIFT
    add     eax, [esi].VIEWBLOCK.bias_y
    add     eax, [esi].VIEWBLOCK.size_y
    mov     ecx, eax
    ret
ScalePoint ENDP

END
