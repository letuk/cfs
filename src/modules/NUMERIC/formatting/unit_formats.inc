; FMT_HEIGHT
; FUNCTION: NUMERIC 0x20a242c5
FormatHeight PROC
    SelectUnits METRIC_UNITS, FormatHeightFeet, FormatUnsigned16
    ret
FormatHeight ENDP

; FMT_ALTITUDE
; FUNCTION: NUMERIC 0x20a242e3
FormatAltitude PROC
    SelectUnits METRIC_UNITS, FormatAltitudeFeet, FormatAltitudeMeters
    ret
FormatAltitude ENDP

; FMT_LENGTH
; FUNCTION: NUMERIC 0x20a24301
FormatLength PROC
    SelectUnits METRIC_UNITS, FormatLengthFeet, FormatLengthMeters
    ret
FormatLength ENDP

; FMT_PRESSURE
; FUNCTION: NUMERIC 0x20a2431f
FormatPressure PROC
    SelectUnits US_UNITS, FormatPressureMillibars, FormatPressureInches
    ret
FormatPressure ENDP

; FMT_TEMPERATURE
; FUNCTION: NUMERIC 0x20a2433d
FormatTemperature PROC
    SelectUnits US_UNITS, FormatTemperatureCelsius, FormatTemperatureFahrenheit
    ret
FormatTemperature ENDP

; FMT_POSITION
; FUNCTION: NUMERIC 0x20a2435b
FormatPosition PROC
    SelectUnits METRIC_UNITS, FormatPositionFeet, FormatPositionMeters
    ret
FormatPosition ENDP

; FMT_DISTANCE_FEET
; FUNCTION: NUMERIC 0x20a24379
FormatDistanceFeet PROC
    mov     eax, DWORD PTR [ebx]
    xor     edx, edx
    call    MetersToFeet
    shrd    eax, edx, 10h
    call    WriteDigits5
    ret
FormatDistanceFeet ENDP

; FMT_DISTANCE
; FUNCTION: NUMERIC 0x20a2438c
FormatDistance PROC
    SelectUnits METRIC_UNITS, FormatDistanceFeet, FormatDistanceMeters
    ret
FormatDistance ENDP

; FMT_DISTANCE_METERS
; FUNCTION: NUMERIC 0x20a243aa
FormatDistanceMeters PROC
    mov     eax, DWORD PTR [ebx]
    xor     edx, edx
    shr     eax, 10h
    call    WriteDigits5
    ret
FormatDistanceMeters ENDP
