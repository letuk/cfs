; Square roots

; Square root of an unsigned 64-bit number. FILD reads signed numbers, so larger ones are
; divided by four first.
; FUNCTION: UTIL 0x20aa5a5b
SquareRoot64 PROC USES ebx edx, square:DWORD
    LOCAL root:FIXED64

    mov     ebx, square
    mov     edx, [ebx].FIXED64.highPart
    or      edx, edx
    jns     positive
    mov     eax, [ebx].FIXED64.lowPart
    shrd    eax, edx, 2
    shr     edx, 2
    mov     root.highPart, edx
    mov     root.lowPart, eax
    fild    QWORD PTR root
    fsqrt
    fistp   QWORD PTR root
    fwait
    mov     eax, root.lowPart
    add     eax, eax
    ret

positive:
    fild    QWORD PTR [ebx]
    fsqrt
    fistp   QWORD PTR root
    fwait
    mov     eax, root.lowPart
    ret
SquareRoot64 ENDP

; The largest results are rounded up to 10000h. Subtract the carry to stay within 16 bits.
; FUNCTION: UTIL 0x20aa5aa1
SquareRoot32 PROC USES ebx edx, square:DWORD
    LOCAL root:FIXED64

    xor     edx, edx
    mov     eax, square
    mov     root.highPart, edx
    mov     root.lowPart, eax
    fild    QWORD PTR root
    fsqrt
    fistp   QWORD PTR root
    fwait
    mov     eax, root.lowPart
    xor     edx, edx
    shld    edx, eax, 10h
    sub     eax, edx
    ret
SquareRoot32 ENDP

; The same within 8 bits
; FUNCTION: UTIL 0x20aa5ace
SquareRoot16 PROC USES edx, square:WORD
    LOCAL root:DWORD

    movzx   eax, square
    mov     root, eax
    fild    root
    fsqrt
    fistp   root
    fwait
    mov     eax, root
    xor     edx, edx
    shld    edx, eax, 18h
    sub     eax, edx
    ret
SquareRoot16 ENDP
