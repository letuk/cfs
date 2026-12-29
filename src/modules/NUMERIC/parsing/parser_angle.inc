; Read a hemisphere and up to three marked components. EAX returns status and result receives a signed 64-bit angle.
; FUNCTION: NUMERIC 0x20a235c3
ParseAngle PROC USES ebx ecx edx esi edi, symbols:DWORD, defaultDirection:DWORD, cursor:DWORD, scales:DWORD, result:DWORD, degreeLimit:DWORD
    LOCAL parts:AngleParts, direction:DWORD

    mov     esi, result
    xor     eax, eax
    mov     parts.degrees, eax
    mov     parts.minutes, eax
    mov     parts.minuteFraction, eax
    mov     parts.seconds, eax
    mov     parts.secondFraction, eax
    push    cursor
    call    SkipBlanks
    push    defaultDirection
    push    cursor
    push    symbols
    call    FindSymbol
    cmp     eax, ERR_MINUS_OR_SYMBOL
    je      NEAR PTR missingDirection
    mov     direction, eax

    push    PART_DEGREES
    lea     eax, parts
    push    eax
    push    cursor
    call    ParseAnglePart
    cmp     eax, PARSE_OK
    jne     NEAR PTR done

    push    PART_MINUTES
    lea     eax, parts
    push    eax
    push    cursor
    call    ParseAnglePart
    cmp     eax, PARSE_OK
    jne     NEAR PTR done
    mov     eax, parts.minuteFraction
    cmp     eax, 0
    jne     convertMinutes
    ReadPart PART_SECONDS
    jmp     combineParts

convertMinutes:
    mov     eax, parts.minuteFraction
    mov     edx, SECONDS_PER_MINUTE
    mul     edx
    shld    edx, eax, 10h
    mov     parts.seconds, edx
    and     eax, FRACTION_MASK
    mul     c_tenThousand
    add     eax, HALF_UNIT
    shr     eax, 10h
    mov     parts.secondFraction, eax

combineParts:
    push    degreeLimit
    push    scales
    push    result
    lea     eax, parts
    push    eax
    call    AngleToFixed
    cmp     eax, PARSE_OK
    jne     done
    cmp     direction, DEFAULT_EAST
    je      positiveDirection
    cmp     direction, DIR_POSITIVE
    je      positiveDirection
    not     [esi].FixedPair.highPart
    neg     [esi].FixedPair.lowPart
    sbb     [esi].FixedPair.highPart, -1

positiveDirection:
    mov     eax, PARSE_OK
    jmp     done

    ; Unreachable retail error return.
    mov     eax, ERR_TOO_LARGE
    jmp     done

missingDirection:
    mov     eax, ERR_DIRECTION

done:
    ret
ParseAngle ENDP

; Read one optional number and marker. An explicit marker overrides the expected component and can overwrite an earlier one.
; FUNCTION: NUMERIC 0x20a236be
ParseAnglePart PROC USES ebx ecx edx esi edi, cursor:DWORD, parts:DWORD, expectedPart:DWORD
    LOCAL number:FixedPair

    mov     esi, parts
    push    cursor
    call    SkipBlanks
    mov     ebx, cursor
    mov     ebx, DWORD PTR [ebx]
    cmp     BYTE PTR [ebx], 0
    je      validPart

    lea     eax, number
    push    eax
    push    cursor
    call    ParseAngleNumber
    cmp     eax, PARSE_OK
    jne     done
    push    cursor
    call    SkipBlanks

    push    expectedPart
    push    cursor
    push    OFFSET g_partSymbols
    call    FindSymbol
    cmp     eax, ERR_MINUS_OR_SYMBOL
    je      invalidMarker
    mov     esi, parts
    cmp     eax, PART_DEGREES
    jne     checkMinutes

    ; Ignore any fraction of a degree.
    mov     eax, number.highPart
    mov     [esi].AngleParts.degrees, eax
    jmp     validPart

checkMinutes:
    cmp     eax, PART_MINUTES
    jne     checkSeconds
    mov     eax, number.highPart
    mov     [esi].AngleParts.minutes, eax
    mov     eax, number.lowPart
    mov     [esi].AngleParts.minuteFraction, eax
    jmp     validPart

checkSeconds:
    cmp     eax, PART_SECONDS
    jne     unknownPart
    mov     eax, number.highPart
    mov     [esi].AngleParts.seconds, eax
    mov     eax, number.lowPart
    mul     c_tenThousand
    add     eax, HALF_UNIT
    shr     eax, 10h
    mov     [esi].AngleParts.secondFraction, eax
    jmp     validPart

unknownPart:
    mov     eax, ERR_CHARACTER
    jmp     done

