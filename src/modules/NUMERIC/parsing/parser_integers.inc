; FMT_Transponder. Require octal digits, then pack the last four decimal digits into successive nibbles.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a21cf5
ParseTransponder PROC USES ebx ecx edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    push    text
    call    CheckOctalDigits
    cmp     eax, PARSE_OK
    jne     done

    ReadNumber ParseUnsignedInteger
    cmp     eax, PARSE_OK
    jne     done
    mov     status, eax
    cmp     number.highPart, 0
    ja      invalidCode
    mov     eax, number.lowPart
    shr     eax, 10h
    cmp     eax, MAX_TRANSPONDER
    ja      invalidCode
    mov     ecx, CODE_DIGITS
    xor     ebx, ebx

packDigit:
    xor     edx, edx
    div     c_ten
    add     ebx, edx
    ror     bx, 4
    loop    packDigit

    CheckLimits esi, bx, WordLimits, jb, jbe

invalidCode:
    mov     eax, ERR_TRANSPONDER
    jmp     done

storeResult:
    StoreNumber esi, WORD, bx, status

done:
    ret
ParseTransponder ENDP

; FMT_SixDigits. Store an unsigned integer with at most six digits.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a21d8e
ParseSixDigits PROC USES esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    ReadNumber ParseUnsignedInteger
    cmp     eax, PARSE_OK
    jne     done
    mov     status, eax
    mov     eax, number.highPart
    test    eax, WHOLE_MASK
    jne     tooLarge
    mov     edx, number.lowPart
    shld    eax, edx, 10h
    cmp     eax, MAX_SIX_DIGITS
    ja      tooLarge

    CheckLimits esi, eax, DwordLimits, jb, jbe

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, DWORD, eax, status

done:
    ret
ParseSixDigits ENDP

; FMT_SevenDigits. Store an unsigned integer with at most seven digits.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a21dff
ParseSevenDigits PROC USES esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    ReadNumber ParseUnsignedInteger
    cmp     eax, PARSE_OK
    jne     done
    mov     status, eax
    mov     eax, number.highPart
    test    eax, WHOLE_MASK
    jne     tooLarge
    mov     edx, number.lowPart
    shld    eax, edx, 10h
    cmp     eax, MAX_SEVEN_DIGITS
    ja      tooLarge

    CheckLimits esi, eax, DwordLimits, jb, jbe

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, DWORD, eax, status

done:
    ret
ParseSevenDigits ENDP

; FMT_SmallFixed32. Unsigned 16.16 with whole part at most 99.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a21e70
ParseSmallFixed32 PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    ReadNumber ParseUnsignedDecimal
    AcceptTruncation
    mov     status, eax
    cmp     number.highPart, 0
    ja      tooLarge
    xor     eax, eax
    mov     edx, number.lowPart
    shld    eax, edx, 10h
    cmp     eax, MAX_TWO_DIGITS
    ja      tooLarge

    CheckLimits esi, edx, DwordLimits, jb, jbe

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, DWORD, edx, status

done:
    ret
ParseSmallFixed32 ENDP

; FMT_LengthMeters. Convert signed meters from 48.16 to 24.8 by dropping eight fractional bits.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a21ee4
ParseLengthMeters PROC USES ebx edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    ReadNumber ParseSignedDecimal
    mov     status, eax
    AcceptTruncation

    ExtractSigned 8

    CheckLimits esi, ebx, DwordLimits, jl, jle

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, DWORD, ebx, status

done:
    ret
ParseLengthMeters ENDP

; FMT_AltitudeMeters. Subtract ground altitude after reducing the input to 24.8 meters.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a21f5c
ParseAltitudeMeters PROC USES ebx edx edi esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    ReadNumber ParseSignedDecimal
    mov     status, eax
    AcceptTruncation

    ExtractSigned 8
    mov     edi, ImportTable.global.state
    sub     ebx, [edi].GLOBAL.ground_alt

    CheckLimits esi, ebx, DwordLimits, jl, jle

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, DWORD, ebx, status

done:
    ret
ParseAltitudeMeters ENDP

; FMT_OneDigit. Store an unsigned integer with at most one digit.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a21fdf
ParseOneDigit PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair

    ReadNumber ParseUnsignedInteger
    cmp     eax, PARSE_OK
    jne     done
    cmp     number.highPart, 0
    ja      tooLarge
    mov     edx, number.lowPart
    shr     edx, 10h
    cmp     edx, MAX_ONE_DIGIT
    ja      tooLarge

    CheckLimits esi, dx, WordLimits, jb, jbe

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, WORD, dx

done:
    ret
ParseOneDigit ENDP

; FMT_TwoDigits. Store an unsigned integer with at most two digits.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22048
ParseTwoDigits PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair

    ReadNumber ParseUnsignedInteger
    cmp     eax, PARSE_OK
    jne     done
    cmp     number.highPart, 0
    ja      tooLarge
    mov     edx, number.lowPart
    shr     edx, 10h
    cmp     edx, MAX_TWO_DIGITS
    ja      tooLarge

    CheckLimits esi, dx, WordLimits, jb, jbe

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, WORD, dx

done:
    ret
ParseTwoDigits ENDP

; FMT_ThreeDigits. Store an unsigned integer with at most three digits.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a220b1
ParseThreeDigits PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair

    ReadNumber ParseUnsignedInteger
    cmp     eax, PARSE_OK
    jne     done
    cmp     number.highPart, 0
    ja      tooLarge
    mov     edx, number.lowPart
    shr     edx, 10h
    cmp     edx, MAX_THREE_DIGITS
    ja      tooLarge

    CheckLimits esi, dx, WordLimits, jb, jbe

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, WORD, dx

done:
    ret
ParseThreeDigits ENDP

; FMT_FourDigits. Store an unsigned integer with at most four digits.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a2211d
ParseFourDigits PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair

    ReadNumber ParseUnsignedInteger
    cmp     eax, PARSE_OK
    jne     done
    cmp     number.highPart, 0
    ja      tooLarge
    mov     edx, number.lowPart
    shr     edx, 10h
    cmp     edx, MAX_FOUR_DIGITS
    ja      tooLarge

    CheckLimits esi, dx, WordLimits, jb, jbe

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, WORD, dx

done:
    ret
ParseFourDigits ENDP

; FMT_HeadingDegrees. Decimal degrees to a 16-bit binary angle. Use true north.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22189
ParseHeadingDegrees PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    ReadNumber ParseUnsignedDecimal
    AcceptTruncation

    ConvertHeading

    CheckHeading

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, WORD, ax, status

done:
    ret
ParseHeadingDegrees ENDP
