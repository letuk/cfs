; WriteFixed<fraction bits>Digits<whole digits>. EAX holds an unsigned fixed-point
; number, for six digits EDX:EAX. EDI is advanced. The entries of a group jump into
; the last procedure at the first digit they need. The fraction is truncated.

; FUNCTION: NUMERIC 0x20a246fa
WriteFixed4Digits4 PROC
    push    eax
    shr     eax, 4
    jmp     Fixed4Whole4
WriteFixed4Digits4 ENDP

; FUNCTION: NUMERIC 0x20a24700
WriteFixed4Digits3 PROC
    push    eax
    shr     eax, 4
    jmp     Fixed4Whole3
WriteFixed4Digits3 ENDP

; FUNCTION: NUMERIC 0x20a24706
WriteFixed4Digits2 PROC
    push    eax
    shr     eax, 4
    jmp     Fixed4Whole2
WriteFixed4Digits2 ENDP

; FUNCTION: NUMERIC 0x20a2470c
WriteFixed4Digits1 PROC
    push    eax
    shr     eax, 4
    jmp     Fixed4Whole1

Fixed4Whole4::
    call    WriteDigitOf4

Fixed4Whole3::
    call    WriteDigitOf3

Fixed4Whole2::
    call    WriteDigitOf2

Fixed4Whole1:
    call    WriteLastDigit
    mov     BYTE PTR [edi], DECIMAL_POINT
    inc     edi
    pop     eax
    and     eax, 0Fh
    mul     g_ten
    shr     eax, 4
    call    WriteLastDigit
    ret
WriteFixed4Digits1 ENDP

; FUNCTION: NUMERIC 0x20a2473d
WriteFixed8Digits6 PROC
    push    eax
    shrd    eax, edx, 8
    jmp     Fixed8Whole6
WriteFixed8Digits6 ENDP

; FUNCTION: NUMERIC 0x20a24744
WriteFixed8Digits3 PROC
    push    eax
    shr     eax, 8
    jmp     Fixed8Whole3
WriteFixed8Digits3 ENDP

; FUNCTION: NUMERIC 0x20a2474a
WriteFixed8Digits2 PROC
    push    eax
    shr     eax, 8
    jmp     Fixed8Whole2
WriteFixed8Digits2 ENDP

; FUNCTION: NUMERIC 0x20a24750
WriteFixed8Digits1 PROC
    push    eax
    shr     eax, 8
    jmp     Fixed8Whole1

Fixed8Whole6::
    call    WriteDigitOf6
    call    WriteDigitOf5
    call    WriteDigitOf4

Fixed8Whole3::
    call    WriteDigitOf3

Fixed8Whole2::
    call    WriteDigitOf2

Fixed8Whole1:
    call    WriteLastDigit
    mov     BYTE PTR [edi], DECIMAL_POINT
    inc     edi
    pop     eax
    and     eax, 0FFh
    mul     g_hundred
    shr     eax, 8
    call    WriteDigits2
    ret
WriteFixed8Digits1 ENDP

; FUNCTION: NUMERIC 0x20a2478d
WriteFixed12Digits2 PROC
    push    eax
    shr     eax, 0Ch
    jmp     Fixed12Whole2
WriteFixed12Digits2 ENDP

; FUNCTION: NUMERIC 0x20a24793
WriteFixed12Digits1 PROC
    push    eax
    shr     eax, 0Ch
    jmp     Fixed12Whole1

Fixed12Whole2::
    call    WriteDigitOf2

Fixed12Whole1:
    call    WriteLastDigit
    mov     BYTE PTR [edi], DECIMAL_POINT
    inc     edi
    pop     eax
    and     eax, 0FFFh
    mul     g_thousand
    shr     eax, 0Ch
    call    WriteDigits3
    ret
WriteFixed12Digits1 ENDP

; FUNCTION: NUMERIC 0x20a247bc
WriteFixed16Digits5 PROC
    push    eax
    shr     eax, 10h
    jmp     Fixed16Whole5
WriteFixed16Digits5 ENDP

; FUNCTION: NUMERIC 0x20a247c2
WriteFixed16Digits4 PROC
    push    eax
    shr     eax, 10h
    jmp     Fixed16Whole4
WriteFixed16Digits4 ENDP

; FUNCTION: NUMERIC 0x20a247c8
WriteFixed16Digits3 PROC
    push    eax
    shr     eax, 10h
    jmp     Fixed16Whole3
WriteFixed16Digits3 ENDP

; FUNCTION: NUMERIC 0x20a247ce
WriteFixed16Digits2 PROC
    push    eax
    shr     eax, 10h
    jmp     Fixed16Whole2
WriteFixed16Digits2 ENDP

; FUNCTION: NUMERIC 0x20a247d4
WriteFixed16Digits1 PROC
    push    eax
    shr     eax, 10h
    jmp     Fixed16Whole1

Fixed16Whole5::
    call    WriteDigitOf5

Fixed16Whole4::
    call    WriteDigitOf4

Fixed16Whole3::
    call    WriteDigitOf3

Fixed16Whole2::
    call    WriteDigitOf2

Fixed16Whole1:
    call    WriteLastDigit
    mov     BYTE PTR [edi], DECIMAL_POINT
    inc     edi
    pop     eax
    and     eax, 0FFFFh
    mul     g_tenThousand
    shr     eax, 10h
    call    WriteDigits4
    ret
WriteFixed16Digits1 ENDP
