; FMT_TrueCourse. Whole degrees to a 16-bit binary angle. Use true north.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22e62
ParseTrueCourse PROC USES edi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    ReadNumber ParseUnsignedInteger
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
ParseTrueCourse ENDP

; FMT_MagneticCourse. Whole degrees to a 16-bit binary angle. Add magnetic variation modulo one turn.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22ef4
ParseMagneticCourse PROC USES edi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    ReadNumber ParseUnsignedInteger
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
ParseMagneticCourse ENDP

; FMT_MagneticCourse2. Whole degrees to a 16-bit binary angle. Add magnetic variation modulo one turn.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22f93
ParseMagneticCourse2 PROC USES edi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    ReadNumber ParseUnsignedInteger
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
ParseMagneticCourse2 ENDP

; FMT_PositionWholeFeet. Store a signed 32.16 position in meters. The upper limit is exclusive. Discard fractional feet before conversion.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a23032
ParsePositionWholeFeet PROC USES ebx edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, meters:FixedPair, status:DWORD

    ReadNumber ParseSignedInteger
    mov     status, eax
    AcceptTruncation

    ExtractSigned 10h

    ConvertFeet ebx
    mov     edx, meters.highPart
    mov     eax, meters.lowPart
    shld    edx, eax, 10h

    CheckCoordinate jb, jg, jb

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StorePosition

done:
    ret
ParsePositionWholeFeet ENDP

; FMT_PositionWholeMeters. Store a signed 32.16 position in meters. The upper limit is exclusive. Retain the low 48 bits of the input.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a230d4
ParsePositionWholeMeters PROC USES ebx edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

    ; The whole-meter display format still accepts decimals.

    ReadNumber ParseSignedDecimal
    mov     status, eax
    AcceptTruncation
    mov     edx, number.highPart
    mov     eax, number.lowPart
    shld    edx, eax, 10h

    CheckCoordinate jb, jg, jb

    ; Unreachable retail overflow return.
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StorePosition

done:
    ret
ParsePositionWholeMeters ENDP

; FMT_PositionWhole. Select the input units from GLOBAL.units_of_measure. Both branches use the same destination and limits.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a23156
ParsePositionWhole PROC USES edi, text:DWORD, destination:DWORD, limits:DWORD

    SelectUnits UNITS_METRIC, ParsePositionWholeFeet, ParsePositionWholeMeters
    ret
ParsePositionWhole ENDP
