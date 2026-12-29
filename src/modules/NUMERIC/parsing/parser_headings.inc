; FMT_NavFrequency. Pack MHz in four decimal nibbles. Accept 108 through the fixed-point approximation of 117.95.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a2295f
ParseNavFrequency PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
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
    cmp     eax, MAX_NAV
    ja      NEAR PTR tooLarge
    cmp     eax, MIN_NAV
    jb      NEAR PTR tooSmall

    PackFrequency
    add     bl, 5

    ; Both paths store the same result. Any nonzero AH selects 5.
    cmp     ah, HALF_CHANNEL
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
ParseNavFrequency ENDP

; FMT_NauticalMiles. Output only. The input entry returns ERR_UNSUPPORTED.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22a4f
ParseNauticalMiles PROC text:DWORD, destination:DWORD, limits:DWORD
    UnsupportedFormat
    ret
ParseNauticalMiles ENDP

; FMT_Kilometers. Output only. The input entry returns ERR_UNSUPPORTED.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22a64
ParseKilometers PROC text:DWORD, destination:DWORD, limits:DWORD
    UnsupportedFormat
    ret
ParseKilometers ENDP

; Unreferenced retail entry. Returns ERR_UNSUPPORTED.
; FUNCTION: NUMERIC 0x20a22a79
UnusedParser8 PROC text:DWORD, destination:DWORD, limits:DWORD
    UnsupportedFormat
    ret
UnusedParser8 ENDP

; FMT_MagneticHeading2. Decimal degrees to a 16-bit binary angle. Add magnetic variation modulo one turn.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22a8e
ParseMagneticHeading2 PROC USES edx edi esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    ReadNumber ParseUnsignedDecimal
    AcceptTruncation

    ConvertHeading
    mov     edi, ImportTable.global.state
    add     ax, [edi].GLOBAL.magvar

    CheckHeading

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, WORD, ax, status

done:
    ret
ParseMagneticHeading2 ENDP

; Unreferenced retail entry. Returns the limits pointer in EAX.
; FUNCTION: NUMERIC 0x20a22b31
UnusedParser9 PROC text:DWORD, destination:DWORD, limits:DWORD
    mov     eax, text
    mov     eax, destination
    mov     eax, limits
    ret
UnusedParser9 ENDP
