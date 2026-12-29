; FMT_ComFrequency. Pack MHz in four decimal nibbles. Accept 18 to 36.975 or 100 to 136.975 with truncated endpoints.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a218a9
ParseComFrequency PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, packedFrequency:RadioScratch, status:DWORD

    ReadNumber ParseUnsignedDecimal
    cmp     eax, DIGITS_DROPPED
    je      convertNumber
    cmp     eax, PARSE_OK
    jne     NEAR PTR done

convertNumber:
    mov     status, eax
    cmp     number.highPart, 0
    ja      NEAR PTR tooLarge
    mov     eax, number.lowPart

    ; BX receives the whole MHz. Retail leaves EBX changed until DispatchParser restores it.
    shld    ebx, eax, 10h
    cmp     number.lowPart, MAX_COM
    ja      NEAR PTR tooLarge
    cmp     number.lowPart, MIN_COM
    jb      NEAR PTR tooSmall
    cmp     number.lowPart, MAX_LOW_COM
    jbe     encodeFrequency
    cmp     number.lowPart, MIN_HIGH_COM
    jb      NEAR PTR tooSmall

encodeFrequency:
    PackFrequency

    ; The successive increments select 2, 5 or 7 by equality, with 7 as the fallback.
    add     bl, 2
    cmp     ah, QUARTER_CHANNEL
    je      saveFrequency
    add     bl, 3
    cmp     ah, HALF_CHANNEL
    je      saveFrequency
    add     bl, 2
    cmp     ah, THREE_QUARTERS
    je      saveFrequency

saveFrequency:
    mov     packedFrequency.packedCode, bx
    popad
    mov     dx, packedFrequency.packedCode

    CheckLimits esi, dx, WordLimits, jb, jbe

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

tooSmall:
    mov     eax, ERR_TOO_SMALL
    jmp     done

storeResult:
    StoreNumber esi, WORD, dx, status

done:
    ret
ParseComFrequency ENDP

; FMT_Zoom. Store zoom in units of 1/64. Accept 0.25 through just under 512.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a219c3
ParseZoom PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    ReadNumber ParseUnsignedDecimal
    AcceptTruncation
    mov     status, eax
    cmp     number.highPart, 0
    ja      tooLarge
    mov     edx, number.lowPart
    shld    eax, edx, 10h
    cmp     ax, MAX_ZOOM
    jae     tooLarge
    cmp     ax, 0
    ja      scaleZoom
    cmp     dx, MIN_ZOOM_FRACTION
    jb      tooSmall

scaleZoom:
    ; Keep six fractional bits.
    shr     edx, ZOOM_SHIFT

    CheckLimits esi, dx, WordLimits, jb, jbe

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

tooSmall:
    mov     eax, ERR_TOO_SMALL
    jmp     done

storeResult:
    StoreNumber esi, WORD, dx, status

done:
    ret
ParseZoom ENDP
