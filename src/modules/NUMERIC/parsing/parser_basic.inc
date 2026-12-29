; FMT_Unused05. Shared by the unassigned format indices.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a21276
ParseUnsupported PROC text:DWORD, destination:DWORD, limits:DWORD
    UnsupportedFormat
    ret
ParseUnsupported ENDP

; FMT_Unsigned16. Unsigned whole number, 0 to 65535.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a2128b
ParseUnsigned16 PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair

    ReadNumber ParseUnsignedInteger
    cmp     eax, PARSE_OK
    jne     done
    cmp     number.highPart, 0
    ja      tooLarge
    mov     edx, number.lowPart
    shr     edx, 10h

    CheckLimits esi, dx, WordLimits, jb, jbe

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, WORD, dx

done:
    ret
ParseUnsigned16 ENDP

; FMT_Fixed32. Unsigned 16.16. Preserve the warning when nonzero fractional digits were discarded.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a212ef
ParseFixed32 PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair

    ReadNumber ParseUnsignedDecimal
    AcceptTruncation
    cmp     number.highPart, 0
    ja      tooLarge
    mov     edx, number.lowPart

    CheckLimits esi, edx, DwordLimits, jb, jbe

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, DWORD, edx

done:
    ret
ParseFixed32 ENDP

; FMT_BiasedFixed32. Subtract 16384 in 16.16 before testing signed limits.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a21352
ParseBiasedFixed32 PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair

    ReadNumber ParseUnsignedDecimal
    AcceptTruncation
    cmp     number.highPart, 0
    ja      tooLarge
    mov     edx, number.lowPart
    sub     edx, FIXED_BIAS

    CheckLimits esi, edx, DwordLimits, jl, jle

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, DWORD, edx

done:
    ret
ParseBiasedFixed32 ENDP

; FMT_AltitudeFeet. Whole feet rounded to 16.16 meters. Subtract ground altitude directly from the low dword.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a213bb
ParseAltitudeFeet PROC USES ebx edx edi esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, meters:FixedPair, status:DWORD

    mov     edi, ImportTable.global.state

    ReadNumber ParseSignedDecimal
    mov     status, eax
    AcceptTruncation

    ExtractSigned 10h

    ConvertFeet ebx
    mov     eax, meters.lowPart

    ; Retail subtracts a 24.8 ground altitude from a 16.16 value.
    sub     eax, [edi].GLOBAL.ground_alt

    CheckLimits esi, eax, DwordLimits, jl, jle

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, DWORD, eax, status

done:
    ret
ParseAltitudeFeet ENDP

; FMT_MagneticHeading. Decimal degrees to a 16-bit binary angle. Add magnetic variation modulo one turn.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a2144b
ParseMagneticHeading PROC USES edx edi esi, text:DWORD, destination:DWORD, limits:DWORD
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
ParseMagneticHeading ENDP

; Unreferenced retail entry. Returns ERR_UNSUPPORTED.
; FUNCTION: NUMERIC 0x20a214ee
UnusedParser1 PROC text:DWORD, destination:DWORD, limits:DWORD
    UnsupportedFormat
    ret
UnusedParser1 ENDP

; FMT_HeightFeet. Discard fractional feet before conversion. Store whole meters in a word.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a21503
ParseHeightFeet PROC USES edx, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, meters:FixedPair

    ReadNumber ParseUnsignedDecimal
    cmp     eax, PARSE_OK
    jne     done
    mov     edx, number.highPart
    test    edx, WHOLE_MASK
    jne     tooLarge
    mov     eax, number.lowPart
    shld    edx, eax, 10h
    cmp     edx, MAX_FEET_HEIGHT
    ja      tooLarge

    ConvertFeet edx
    mov     eax, meters.lowPart
    shr     eax, 10h

    CheckLimits edx, ax, WordLimits, jb, jbe

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    mov     edx, destination
    mov     WORD PTR [edx], ax
    mov     eax, PARSE_OK

done:
    ret
ParseHeightFeet ENDP

; FMT_Byte. Unsigned integer in one byte.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a2157e
ParseByte PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair

    ReadNumber ParseUnsignedInteger
    cmp     eax, PARSE_OK
    jne     done
    cmp     number.highPart, 0
    ja      tooLarge
    mov     edx, number.lowPart
    shr     edx, 10h
    cmp     edx, MAX_BYTE
    ja      tooLarge

    CheckLimits esi, dl, ByteLimits, jb, jbe

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, BYTE, dl

