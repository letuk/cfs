; FMT_PressureMillibars. Store sixteenths of a millibar. A high dword up to 36 passes and is discarded.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a2221d
ParsePressureMillibars PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair

    ReadNumber ParseUnsignedDecimal
    cmp     eax, PARSE_OK
    jne     done
    cmp     number.highPart, MILLIBAR_HIGH_LIMIT
    ja      tooLarge
    mov     edx, number.lowPart
    shr     edx, 0Ch
    cmp     edx, MIN_PRESSURE
    jb      tooSmall
    cmp     edx, MAX_PRESSURE
    ja      tooLarge

    CheckLimits esi, dx, WordLimits, jb, jbe

tooSmall:
    mov     eax, ERR_TOO_SMALL
    jmp     done

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, WORD, dx

done:
    ret
ParsePressureMillibars ENDP

; FMT_PressureInches. Convert 25 to 35 inches of mercury to sixteenths of a millibar. Ignore a high dword up to 37.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22298
ParsePressureInches PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    ReadNumber ParseUnsignedDecimal
    cmp     eax, PARSE_OK
    jne     done
    mov     status, eax
    cmp     number.highPart, INCH_HIGH_LIMIT
    ja      tooLarge
    mov     eax, number.lowPart
    cmp     eax, MIN_INCHES
    jb      tooSmall
    cmp     eax, MAX_INCHES
    ja      tooLarge
    mul     c_inchesToMillibars
    shld    edx, eax, 4

    CheckLimits esi, dx, WordLimits, jb, jbe

tooSmall:
    mov     eax, ERR_TOO_SMALL
    jmp     done

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, WORD, dx, status

done:
    ret
ParsePressureInches ENDP

; FMT_TemperatureCelsius. Store signed Celsius in 8.8. Reject discarded digits before checking the temperature.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a2231e
ParseTemperatureCelsius PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    ReadNumber ParseSignedDecimal
    cmp     eax, PARSE_OK
    jne     done
    mov     status, eax
    mov     eax, number.lowPart
    cdq
    cmp     edx, number.highPart
    jne     tooLarge
    cmp     eax, MIN_CELSIUS
    jl      tooSmall
    cmp     eax, MAX_CELSIUS
    jg      tooLarge
    sar     eax, 8

    CheckLimits esi, ax, WordLimits, jl, jle

tooSmall:
    mov     eax, ERR_TOO_SMALL
    jmp     done

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, WORD, ax, status

done:
    ret
ParseTemperatureCelsius ENDP

; FMT_TemperatureFahrenheit. Convert Fahrenheit to signed Celsius in 8.8 using a 16.16 approximation of 5/9.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a2239d
ParseTemperatureFahrenheit PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    ReadNumber ParseSignedDecimal
    cmp     eax, PARSE_OK
    jne     done
    mov     status, eax
    mov     eax, number.lowPart
    cdq
    cmp     edx, number.highPart
    jne     tooLarge
    cmp     eax, MIN_FAHRENHEIT
    jl      tooSmall
    cmp     eax, MAX_FAHRENHEIT
    jg      tooLarge
    sub     eax, FREEZING_F
    imul    c_fahrenheitToCelsius
    shld    edx, eax, 8

    CheckLimits esi, dx, WordLimits, jl, jle

tooSmall:
    mov     eax, ERR_TOO_SMALL
    jmp     done

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, WORD, dx, status

done:
    ret
ParseTemperatureFahrenheit ENDP