invalidMarker:
    mov     eax, ERR_CHARACTER
    jmp     done

validPart:
    mov     eax, PARSE_OK

done:
    ret
ParseAnglePart ENDP

; Validate components and combine their scaled contributions from smallest to largest. EAX returns status.
; FUNCTION: NUMERIC 0x20a2376b
AngleToFixed PROC USES ebx ecx edx esi edi, parts:DWORD, result:DWORD, scales:DWORD, degreeLimit:DWORD
    mov     esi, result
    mov     ebx, scales
    mov     ecx, parts
    xor     eax, eax
    mov     [esi].FixedPair.lowPart, eax
    mov     [esi].FixedPair.highPart, eax

    AccumulatePart secondFraction, MAX_FRACTION, fractionScale, 0Eh, 6

    AccumulatePart seconds, MAX_COMPONENT, secondScale, 6, 6

    AccumulatePart minutes, MAX_COMPONENT, minuteScale, 6, 8

    mov     edx, [ecx].AngleParts.degrees
    cmp     edx, degreeLimit
    jae     outOfRange
    push    esi
    lea     eax, [ebx].AngleScales.degreeScale
    push    eax
    push    9
    push    edx
    call    AddScaledUnit
    mov     eax, PARSE_OK
    jmp     done

outOfRange:
    mov     eax, ERR_TOO_LARGE

done:
    ret
AngleToFixed ENDP

; Add the product of a component and its scale to the 64-bit total, one bit at a time. EAX is preserved.
; FUNCTION: NUMERIC 0x20a23805
AddScaledUnit PROC USES eax ebx edx esi, quantity:DWORD, bitCount:DWORD, scale:DWORD, total:DWORD
    mov     esi, scale
    mov     ebx, total
    mov     eax, [esi].FixedPair.lowPart
    mov     edx, [esi].FixedPair.highPart

addBit:
    test    quantity, 1
    je      nextBit
    add     [ebx].FixedPair.lowPart, eax
    adc     [ebx].FixedPair.highPart, edx

nextBit:
    dec     bitCount
    je      done
    shr     quantity, 1
    shl     eax, 1
    rcl     edx, 1
    jmp     addBit

done:
    ret
AddScaledUnit ENDP

; Shift the unsigned 64-bit total right, rounding half up. EAX is preserved.
; FUNCTION: NUMERIC 0x20a2383b
RoundShiftRight PROC USES eax edx esi, total:DWORD, bitCount:DWORD
    mov     esi, total
    mov     edx, [esi].FixedPair.highPart
    mov     eax, [esi].FixedPair.lowPart
    dec     bitCount
    js      saveResult
    je      roundLast

shiftBit:
    shr     edx, 1
    rcr     eax, 1
    dec     bitCount
    jne     shiftBit

roundLast:
    add     eax, 1
    adc     edx, 0
    shr     edx, 1
    rcr     eax, 1

saveResult:
    mov     [esi].FixedPair.highPart, edx
    mov     [esi].FixedPair.lowPart, eax
    ret
RoundShiftRight ENDP

; Read a whole component and a 16-bit fraction into separate dwords. Unknown signs leave the cursor in place.
; FUNCTION: NUMERIC 0x20a2386f
ParseAngleNumber PROC USES ebx ecx edx esi edi, cursor:DWORD, result:DWORD
    LOCAL signCode:DWORD, placeWeight:DWORD

    mov     signCode, 0
    mov     ecx, result
    xor     edx, edx
    mov     [ecx].FixedPair.highPart, edx
    mov     [ecx].FixedPair.lowPart, edx
    push    cursor
    call    SkipBlanks
    push    0
    push    cursor
    push    OFFSET g_signSymbols
    call    FindSymbol
    cmp     eax, ERR_MINUS_OR_SYMBOL
    je      NEAR PTR unrecognizedSign
    cmp     eax, SIGN_MINUS
    je      NEAR PTR rejectMinusSign
    mov     signCode, eax

    mov     ebx, cursor
    mov     esi, DWORD PTR [ebx]
    push    esi
    call    IsDigit
    cmp     eax, 1
    jne     checkPoint

readWhole:
    movzx   eax, BYTE PTR [esi]
    sub     eax, '0'
    inc     esi
    inc     DWORD PTR [ebx]
    mov     edx, [ecx].FixedPair.highPart
    add     edx, edx
    shl     [ecx].FixedPair.highPart, 3
    add     [ecx].FixedPair.highPart, edx
    add     [ecx].FixedPair.highPart, eax
    cmp     BYTE PTR [esi], 0
    je      applySign
    push    esi
    call    IsDigit
    cmp     eax, 1
    je      readWhole

