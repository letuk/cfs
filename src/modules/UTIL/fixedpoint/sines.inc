; Sine, cosine and their inverse functions. Results are interpolated from tables.

; Cosine of an angle from 0 to 4000h in EBX. Returns 0 to 7fffh in EAX.
; FUNCTION: UTIL 0x20aa5916
InterpolateCosine PROC USES ebx ecx edx esi edi
    and     ebx, 0ffffh
    mov     eax, ebx

    ; EBX = offset of the entry
    add     ebx, ebx
    and     ebx, 0ffffh
    shr     ebx, 8
    add     ebx, ebx
    add     ebx, ebx
    and     ebx, 0ffffh
    movsx   esi, WORD PTR g_cosine[ebx+2]
    movsx   ecx, WORD PTR g_cosine[ebx+6]
    sub     ecx, esi
    and     eax, 7fh
    movsx   ecx, cx
    imul    ecx
    add     eax, eax
    adc     edx, edx
    sar     eax, 8
    add     eax, esi
    and     eax, 0ffffh
    shr     eax, 1
    ret
InterpolateCosine ENDP

; Store sine and cosine with 15 fraction bits. Either address can be zero.
; FUNCTION: UTIL 0x20aa5966
SinCos PROC USES eax ebx ecx edx, angle:WORD, sine:DWORD, cosine:DWORD
    LOCAL positiveSine:WORD, positiveCosine:WORD

    movsx   ebx, angle
    mov     edx, ebx
    or      ebx, ebx
    js      negativeAngle
    cmp     ebx, QUARTER_TURN
    jle     firstQuadrant

    ; cos(a) = -cos(180 - a), sin(a) = cos(a - 90)
    add     ebx, -HALF_TURN
    neg     ebx
    call    InterpolateCosine
    neg     eax
    mov     ecx, eax
    mov     ebx, edx
    sub     ebx, QUARTER_TURN
    call    InterpolateCosine
    jmp     store

firstQuadrant:
    call    InterpolateCosine
    mov     ecx, eax
    mov     ebx, QUARTER_TURN
    sub     ebx, edx
    call    InterpolateCosine
    jmp     store

negativeAngle:
    neg     ebx
    cmp     ebx, HALF_TURN
    jne     inRange
    mov     ebx, HALF_TURN - 1

inRange:
    INVOKE  SinCos, bx, ADDR positiveSine, ADDR positiveCosine
    movsx   eax, positiveSine
    movsx   ecx, positiveCosine
    neg     eax

store:
    mov     ebx, sine
    or      ebx, ebx
    je      noSine
    mov     WORD PTR [ebx], ax

noSine:
    mov     ebx, cosine
    or      ebx, ebx
    je      done
    mov     WORD PTR [ebx], cx

done:
    ret
SinCos ENDP
