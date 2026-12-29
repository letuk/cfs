; Division of 48-bit numbers

; Divide a 48-bit number by a factor with 15 fraction bits. Large quotients lose their upper
; bits.
; FUNCTION: UTIL 0x20aa59fe
DivideFixed48 PROC USES eax ebx ecx edx esi, value:DWORD, divisor:WORD, quotient:DWORD
    mov     ebx, value
    mov     eax, [ebx].FIXED48.whole
    movsx   esi, [ebx].FIXED48.fraction
    movzx   ecx, divisor
    or      eax, eax
    jns     valuePositive
    not     eax
    neg     esi
    sbb     eax, -1

valuePositive:
    push    ebx
    xor     edx, edx
    div     ecx
    mov     ebx, eax
    xor     eax, eax
    shrd    eax, esi, 10h
    div     ecx
    movsx   edx, bx
    sar     edx, 1
    rcr     eax, 1
    pop     ebx
    mov     ecx, [ebx].FIXED48.whole
    or      ecx, ecx
    jns     store
    not     edx
    neg     eax
    sbb     edx, -1

store:
    mov     ebx, quotient
    shld    edx, eax, 10h
    mov     [ebx].FIXED48.whole, edx
    mov     [ebx].FIXED48.fraction, ax
    ret
DivideFixed48 ENDP
