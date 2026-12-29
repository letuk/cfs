; Remove leading zeros after an optional sign. One digit always remains.
; FUNCTION: NUMERIC 0x20a24aa8
TrimLeadingZeros PROC USES ebx esi edi, text:DWORD
    mov     ecx, text
    mov     bl, BYTE PTR [ecx]
    cmp     bl, MINUS_SIGN
    je      SkipSign
    cmp     bl, PLUS_SIGN
    je      SkipSign
    jmp     CheckZero

SkipSign:
    add     ecx, 1

CheckZero:
    mov     bl, BYTE PTR [ecx]
    cmp     bl, ASCII_ZERO
    jne     Finished
    mov     bl, BYTE PTR [ecx+1]
    cmp     bl, ASCII_ZERO
    jb      Finished
    cmp     bl, ASCII_NINE
    ja      Finished
    push    ecx
    CALL_API string_length, ecx
    pop     ecx
    add     eax, ecx
    mov     edx, ecx

ShiftLeft:
    cmp     edx, eax
    jae     CheckZero
    mov     bl, BYTE PTR [edx+1]
    mov     BYTE PTR [edx], bl
    add     edx, 1
    jmp     ShiftLeft

Finished:
    ret
TrimLeadingZeros ENDP
