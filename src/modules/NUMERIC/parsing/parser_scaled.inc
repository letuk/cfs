; FMT_Fixed1x1. Round to a word scaled by 10. Check the scaled word against the format bound and caller limits.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22428
ParseFixed1x1 PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    ReadNumber ParseUnsignedDecimal
    AcceptTruncation

    ScaleDecimal c_ten, MAX_TWO_DIGITS

    CheckLimits esi, dx, WordLimits, jb, jbe

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, WORD, dx, status

done:
    ret
ParseFixed1x1 ENDP

; FMT_Fixed2x1. Round to a word scaled by 10. Check the scaled word against the format bound and caller limits.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a224ad
ParseFixed2x1 PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    ReadNumber ParseUnsignedDecimal
    AcceptTruncation

    ScaleDecimal c_ten, MAX_THREE_DIGITS

    CheckLimits esi, dx, WordLimits, jb, jbe

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, WORD, dx, status

done:
    ret
ParseFixed2x1 ENDP

; FMT_Fixed3x1. Round to a word scaled by 10. Check the scaled word against the format bound and caller limits.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22533
ParseFixed3x1 PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    ReadNumber ParseUnsignedDecimal
    AcceptTruncation

    ScaleDecimal c_ten, MAX_FOUR_DIGITS

    CheckLimits esi, dx, WordLimits, jb, jbe

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, WORD, dx, status

done:
    ret
ParseFixed3x1 ENDP

; FMT_Fixed4x1. Round to a word scaled by 10. Check the scaled word against the format bound and caller limits.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a225b9
ParseFixed4x1 PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    ReadNumber ParseUnsignedDecimal
    AcceptTruncation

    ScaleDecimal c_ten, MAX_WORD

    CheckLimits esi, dx, WordLimits, jb, jbe

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, WORD, dx, status

done:
    ret
ParseFixed4x1 ENDP

; FMT_Fixed1x2. Round to a word scaled by 100. Check the scaled word against the format bound and caller limits.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a2263e
ParseFixed1x2 PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    ReadNumber ParseUnsignedDecimal
    AcceptTruncation

    ScaleDecimal c_hundred, MAX_THREE_DIGITS

    CheckLimits esi, dx, WordLimits, jb, jbe

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, WORD, dx, status

done:
    ret
ParseFixed1x2 ENDP

; FMT_Fixed2x2. Round to a word scaled by 100. Check the scaled word against the format bound and caller limits.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a226c4
ParseFixed2x2 PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    ReadNumber ParseUnsignedDecimal
    AcceptTruncation

    ScaleDecimal c_hundred, MAX_FOUR_DIGITS

    CheckLimits esi, dx, WordLimits, jb, jbe

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, WORD, dx, status

done:
    ret
ParseFixed2x2 ENDP

; FMT_Fixed3x2. Round to a word scaled by 100. Check the scaled word against the format bound and caller limits.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a2274a
ParseFixed3x2 PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    ReadNumber ParseUnsignedDecimal
    AcceptTruncation

    ScaleDecimal c_hundred, MAX_WORD

    CheckLimits esi, dx, WordLimits, jb, jbe

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, WORD, dx, status

done:
    ret
ParseFixed3x2 ENDP

; FMT_Fixed1x3. Round to a word scaled by 1000. Check the scaled word against the format bound and caller limits.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a227cf
ParseFixed1x3 PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    ReadNumber ParseUnsignedDecimal
    AcceptTruncation

    ScaleDecimal c_thousand, MAX_FOUR_DIGITS

    CheckLimits esi, dx, WordLimits, jb, jbe

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, WORD, dx, status

done:
    ret
ParseFixed1x3 ENDP

; FMT_Fixed2x3. Round to a word scaled by 1000. Check the scaled word against the format bound and caller limits.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22855
ParseFixed2x3 PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    ReadNumber ParseUnsignedDecimal
    AcceptTruncation

    ScaleDecimal c_thousand, MAX_WORD

    CheckLimits esi, dx, WordLimits, jb, jbe

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, WORD, dx, status

done:
    ret
ParseFixed2x3 ENDP

; FMT_Fixed1x4. Round to a word scaled by 10000. Check the scaled word against the format bound and caller limits.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a228da
ParseFixed1x4 PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    ReadNumber ParseUnsignedDecimal
    AcceptTruncation

    ScaleDecimal c_tenThousand, MAX_WORD

    CheckLimits esi, dx, WordLimits, jb, jbe

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, WORD, dx, status

done:
    ret
ParseFixed1x4 ENDP
