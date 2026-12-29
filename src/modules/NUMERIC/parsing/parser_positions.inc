; FMT_Longitude. East is positive. Both fraction comparisons are signed. The default condition selects west for setting 1.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a21a50
ParseLongitude PROC USES ebx edx edi esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair

    mov     edi, ImportTable.global.state
    ; The next address calculation overwrites this load.
    mov     eax, limits
    cmp     [edi].GLOBAL.hemisphere_EW, WEST_SETTING
    je      defaultWest

    ReadCoordinate LONGITUDE_LIMIT, c_longitudeUnits, DEFAULT_EAST, g_longitudeSymbols
    jmp     checkAngle

defaultWest:
    ReadCoordinate LONGITUDE_LIMIT, c_longitudeUnits, DEFAULT_WEST, g_longitudeSymbols

checkAngle:
    cmp     eax, PARSE_OK
    jne     done
    mov     eax, number.lowPart
    mov     edx, number.highPart
    mov     bx, ax
    shr     eax, 10h
    add     bx, bx
    adc     ax, 0

    ; Signed comparisons reverse the order of fractions across 8000h.

    CheckCoordinate jl, jg, jbe

storeResult:
    StoreCoordinate
    mov     eax, PARSE_OK

done:
    ret
ParseLongitude ENDP

; FMT_Latitude. North is positive. Both fraction comparisons are signed. The upper whole comparison is unsigned.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a21b09
ParseLatitude PROC USES ebx edx edi esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair

    mov     edi, ImportTable.global.state
    ; The next address calculation overwrites this load.
    mov     eax, limits
    cmp     [edi].GLOBAL.hemisphere_NS, NORTH_SETTING
    je      defaultNorth

    ReadCoordinate LATITUDE_LIMIT, c_latitudeUnits, DIR_NEGATIVE, g_latitudeSymbols
    jmp     checkAngle

defaultNorth:
    ReadCoordinate LATITUDE_LIMIT, c_latitudeUnits, DIR_POSITIVE, g_latitudeSymbols

checkAngle:
    cmp     eax, PARSE_OK
    jne     done
    mov     eax, number.lowPart
    mov     edx, number.highPart
    mov     bx, ax
    shr     eax, 10h
    add     bx, bx
    adc     ax, 0

    ; A negative latitude can compare above a positive upper bound.

    CheckCoordinate jl, ja, jbe

storeResult:
    StoreCoordinate
    mov     eax, PARSE_OK

done:
    ret
ParseLatitude ENDP

; FMT_PositionFeet. Store a signed 32.16 position in meters. The upper limit is exclusive. Discard fractional feet before conversion.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a21bbc
ParsePositionFeet PROC USES ebx edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, meters:FixedPair, status:DWORD

    ReadNumber ParseSignedDecimal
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
ParsePositionFeet ENDP

; FMT_PositionMeters. Store a signed 32.16 position in meters. The upper limit is exclusive. Retain the low 48 bits of the input.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a21c5e
ParsePositionMeters PROC USES ebx edx esi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, status:DWORD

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
ParsePositionMeters ENDP

; Unreferenced retail entry. Returns ERR_UNSUPPORTED.
; FUNCTION: NUMERIC 0x20a21ce0
UnusedParser7 PROC text:DWORD, destination:DWORD, limits:DWORD
    UnsupportedFormat
    ret
UnusedParser7 ENDP
