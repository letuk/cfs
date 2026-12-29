; EAX holds an unsigned number, EDI the text cursor. WriteDigits<n> writes n digits,
; each procedure falls through into the next smaller one. WriteDigitOf<n> writes only
; the leading of n digits and leaves the remainder in EAX. A number with more digits
; gives a character above '9' in front.

; FUNCTION: NUMERIC 0x20a2480c
WriteDigits9 PROC
    xor     edx, edx
    div     g_hundredMillion
    call    WriteDigit
WriteDigits9 ENDP

; FUNCTION: NUMERIC 0x20a24819
WriteDigits8 PROC
    xor     edx, edx
    div     g_tenMillion
    call    WriteDigit
WriteDigits8 ENDP

; FUNCTION: NUMERIC 0x20a24826
WriteDigits7 PROC
    xor     edx, edx
    div     g_million
    call    WriteDigit
WriteDigits7 ENDP

; FUNCTION: NUMERIC 0x20a24833
WriteDigits6 PROC
    xor     edx, edx
    div     g_hundredThousand
    call    WriteDigit
WriteDigits6 ENDP

; FUNCTION: NUMERIC 0x20a24840
WriteDigits5 PROC
    xor     edx, edx
    div     g_tenThousand
    call    WriteDigit
WriteDigits5 ENDP

; FUNCTION: NUMERIC 0x20a2484d
WriteDigits4 PROC
    xor     edx, edx
    div     g_thousand
    call    WriteDigit
WriteDigits4 ENDP

; FUNCTION: NUMERIC 0x20a2485a
WriteDigits3 PROC
    xor     edx, edx
    div     g_hundred
    call    WriteDigit
WriteDigits3 ENDP

; FUNCTION: NUMERIC 0x20a24867
WriteDigits2 PROC
    xor     edx, edx
    div     g_ten
    call    WriteDigit
WriteDigits2 ENDP

; FUNCTION: NUMERIC 0x20a24874
WriteLastDigit PROC
    xor     edx, edx
WriteLastDigit ENDP

; AL holds the digit, EDX the remainder, which is returned in EAX.
; FUNCTION: NUMERIC 0x20a24876
WriteDigit PROC
    add     al, ASCII_ZERO
    mov     BYTE PTR [edi], al
    inc     edi
    mov     eax, edx
    ret
WriteDigit ENDP

; FUNCTION: NUMERIC 0x20a2487e
WriteDigitOf9 PROC
    xor     edx, edx
    div     g_hundredMillion
    call    WriteDigit
    ret
WriteDigitOf9 ENDP

; FUNCTION: NUMERIC 0x20a2488c
WriteDigitOf8 PROC
    xor     edx, edx
    div     g_tenMillion
    call    WriteDigit
    ret
WriteDigitOf8 ENDP

; FUNCTION: NUMERIC 0x20a2489a
WriteDigitOf7 PROC
    xor     edx, edx
    div     g_million
    call    WriteDigit
    ret
WriteDigitOf7 ENDP

; FUNCTION: NUMERIC 0x20a248a8
WriteDigitOf6 PROC
    xor     edx, edx
    div     g_hundredThousand
    call    WriteDigit
    ret
WriteDigitOf6 ENDP

; FUNCTION: NUMERIC 0x20a248b6
WriteDigitOf5 PROC
    xor     edx, edx
    div     g_tenThousand
    call    WriteDigit
    ret
WriteDigitOf5 ENDP

; FUNCTION: NUMERIC 0x20a248c4
WriteDigitOf4 PROC
    xor     edx, edx
    div     g_thousand
    call    WriteDigit
    ret
WriteDigitOf4 ENDP

; FUNCTION: NUMERIC 0x20a248d2
WriteDigitOf3 PROC
    xor     edx, edx
    div     g_hundred
    call    WriteDigit
    ret
WriteDigitOf3 ENDP

; FUNCTION: NUMERIC 0x20a248e0
WriteDigitOf2 PROC
    xor     edx, edx
    div     g_ten
    call    WriteDigit
    ret
WriteDigitOf2 ENDP
