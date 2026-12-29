; Angles from sines and coordinates

; Angle with the given sine. The cosine only selects the quadrant by its sign.
; FUNCTION: UTIL 0x20aa5b4e
ArcSine PROC USES ebx ecx edx esi edi, sine:WORD, cosine:WORD
    movsx   eax, sine
    movsx   ecx, cosine
    or      eax, eax
    js      negativeSine
    call    InterpolateArcSine
    or      ecx, ecx
    jns     done
    neg     eax

oppositeSide:
    add     eax, HALF_TURN

done:
    ret

negativeSine:
    neg     eax
    jns     inRange
    dec     eax

inRange:
    call    InterpolateArcSine
    or      ecx, ecx
    js      oppositeSide
    neg     eax
    ret
ArcSine ENDP

; Arc sine of EAX from 0 to 7fffh in EAX. The step of the tables becomes smaller towards 1.
; ArcSine passes 8000h for the sine -8000h, which wraps to the first entry of the last table.
; The RET after each jump is unreachable.
; FUNCTION: UTIL 0x20aa5b94
InterpolateArcSine PROC USES ebx ecx edx esi
    cmp     eax, 7800h
    jge     upperPart
    mov     ebx, eax
    sar     ebx, 8
    and     ebx, 7eh
    movsx   esi, g_arcSine[ebx]
    movsx   ecx, g_arcSine[ebx+2]
    sub     ecx, esi
    movsx   ecx, cx
    and     eax, 1ffh
    imul    ecx
    sar     eax, 9
    add     eax, esi
    jmp     done
    ret

upperPart:
    cmp     eax, 7e00h
    jge     topPart
    and     eax, 7ffh
    mov     ebx, eax
    sar     ebx, 6
    and     ebx, 1feh
    movsx   esi, g_arcSineUpper[ebx]
    movsx   ecx, g_arcSineUpper[ebx+2]
    sub     ecx, esi
    and     eax, 7fh
    imul    ecx
    add     eax, eax
    sar     eax, 8
    and     eax, 0ffh
    add     eax, esi
    jmp     done
    ret

topPart:
    and     eax, 1ffh
    mov     ebx, eax
    sar     ebx, 4
    and     ebx, 1eh
    movsx   esi, g_arcSineTop[ebx]
    movsx   ecx, g_arcSineTop[ebx+2]
    sub     ecx, esi
    and     eax, 1fh
    imul    ecx
    sar     eax, 5
    and     eax, 7ffh
    add     eax, esi

done:
    ret
InterpolateArcSine ENDP

; Arc tangent of AX with 16 fraction bits in EAX. Clobbers ECX, EDX and ESI.
; FUNCTION: UTIL 0x20aa5c3d
InterpolateArcTangent PROC
    mov     ecx, eax
    and     ecx, 0ffh
    shl     ecx, 8
    shr     eax, 7
    and     eax, 1feh
    mov     esi, eax
    movsx   eax, g_arcTangent[esi+2]
    sub     ax, g_arcTangent[esi]
    mul     ecx
    sar     eax, 10h
    add     ax, g_arcTangent[esi]
    ret
InterpolateArcTangent ENDP

; Bearing of a vector, clockwise from the positive y axis
; FUNCTION: UTIL 0x20aa5c6d
VectorAngle PROC USES ebx ecx edx esi, x:DWORD, y:DWORD
    mov     eax, x
    mov     ecx, y

    ; Collect the signs. The carry is set for numbers that are not negative.
    xor     ebx, ebx
    cmp     eax, 80000000h
    rcl     ebx, 1
    cmp     ecx, 80000000h
    rcl     ebx, 1
    mov     bh, g_quadrant[ebx]
    xor     bl, bl

    ; Magnitudes
    cdq
    xor     eax, edx
    sub     eax, edx
    xchg    ecx, eax
    cdq
    xor     eax, edx
    sub     eax, edx
    xchg    ecx, eax

    ; Divide the smaller one by the larger one.
    cmp     ecx, eax
    ja      yLarger
    je      equal
    mov     edx, ecx
    mov     ecx, eax
    xor     eax, eax
    div     ecx
    shr     eax, 10h
    call    InterpolateArcTangent
    jmp     addQuadrant

yLarger:
    mov     edx, eax
    xor     eax, eax
    div     ecx
    shr     eax, 10h
    call    InterpolateArcTangent
    neg     eax
    add     eax, QUARTER_TURN
    jmp     addQuadrant

equal:
    mov     eax, QUARTER_TURN / 2

addQuadrant:
    test    bh, 40h
    jne     forward
    neg     eax
    add     eax, QUARTER_TURN

forward:
    sub     eax, ebx
    ret
VectorAngle ENDP
