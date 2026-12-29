; FMT_TRANSPONDER
; FUNCTION: NUMERIC 0x20a24088
FormatTransponder PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    mov     ebx, eax
    shr     eax, 4
    and     eax, NIBBLE_PAIR
    and     ebx, NIBBLE_PAIR
    add     eax, DIGIT_PAIR
    add     ebx, DIGIT_PAIR
    xchg    ah, bl
    mov     WORD PTR [edi], bx
    mov     WORD PTR [edi+2], ax
    add     edi, 4
    ret
FormatTransponder ENDP

; FMT_SIX_DIGITS
; FUNCTION: NUMERIC 0x20a240b5
FormatSixDigits PROC
    mov     eax, DWORD PTR [ebx]
    xor     edx, edx
    call    WriteDigits6
    ret
FormatSixDigits ENDP

; FMT_SEVEN_DIGITS
; FUNCTION: NUMERIC 0x20a240bf
FormatSevenDigits PROC
    mov     eax, DWORD PTR [ebx]
    xor     edx, edx
    call    WriteDigits7
    ret
FormatSevenDigits ENDP

; FMT_SMALL_FIXED32
; FUNCTION: NUMERIC 0x20a240c9
FormatSmallFixed32 PROC
    mov     eax, DWORD PTR [ebx]
    xor     edx, edx
    call    WriteFixed16Digits2
    ret
FormatSmallFixed32 ENDP

; FMT_LENGTH_METERS
; FUNCTION: NUMERIC 0x20a240d3
FormatLengthMeters PROC
    mov     eax, DWORD PTR [ebx]
    cdq
    call    WriteSign32
    shr     eax, 8
    call    WriteDigits6
    ret
FormatLengthMeters ENDP

; FMT_ALTITUDE_METERS
; EDX keeps the sign of the value before the ground altitude is added, so the
; shift brings that sign into the top byte.
; FUNCTION: NUMERIC 0x20a240e4
FormatAltitudeMeters PROC
    mov     eax, DWORD PTR [ebx]
    cdq
    add     eax, [esi].GLOBAL.ground_alt
    call    WriteSign32
    shrd    eax, edx, 8
    call    WriteDigits6
    ret
FormatAltitudeMeters ENDP

; FMT_ONE_DIGIT
; FUNCTION: NUMERIC 0x20a240f9
FormatOneDigit PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    call    WriteLastDigit
    ret
FormatOneDigit ENDP

; FMT_TWO_DIGITS
; FUNCTION: NUMERIC 0x20a24104
FormatTwoDigits PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    call    WriteDigits2
    ret
FormatTwoDigits ENDP

; FMT_THREE_DIGITS
; FUNCTION: NUMERIC 0x20a2410f
FormatThreeDigits PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    call    WriteDigits3
    ret
FormatThreeDigits ENDP

; FMT_FOUR_DIGITS
; FUNCTION: NUMERIC 0x20a2411a
FormatFourDigits PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    call    WriteDigits4
    ret
FormatFourDigits ENDP

; FMT_HEADING_DEGREES
; FUNCTION: NUMERIC 0x20a24125
FormatHeadingDegrees PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    add     eax, HALF_DEGREE
    mul     g_fullCircle
    shr     eax, 10h
    call    WriteDigits3
    ret
FormatHeadingDegrees ENDP

; FMT_PRESSURE_MILLIBARS
; FUNCTION: NUMERIC 0x20a2413c
FormatPressureMillibars PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    add     eax, 8
    shr     eax, 4
    call    WriteDigits4
    ret
FormatPressureMillibars ENDP

; FMT_PRESSURE_INCHES
; 1/16 millibar to 24.8 inches of mercury.
; FUNCTION: NUMERIC 0x20a2414d
FormatPressureInches PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    shr     eax, 1
    shl     eax, 10h
    add     eax, PRESSURE_ROUNDING
    mov     ebx, PRESSURE_SCALE
    div     ebx
    shr     eax, 2
    call    WriteFixed8Digits2
    ret
FormatPressureInches ENDP

; FMT_TEMPERATURE_CELSIUS
; FUNCTION: NUMERIC 0x20a2416c
FormatTemperatureCelsius PROC
    movsx   eax, WORD PTR [ebx]
    cdq
    add     eax, 80h
    sar     eax, 8
    call    WriteSign32
    call    WriteDigits3
    ret
FormatTemperatureCelsius ENDP

; FMT_TEMPERATURE_FAHRENHEIT
; 8.8 degrees Celsius. The rounding also adds the scale factor left in EBX.
; FUNCTION: NUMERIC 0x20a24183
FormatTemperatureFahrenheit PROC
    movsx   eax, WORD PTR [ebx]
    cdq
    mov     ebx, FAHRENHEIT_SCALE
    imul    ebx
    add     eax, FAHRENHEIT_DIVISOR / 2
    or      eax, eax
    jns     FinishRounding
    sub     eax, FAHRENHEIT_DIVISOR

