; FMT_Percent7. Store the high 7 bits of the unsigned 0.32 percentage. Caller limits are ignored.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a23190
ParsePercent7 PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL fraction:DWORD

    StorePercent 7, BYTE, al

done:
    ret
ParsePercent7 ENDP

; FMT_Percent8. Store the high 8 bits of the unsigned 0.32 percentage. Caller limits are ignored.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a231c2
ParsePercent8 PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL fraction:DWORD

    StorePercent 8, BYTE, al

done:
    ret
ParsePercent8 ENDP

; FMT_Percent14. Store the high 14 bits of the unsigned 0.32 percentage. Caller limits are ignored.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a231f4
ParsePercent14 PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL fraction:DWORD

    StorePercent 14, WORD, ax

done:
    ret
ParsePercent14 ENDP

; FMT_Percent15. Store the high 15 bits of the unsigned 0.32 percentage. Caller limits are ignored.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a23227
ParsePercent15 PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL fraction:DWORD

    StorePercent 15, WORD, ax

done:
    ret
ParsePercent15 ENDP

; FMT_Percent16. Store the high 16 bits of the unsigned 0.32 percentage. Caller limits are ignored.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a2325a
ParsePercent16 PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL fraction:DWORD

    StorePercent 16, WORD, ax

done:
    ret
ParsePercent16 ENDP

; FMT_Percent23. Store the high 23 bits of the unsigned 0.32 percentage. Caller limits are ignored.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a2328d
ParsePercent23 PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL fraction:DWORD

    StorePercent 23, DWORD, eax

done:
    ret
ParsePercent23 ENDP

; FMT_Percent24. Store the high 24 bits of the unsigned 0.32 percentage. Caller limits are ignored.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a232bf
ParsePercent24 PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL fraction:DWORD

    StorePercent 24, DWORD, eax

done:
    ret
ParsePercent24 ENDP

; FMT_Percent31. Store the high 31 bits of the unsigned 0.32 percentage. Caller limits are ignored.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a232f1
ParsePercent31 PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL fraction:DWORD

    StorePercent 31, DWORD, eax

done:
    ret
ParsePercent31 ENDP

; FMT_Percent32. Store the high 32 bits of the unsigned 0.32 percentage. Caller limits are ignored.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a23322
ParsePercent32 PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL fraction:DWORD

    StorePercent 32, DWORD, eax

done:
    ret
ParsePercent32 ENDP

; FMT_PercentSigned14. Center the 15-bit percentage at zero by subtracting 16384.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a23351
ParsePercentSigned14 PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL fraction:DWORD

    push    limits
    lea     eax, fraction
    push    eax
    push    text
    call    ParsePercentFraction
    cmp     eax, PARSE_OK
    jne     done
    mov     eax, fraction
    shr     eax, 11h
    sub     eax, PERCENT_BIAS
    mov     esi, destination
    mov     WORD PTR [esi], ax
    mov     eax, PARSE_OK

done:
    ret
ParsePercentSigned14 ENDP

; FMT_Fixed3x2Word. Store unsigned 8.8 without checking caller limits. The actual input bound is 1000000 / 65536.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a23389
ParseFixed3x2Word PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair

    ; The retail load is overwritten before the value can be used.
    mov     eax, limits
    ReadNumber ParseUnsignedDecimal
    cmp     eax, PARSE_OK
    jne     done
    cmp     number.highPart, 0
    ja      tooLarge
    mov     eax, number.lowPart
    cmp     eax, MAX_FIXED8_INPUT
    jae     tooLarge
    shr     eax, 8
    mov     esi, destination
    mov     WORD PTR [esi], ax
    mov     eax, PARSE_OK
    jmp     done

tooLarge:
    mov     eax, ERR_TOO_LARGE

done:
    ret
ParseFixed3x2Word ENDP

; FMT_LongitudeSeconds. The seconds display format accepts the same input as longitude.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a233d1
ParseLongitudeSeconds PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    ForwardFormat ParseLongitude
    ret
ParseLongitudeSeconds ENDP

; FMT_LatitudeSeconds. The seconds display format accepts the same input as latitude.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a233ea
ParseLatitudeSeconds PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    ForwardFormat ParseLatitude
    ret
ParseLatitudeSeconds ENDP

; Return a 0.32 fraction through destination. Ignore limits. Subtract one quotient unit to keep 100% in range.
; FUNCTION: NUMERIC 0x20a23403
ParsePercentFraction PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair

    ; The retail load is overwritten before the value can be used.
    mov     eax, limits
    ReadNumber ParseUnsignedDecimal
    cmp     eax, PARSE_OK
    jne     done
    cmp     number.highPart, 0
    ja      tooLarge
    cmp     number.lowPart, MAX_PERCENT * 65536
    ja      tooLarge
    mov     eax, number.lowPart
    mov     edx, number.highPart
    shld    edx, eax, 10h
    shl     eax, 10h
    mov     ecx, MAX_PERCENT
    cmp     edx, 0
    jne     reduceNumerator

    ; The signed comparison skips the subtraction from 0.5 through just under 1 percent.
    cmp     eax, MAX_PERCENT
    jl      divideByPercent

reduceNumerator:
    sub     eax, ecx
    sbb     edx, 0

divideByPercent:
    div     ecx
    mov     edi, destination
    mov     DWORD PTR [edi], eax
    mov     eax, PARSE_OK
    jmp     done

tooLarge:
    mov     eax, ERR_TOO_LARGE

done:
    ret
ParsePercentFraction ENDP
