; Each format receives the value address in EBX, the GLOBAL state in ESI and the
; text cursor in EDI, which it advances. The other registers are scratch.

; Format 05h, 08h, 09h, 0dh, 10h, 11h, 18h, ASCII_FIVE
; FUNCTION: NUMERIC 0x20a23e6e
FormatUnsupported PROC
    ret
FormatUnsupported ENDP

; FMT_UNSIGNED16
; FUNCTION: NUMERIC 0x20a23e6f
FormatUnsigned16 PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    call    WriteDigits5
    ret
FormatUnsigned16 ENDP

; FMT_FIXED32
; FUNCTION: NUMERIC 0x20a23e7a
FormatFixed32 PROC
    mov     eax, DWORD PTR [ebx]
    xor     edx, edx
    call    WriteFixed16Digits5
    ret
FormatFixed32 ENDP

; FMT_BIASED_FIXED32
; FUNCTION: NUMERIC 0x20a23e84
FormatBiasedFixed32 PROC
    mov     eax, DWORD PTR [ebx]
    xor     edx, edx
    add     eax, FIXED_BIAS
    call    WriteFixed16Digits5
    ret
FormatBiasedFixed32 ENDP

; FMT_ALTITUDE_FEET
; FUNCTION: NUMERIC 0x20a23e93
FormatAltitudeFeet PROC
    mov     eax, DWORD PTR [ebx]
    cdq
    add     eax, [esi].GLOBAL.ground_alt
    call    WriteSign32
    call    MetersToFeet
    shrd    eax, edx, 8
    call    WriteDigits6
    ret
FormatAltitudeFeet ENDP

; FMT_MAGNETIC_HEADING
; FUNCTION: NUMERIC 0x20a23ead
FormatMagneticHeading PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    sub     ax, [esi].GLOBAL.magvar
    call    WriteHeading
    ret
FormatMagneticHeading ENDP

; FMT_HEIGHT_FEET
; FUNCTION: NUMERIC 0x20a23ebf
FormatHeightFeet PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    call    MetersToFeet
    call    WriteDigits6
    ret
FormatHeightFeet ENDP

; FMT_BYTE
; FUNCTION: NUMERIC 0x20a23ecf
FormatByte PROC
    movzx   eax, BYTE PTR [ebx]
    xor     edx, edx
    call    WriteDigits3
    ret
FormatByte ENDP

; FMT_LENGTH_FEET
; FUNCTION: NUMERIC 0x20a23eda
FormatLengthFeet PROC
    mov     eax, DWORD PTR [ebx]
    cdq
    or      edx, edx
    js      RoundNegative
    add     eax, LENGTH_ROUNDING
    adc     edx, 0
    jmp     ConvertLength

RoundNegative:
    sub     eax, LENGTH_ROUNDING
    sbb     edx, 0

ConvertLength:
    call    WriteSign32
    call    MetersToFeet
    shrd    eax, edx, 8
    call    WriteDigits6
    ret
FormatLengthFeet ENDP

; FMT_LEVEL
; FUNCTION: NUMERIC 0x20a23f03
FormatLevel PROC
    movzx   eax, BYTE PTR [ebx]
    xor     edx, edx
    call    WriteDigits2
    ret
FormatLevel ENDP

; FMT_PERCENT
; FUNCTION: NUMERIC 0x20a23f0e
FormatPercent PROC
    movzx   eax, BYTE PTR [ebx]
    xor     edx, edx
    call    WriteDigits3
    ret
FormatPercent ENDP

; FMT_TRUE_HEADING
; FUNCTION: NUMERIC 0x20a23f19
FormatTrueHeading PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    call    WriteHeading
    ret
FormatTrueHeading ENDP

; FMT_SIGNED16
; FUNCTION: NUMERIC 0x20a23f24
FormatSigned16 PROC
    movsx   eax, WORD PTR [ebx]
    cdq
    call    WriteSign32
    call    WriteDigits5
    ret
FormatSigned16 ENDP

; FMT_COM_FREQUENCY
; 25 kHz channels store two decimals. The third follows from the second.
; Only DI is advanced for it, as in retail.
; FUNCTION: NUMERIC 0x20a23f33
FormatComFrequency PROC
    call    FormatNavFrequency
    mov     al, ASCII_ZERO
    cmp     bl, ASCII_ZERO
    je      AppendChannelDigit
    cmp     bl, ASCII_FIVE
    je      AppendChannelDigit
    mov     al, ASCII_FIVE

AppendChannelDigit:
    mov     BYTE PTR [edi], al
    inc     di
    ret
FormatComFrequency ENDP

; FMT_ZOOM
; FUNCTION: NUMERIC 0x20a23f4b
FormatZoom PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    mul     g_zoomScale
    shr     eax, 8
    call    WriteFixed8Digits3
    ret
FormatZoom ENDP