checkPoint:
    cmp     BYTE PTR [esi], 0
    je      emptyInput
    movzx   eax, BYTE PTR [esi]
    cmp     al, BYTE PTR g_decimalPoint
    jne     endOfNumber
    inc     DWORD PTR [ebx]
    inc     esi
    cmp     BYTE PTR [esi], 0
    je      applySign
    push    esi
    call    IsDigit
    cmp     eax, 0
    je      endOfNumber
    mov     placeWeight, FIRST_DECIMAL_WEIGHT

readFraction:
    movzx   eax, BYTE PTR [esi]
    inc     DWORD PTR [ebx]
    inc     esi
    sub     eax, '0'
    mul     placeWeight
    add     [ecx].FixedPair.lowPart, eax
    mov     eax, placeWeight
    xor     edx, edx
    div     c_ten
    mov     placeWeight, eax
    cmp     BYTE PTR [esi], 0
    je      convertFraction
    push    esi
    call    IsDigit
    cmp     eax, 1
    je      readFraction

convertFraction:
    xor     edx, edx
    mov     eax, [ecx].FixedPair.lowPart
    shld    edx, eax, 10h
    shl     eax, 10h
    div     c_tenThousand
    mov     [ecx].FixedPair.lowPart, eax

applySign:
    ; Only plus or the default can reach here, both with code zero.
    cmp     signCode, 0
    je      success
    not     [ecx].FixedPair.highPart
    neg     [ecx].FixedPair.lowPart
    sbb     [ecx].FixedPair.highPart, -1

success:
    mov     eax, PARSE_OK
    jmp     done

emptyInput:
    mov     eax, PARSE_OK
    jmp     done

endOfNumber:
    mov     eax, PARSE_OK
    jmp     done

rejectMinusSign:
    mov     eax, ERR_MINUS_OR_SYMBOL
    jmp     done

unrecognizedSign:
    mov     eax, PARSE_OK

done:
    ret
ParseAngleNumber ENDP

; Advance past spaces, tabs and byte BBh. EAX is one if the cursor advanced.
; FUNCTION: NUMERIC 0x20a23991
SkipBlanks PROC USES ebx ecx edx esi edi, cursor:DWORD
    mov     eax, 0
    mov     esi, cursor
    mov     ebx, DWORD PTR [esi]

nextCharacter:
    mov     dl, BYTE PTR [ebx]
    or      dl, dl
    je      done
    cmp     dl, ' '
    je      consumeBlank
    cmp     dl, TAB_CHAR
    je      consumeBlank
    cmp     dl, EXTRA_BLANK
    je      consumeBlank
    jmp     done

consumeBlank:
    mov     eax, 1
    inc     ebx
    inc     DWORD PTR [esi]
    jne     nextCharacter

done:
    ret
SkipBlanks ENDP

; Return a symbol code in EAX. A digit or end of text selects the default. An unknown marker returns ERR_MINUS_OR_SYMBOL.
; FUNCTION: NUMERIC 0x20a239cd
FindSymbol PROC USES ebx ecx edx esi, symbols:DWORD, cursor:DWORD, defaultSymbol:DWORD
    mov     ebx, cursor
    mov     edx, DWORD PTR [ebx]
    cmp     BYTE PTR [edx], 0
    je      useDefault
    push    cursor

    ; Retail retains the original character pointer across this call.
    call    SkipBlanks
    push    edx
    call    IsDigit
    cmp     eax, 1
    je      useDefault
    mov     esi, symbols
    mov     ecx, [esi].SymbolEntry.character.SymbolTable.entryCount
    mov     esi, [esi].SymbolEntry.character.SymbolTable.entries
    mov     al, BYTE PTR [edx]

testSymbol:
    cmp     al, BYTE PTR [esi].SymbolEntry.character
    jne     nextSymbol
    inc     DWORD PTR [ebx]
    mov     eax, [esi].SymbolEntry.symbolCode
    jmp     done

nextSymbol:
    add     esi, SIZEOF SymbolEntry
    dec     ecx
    jne     testSymbol
    mov     eax, ERR_MINUS_OR_SYMBOL
    jmp     done

useDefault:
    mov     eax, defaultSymbol

done:
    ret
FindSymbol ENDP

; Return one in EAX for an ASCII decimal digit, zero otherwise.
; FUNCTION: NUMERIC 0x20a23a1e
IsDigit PROC USES esi, text:DWORD
    mov     esi, text
    cmp     BYTE PTR [esi], 0
    je      notDigit
    mov     al, BYTE PTR [esi]
    cmp     al, '0'
    jb      notDigit
    cmp     al, '9'
    jbe     digit

notDigit:
    mov     eax, 0
    jmp     done

digit:
    mov     eax, 1

done:
    ret
IsDigit ENDP