FinishRounding:
    add     eax, ebx
    cdq
    mov     ebx, FAHRENHEIT_DIVISOR
    idiv    ebx
    add     eax, FREEZING_POINT
    call    WriteSign32
    call    WriteDigits3
    ret
FormatTemperatureFahrenheit ENDP

; FMT_FIXED1X1
; FUNCTION: NUMERIC 0x20a241b4
FormatFixed1x1 PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    call    WriteFixed4Digits1
    ret
FormatFixed1x1 ENDP

; FMT_FIXED2X1
; FUNCTION: NUMERIC 0x20a241bf
FormatFixed2x1 PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    call    WriteFixed4Digits2
    ret
FormatFixed2x1 ENDP

; FMT_FIXED3X1
; FUNCTION: NUMERIC 0x20a241ca
FormatFixed3x1 PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    call    WriteFixed4Digits3
    ret
FormatFixed3x1 ENDP

; FMT_FIXED4X1
; FUNCTION: NUMERIC 0x20a241d5
FormatFixed4x1 PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    call    WriteFixed4Digits4
    ret
FormatFixed4x1 ENDP

; FMT_FIXED1X2
; FUNCTION: NUMERIC 0x20a241e0
FormatFixed1x2 PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    call    WriteFixed8Digits1
    ret
FormatFixed1x2 ENDP

; FMT_FIXED2X2
; FUNCTION: NUMERIC 0x20a241eb
FormatFixed2x2 PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    call    WriteFixed8Digits2
    ret
FormatFixed2x2 ENDP

; FMT_FIXED3X2
; FUNCTION: NUMERIC 0x20a241f6
FormatFixed3x2 PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    call    WriteFixed8Digits3
    ret
FormatFixed3x2 ENDP

; FMT_FIXED1X3
; FUNCTION: NUMERIC 0x20a24201
FormatFixed1x3 PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    call    WriteFixed12Digits1
    ret
FormatFixed1x3 ENDP

; FMT_FIXED2X3
; FUNCTION: NUMERIC 0x20a2420c
FormatFixed2x3 PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    call    WriteFixed12Digits2
    ret
FormatFixed2x3 ENDP

; FMT_FIXED1X4
; FUNCTION: NUMERIC 0x20a24217
FormatFixed1x4 PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    call    WriteFixed16Digits1
    ret
FormatFixed1x4 ENDP

; FMT_NAV_FREQUENCY
; FUNCTION: NUMERIC 0x20a24222
FormatNavFrequency PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    mov     ebx, eax
    shr     eax, 4
    and     eax, NIBBLE_PAIR
    and     ebx, NIBBLE_PAIR
    add     eax, DIGIT_PAIR
    add     ebx, DIGIT_PAIR
    mov     dl, '1'
    mov     dh, ah
    mov     WORD PTR [edi], dx
    mov     dh, DECIMAL_POINT
    mov     dl, bh
    mov     WORD PTR [edi+2], dx
    mov     ah, bl
    mov     WORD PTR [edi+4], ax
    add     edi, 6
    ret
FormatNavFrequency ENDP

; FMT_NAUTICAL_MILES
; FUNCTION: NUMERIC 0x20a2425b
FormatNauticalMiles PROC
    mov     eax, DWORD PTR [ebx]
    xor     edx, edx
    call    MetersToFeet
    mov     ebx, FEET_PER_NM
    div     ebx
    cmp     edx, FEET_PER_NM / 2
    cmc
    adc     eax, 0
    call    WriteDigits5
    ret
FormatNauticalMiles ENDP

; FMT_KILOMETERS
; FUNCTION: NUMERIC 0x20a2427b
FormatKilometers PROC
    mov     eax, DWORD PTR [ebx]
    xor     edx, edx
    div     g_thousand
    cmp     edx, METERS_PER_KM / 2
    cmc
    adc     eax, 0
    call    WriteDigits5
    ret
FormatKilometers ENDP

; FMT_MAGNETIC_HEADING2
; FUNCTION: NUMERIC 0x20a24295
FormatMagneticHeading2 PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    sub     ax, [esi].GLOBAL.magvar
    call    WriteHeading
    ret
FormatMagneticHeading2 ENDP

; FMT_SCALED128
; Divide by 128. Values from 1 to 127 print as one.
; FUNCTION: NUMERIC 0x20a242a7
FormatScaled128 PROC
    mov     eax, DWORD PTR [ebx]
    xor     edx, edx
    mov     ebx, 2000000h
    mul     ebx
    cmp     eax, 0
    xchg    edx, eax
    or      eax, eax
    jne     WriteScaledValue
    or      edx, edx
    je      WriteScaledValue
    inc     eax

WriteScaledValue:
    call    WriteDigits6
    ret
FormatScaled128 ENDP
