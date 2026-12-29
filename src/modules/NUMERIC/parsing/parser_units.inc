; FMT_Height. Select the input units from GLOBAL.units_of_measure. Both branches use the same destination and limits.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22b41
ParseHeight PROC USES edi, text:DWORD, destination:DWORD, limits:DWORD

    SelectUnits UNITS_METRIC, ParseHeightFeet, ParseUnsigned16
    ret
ParseHeight ENDP

; FMT_Altitude. Select the input units from GLOBAL.units_of_measure. Both branches use the same destination and limits.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22b7b
ParseAltitude PROC USES edi, text:DWORD, destination:DWORD, limits:DWORD

    SelectUnits UNITS_METRIC, ParseAltitudeFeet, ParseAltitudeMeters
    ret
ParseAltitude ENDP

; FMT_Length. Select the input units from GLOBAL.units_of_measure. Both branches use the same destination and limits.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22bb5
ParseLength PROC USES edi, text:DWORD, destination:DWORD, limits:DWORD

    SelectUnits UNITS_METRIC, ParseLengthFeet, ParseLengthMeters
    ret
ParseLength ENDP

; FMT_Pressure. Select the input units from GLOBAL.units_of_measure. Both branches use the same destination and limits.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22bef
ParsePressure PROC USES edi, text:DWORD, destination:DWORD, limits:DWORD

    SelectUnits UNITS_US, ParsePressureMillibars, ParsePressureInches
    ret
ParsePressure ENDP

; FMT_Temperature. Select the input units from GLOBAL.units_of_measure. Both branches use the same destination and limits.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22c29
ParseTemperature PROC USES edi, text:DWORD, destination:DWORD, limits:DWORD

    SelectUnits UNITS_US, ParseTemperatureCelsius, ParseTemperatureFahrenheit
    ret
ParseTemperature ENDP

; FMT_Position. Select the input units from GLOBAL.units_of_measure. Both branches use the same destination and limits.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22c63
ParsePosition PROC USES edi, text:DWORD, destination:DWORD, limits:DWORD

    SelectUnits UNITS_METRIC, ParsePositionFeet, ParsePositionMeters
    ret
ParsePosition ENDP

; FMT_DistanceFeet. Convert whole feet to unsigned 16.16 meters. The input bound includes a fraction of a foot.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22c9d
ParseDistanceFeet PROC USES edi, text:DWORD, destination:DWORD, limits:DWORD
    LOCAL number:FixedPair, meters:FixedPair, status:DWORD

    ReadNumber ParseUnsignedDecimal
    mov     status, eax
    AcceptTruncation
    cmp     number.highPart, MAX_DISTANCE_HIGH
    ja      tooLarge
    jb      convertFeet
    cmp     number.lowPart, MAX_DISTANCE_LOW
    ja      tooLarge

convertFeet:
    ; Only whole feet are converted after the fractional bound check.
    mov     edx, number.lowPart
    mov     eax, number.highPart
    shrd    edx, eax, 10h

    ConvertFeet edx
    cmp     meters.highPart, 0
    jne     tooLarge
    mov     edx, meters.lowPart

    CheckLimits esi, edx, DwordLimits, jb, jbe

tooLarge:
    mov     eax, ERR_TOO_LARGE
    jmp     done

storeResult:
    StoreNumber esi, DWORD, edx, status

done:
    ret
ParseDistanceFeet ENDP

; FMT_DistanceMeters. An unsigned distance in 16.16 meters uses the ordinary fixed-point parser.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22d29
ParseDistanceMeters PROC USES edx esi, text:DWORD, destination:DWORD, limits:DWORD
    ForwardFormat ParseFixed32
    ret
ParseDistanceMeters ENDP

; FMT_Distance. Select the input units from GLOBAL.units_of_measure. Both branches use the same destination and limits.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22d42
ParseDistance PROC USES edi, text:DWORD, destination:DWORD, limits:DWORD

    SelectUnits UNITS_METRIC, ParseDistanceFeet, ParseDistanceMeters
    ret
ParseDistance ENDP

; FMT_SignedFixed1x1. Output only. The input entry returns ERR_UNSUPPORTED.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22d7c
ParseSignedFixed1x1 PROC USES edi, text:DWORD, destination:DWORD, limits:DWORD
    UnsupportedFormat
    ret
ParseSignedFixed1x1 ENDP

; FMT_SignedFixed2x1. Output only. The input entry returns ERR_UNSUPPORTED.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22d93
ParseSignedFixed2x1 PROC USES edi, text:DWORD, destination:DWORD, limits:DWORD
    UnsupportedFormat
    ret
ParseSignedFixed2x1 ENDP

; FMT_SignedFixed3x1. Output only. The input entry returns ERR_UNSUPPORTED.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22daa
ParseSignedFixed3x1 PROC USES edi, text:DWORD, destination:DWORD, limits:DWORD
    UnsupportedFormat
    ret
ParseSignedFixed3x1 ENDP

; FMT_SignedFixed4x1. Output only. The input entry returns ERR_UNSUPPORTED.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22dc1
ParseSignedFixed4x1 PROC USES edi, text:DWORD, destination:DWORD, limits:DWORD
    UnsupportedFormat
    ret
ParseSignedFixed4x1 ENDP

; FMT_SignedFixed1x2. Output only. The input entry returns ERR_UNSUPPORTED.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22dd8
ParseSignedFixed1x2 PROC USES edi, text:DWORD, destination:DWORD, limits:DWORD
    UnsupportedFormat
    ret
ParseSignedFixed1x2 ENDP

; FMT_SignedFixed2x2. Output only. The input entry returns ERR_UNSUPPORTED.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22def
ParseSignedFixed2x2 PROC USES edi, text:DWORD, destination:DWORD, limits:DWORD
    UnsupportedFormat
    ret
ParseSignedFixed2x2 ENDP

; FMT_SignedFixed3x2. Output only. The input entry returns ERR_UNSUPPORTED.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22e06
ParseSignedFixed3x2 PROC USES edi, text:DWORD, destination:DWORD, limits:DWORD
    UnsupportedFormat
    ret
ParseSignedFixed3x2 ENDP

; FMT_SignedFixed1x3. Output only. The input entry returns ERR_UNSUPPORTED.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22e1d
ParseSignedFixed1x3 PROC USES edi, text:DWORD, destination:DWORD, limits:DWORD
    UnsupportedFormat
    ret
ParseSignedFixed1x3 ENDP

; FMT_SignedFixed2x3. Output only. The input entry returns ERR_UNSUPPORTED.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22e34
ParseSignedFixed2x3 PROC USES edi, text:DWORD, destination:DWORD, limits:DWORD
    UnsupportedFormat
    ret
ParseSignedFixed2x3 ENDP

; FMT_SignedFixed1x4. Output only. The input entry returns ERR_UNSUPPORTED.
; Stack arguments are text, destination and optional limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a22e4b
ParseSignedFixed1x4 PROC USES edi, text:DWORD, destination:DWORD, limits:DWORD
    UnsupportedFormat
    ret
ParseSignedFixed1x4 ENDP