done:
    ret
ParseByte ENDP

; Unreferenced retail entry. Returns ERR_UNSUPPORTED.
; FUNCTION: NUMERIC 0x20a215e7
UnusedParser2 PROC text:DWORD, destination:DWORD, limits:DWORD
    UnsupportedFormat
    ret
UnusedParser2 ENDP

; Unreferenced retail entry. Returns ERR_UNSUPPORTED.
; FUNCTION: NUMERIC 0x20a215fc
UnusedParser3 PROC text:DWORD, destination:DWORD, limits:DWORD
    UnsupportedFormat
    ret
UnusedParser3 ENDP

; FMT_LengthFeet. Signed whole feet converted to 24.8 meters.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a21611
ParseLengthFeet PROC USES ebx edx, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, meters:FixedPair

    ReadNumber ParseSignedInteger
    cmp     eax, PARSE_OK
    jne     done
    mov     edx, number.highPart
    and     edx, WHOLE_MASK
    je      convertNumber
    cmp     edx, WHOLE_MASK
    jne     tooLarge

convertNumber:
    mov     eax, number.highPart
    mov     edx, number.lowPart
    shld    eax, edx, 10h
    mov     ebx, eax
    cdq
    xor     eax, edx
    sub     eax, edx
    cmp     eax, MAX_FEET_LENGTH
    ja      tooLarge

    ConvertFeet ebx
    mov     eax, meters.lowPart
    mov     edx, meters.highPart
    shrd    eax, edx, 8

    CheckLimits edx, eax, DwordLimits, jl, jle

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    mov     edx, destination
    mov     DWORD PTR [edx], eax
    mov     eax, PARSE_OK

done:
    ret
ParseLengthFeet ENDP

; FMT_Level. Integer level from 0 to 10.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a216a0
ParseLevel PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair

    ReadNumber ParseUnsignedInteger
    cmp     eax, PARSE_OK
    jne     done
    cmp     number.highPart, 0
    ja      tooLarge
    mov     edx, number.lowPart
    shr     edx, 10h
    cmp     edx, MAX_LEVEL
    ja      tooLarge

    CheckLimits esi, dl, ByteLimits, jb, jbe

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, BYTE, dl

done:
    ret
ParseLevel ENDP

; FMT_Percent. Whole percentage from 0 to 100 in one byte.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a21706
ParsePercent PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair

    ReadNumber ParseUnsignedInteger
    cmp     eax, PARSE_OK
    jne     done
    cmp     number.highPart, 0
    ja      tooLarge
    mov     edx, number.lowPart
    shr     edx, 10h
    cmp     edx, MAX_PERCENT
    ja      tooLarge

    CheckLimits esi, dl, ByteLimits, jb, jbe

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, BYTE, dl

done:
    ret
ParsePercent ENDP

; Unreferenced retail entry. Returns ERR_UNSUPPORTED.
; FUNCTION: NUMERIC 0x20a2176c
UnusedParser4 PROC text:DWORD, destination:DWORD, limits:DWORD
    UnsupportedFormat
    ret
UnusedParser4 ENDP

; FMT_TrueHeading. Decimal degrees to a 16-bit binary angle. Use true north.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a21781
ParseTrueHeading PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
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
ParseTrueHeading ENDP

; FMT_Signed16. Require the upper dword to sign-extend the lower one before extracting the integer.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a21815
ParseSigned16 PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    ReadNumber ParseSignedInteger
    cmp     eax, PARSE_OK
    jne     done
    mov     status, eax
    mov     eax, number.lowPart
    cdq
    cmp     edx, number.highPart
    jne     tooLarge
    shr     eax, 10h

    CheckLimits esi, ax, WordLimits, jl, jle

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, WORD, ax, status

done:
    ret
ParseSigned16 ENDP

; Unreferenced retail entry. Returns ERR_UNSUPPORTED.
; FUNCTION: NUMERIC 0x20a2187f
UnusedParser5 PROC text:DWORD, destination:DWORD, limits:DWORD
    UnsupportedFormat
    ret
UnusedParser5 ENDP

; Unreferenced retail entry. Returns ERR_UNSUPPORTED.
; FUNCTION: NUMERIC 0x20a21894
UnusedParser6 PROC text:DWORD, destination:DWORD, limits:DWORD
    UnsupportedFormat
    ret
UnusedParser6 ENDP
