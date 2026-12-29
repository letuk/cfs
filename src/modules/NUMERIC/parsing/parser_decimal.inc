; Convert signed whole feet to signed 48.16 meters. Round the magnitude before restoring the sign. EAX is preserved.
; FUNCTION: NUMERIC 0x20a23469
FeetToMeters PROC USES eax ebx edx esi, feet:DWORD, meters:DWORD
    LOCAL negative:DWORD

    mov     eax, feet
    mov     negative, 0
    or      eax, eax
    jns     scaleMagnitude
    neg     eax
    mov     negative, 1

scaleMagnitude:
    mul     c_feetToMeters
    mov     bx, ax
    shrd    eax, edx, 10h
    sar     edx, 10h
    add     bx, bx
    adc     eax, 0
    adc     edx, 0
    cmp     negative, 1
    jne     saveMeters
    not     eax
    not     edx
    add     eax, 1
    adc     edx, 0

saveMeters:
    mov     esi, meters
    mov     [esi].FixedPair.highPart, edx
    mov     [esi].FixedPair.lowPart, eax
    ret
FeetToMeters ENDP

; Convert validated text through a cursor to signed 48.16. The whole part wraps. EAX reports discarded nonzero digits.
; FUNCTION: NUMERIC 0x20a234c3
ParseDecimal PROC USES ebx ecx edx esi edi, cursor:DWORD, result:DWORD
    LOCAL negative:DWORD, placeWeight:DWORD, status:DWORD

    mov     edx, result
    mov     eax, PARSE_OK
    mov     status, eax
    mov     negative, 0
    xor     eax, eax
    mov     [edx].FixedPair.lowPart, eax
    mov     [edx].FixedPair.highPart, eax
    mov     ebx, cursor
    mov     esi, DWORD PTR [ebx]

readWhole:
    movzx   eax, BYTE PTR [esi]
    inc     DWORD PTR [ebx]
    inc     esi
    or      al, al
    je      NEAR PTR noFraction
    cmp     al, '-'
    jne     checkPoint
    mov     negative, 1
    jmp     nextCharacter

checkPoint:
    cmp     al, ' '
    je      nextCharacter
    cmp     al, INTERNAL_POINT
    je      readFraction

    ; Retail skips the comma test. Conversion recognizes a literal period even if validation uses another character.
    jmp     checkDigit
    cmp     al, COMMA
    je      readFraction

checkDigit:
    sub     al, '0'
    cmp     al, MAX_ONE_DIGIT
    ja      nextCharacter

    ; Multiply the whole part by ten and add the digit.
    push    eax
    mov     ecx, [edx].FixedPair.lowPart
    mov     eax, [edx].FixedPair.highPart
    shld    eax, ecx, 3
    shl     ecx, 3
    shl     [edx].FixedPair.lowPart, 1
    rcl     [edx].FixedPair.highPart, 1
    add     [edx].FixedPair.lowPart, ecx
    adc     [edx].FixedPair.highPart, eax
    pop     eax
    add     [edx].FixedPair.lowPart, eax
    adc     [edx].FixedPair.highPart, 0

nextCharacter:
    jmp     readWhole

readFraction:
    push    edx
    mov     placeWeight, FIRST_DECIMAL_WEIGHT
    xor     ecx, ecx

fractionLoop:
    movzx   eax, BYTE PTR [esi]
    or      al, al
    je      convertFraction

    ; Use the low nibble of every remaining byte, including trailing tabs and signs.
    and     eax, DIGIT_MASK
    cmp     placeWeight, 0
    jne     accumulateFraction
    cmp     eax, 0
    je      accumulateFraction
    push    eax
    mov     eax, DIGITS_DROPPED
    mov     status, eax
    pop     eax

accumulateFraction:
    mul     placeWeight
    add     ecx, eax
    mov     eax, placeWeight
    div     c_ten
    mov     placeWeight, eax
    inc     DWORD PTR [ebx]
    inc     esi
    jmp     fractionLoop

convertFraction:
    xor     edx, edx
    xor     eax, eax
    shld    edx, ecx, 10h
    shrd    eax, ecx, 10h
    div     c_tenThousand
    pop     edx
    jmp     combineParts

noFraction:
    xor     eax, eax

combineParts:
    mov     ebx, [edx].FixedPair.lowPart
    mov     ecx, [edx].FixedPair.highPart
    shld    ecx, ebx, 10h
    shl     ebx, 10h

    ; Only the low word of the quotient survives, even if the nibble sum exceeds 9999.
    mov     bx, ax
    mov     [edx].FixedPair.lowPart, ebx
    mov     [edx].FixedPair.highPart, ecx
    cmp     negative, 0
    je      done
    not     [edx].FixedPair.lowPart
    not     [edx].FixedPair.highPart
    add     [edx].FixedPair.lowPart, 1
    adc     [edx].FixedPair.highPart, 0

done:
    mov     eax, status
    ret
ParseDecimal ENDP
