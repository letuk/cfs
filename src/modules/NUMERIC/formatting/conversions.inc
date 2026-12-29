; AX holds a binary angle. Writes degrees with two decimals, zero as 360.
; FUNCTION: NUMERIC 0x20a248ee
WriteHeading PROC
    mul     g_fullCircle
    or      eax, eax
    jne     WriteDegrees
    add     eax, DEGREES_PER_TURN SHL 16

WriteDegrees:
    shr     eax, 8
    call    WriteFixed8Digits3
    ret
WriteHeading ENDP

; EAX holds meters. EDX:EAX receives feet with the same binary point. EBX is lost.
; FUNCTION: NUMERIC 0x20a24906
MetersToFeet PROC
    mov     ebx, FEET_PER_METER
    mul     ebx
    shrd    eax, edx, 10h
    shr     edx, 10h
    ret
MetersToFeet ENDP

; Write the sign of EAX and return its magnitude. EDX is unchanged, CL is lost.
; FUNCTION: NUMERIC 0x20a24915
WriteSign32 PROC
    mov     cl, PLUS_SIGN
    or      eax, eax
    jns     EmitSign32
    mov     cl, MINUS_SIGN
    neg     eax

EmitSign32:
    mov     BYTE PTR [edi], cl
    inc     edi
    ret
WriteSign32 ENDP

; Write the sign of EDX:EAX and return its magnitude. CL is lost.
; FUNCTION: NUMERIC 0x20a24923
WriteSign64 PROC
    mov     cl, PLUS_SIGN
    or      edx, edx
    jns     EmitSign64
    mov     cl, MINUS_SIGN
    neg     eax
    not     edx
    sbb     edx, -1

EmitSign64:
    mov     BYTE PTR [edi], cl
    inc     edi
    ret

; Shared tail of the longitude and latitude formats. The angle is in g_angleHigh:
; g_angleLow, g_isLatitude selects the scales.
WriteDMS::
    call    ExtractDegrees
    call    WriteDigits3
    mov     WORD PTR [edi], DEGREE_MARK
    add     edi, 2
    call    ExtractMinutes
    call    WriteDigits2
    mov     WORD PTR [edi], MINUTE_MARK
    add     edi, 2
    call    ExtractSeconds
    call    WriteDigits2
    mov     BYTE PTR [edi], DECIMAL_POINT
    inc     edi
    call    ExtractSecondFraction
    call    WriteDigits4
    mov     BYTE PTR [edi], SECOND_MARK
    inc     edi
    ret
WriteSign64 ENDP
