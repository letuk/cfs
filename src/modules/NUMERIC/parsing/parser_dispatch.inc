.data
; GLOBAL: NUMERIC 0x20a270a0
s_partSymbols DD DEGREE_MARK, PART_DEGREES, "'", PART_MINUTES, '"', PART_SECONDS, '*', PART_DEGREES
; GLOBAL: NUMERIC 0x20a270c0
g_partSymbols DD 4, OFFSET s_partSymbols
; GLOBAL: NUMERIC 0x20a270c8
s_latitudeSymbols DD 'N', DIR_POSITIVE, 'n', DIR_POSITIVE, 'S', DIR_NEGATIVE, 's', DIR_NEGATIVE
; GLOBAL: NUMERIC 0x20a270e8
g_latitudeSymbols DD 4, OFFSET s_latitudeSymbols
; GLOBAL: NUMERIC 0x20a270f0
s_longitudeSymbols DD 'E', DIR_POSITIVE, 'e', DIR_POSITIVE, 'W', DIR_NEGATIVE, 'w', DIR_NEGATIVE
; GLOBAL: NUMERIC 0x20a27110
g_longitudeSymbols DD 4, OFFSET s_longitudeSymbols
; GLOBAL: NUMERIC 0x20a27118
s_signSymbols DD '+', 0, '-', 1
; GLOBAL: NUMERIC 0x20a27128
g_signSymbols DD 2, OFFSET s_signSymbols

.code
; 0.3048 meters per foot in unsigned 0.32.
; GLOBAL: NUMERIC 0x20a21020
c_feetToMeters DD 4E07625Fh
; Degrees, minutes, seconds and ten-thousandths of a second.
; Each scale includes the shifts used in AngleToFixed.
; GLOBAL: NUMERIC 0x20a21024
c_longitudeUnits DQ 0B60B60B60B60B6h, 308B91419CA252Ah, 33C812681E8B02Dh, 54D6BF8A3B0D8h
; GLOBAL: NUMERIC 0x20a21044
c_latitudeUnits DQ 1B21A8E38E38Eh, 73C2D097B425Eh, 7B7A781948B0Fh, 0CA4E97B6BCBh
; GLOBAL: NUMERIC 0x20a21064
c_ten DD 10
; GLOBAL: NUMERIC 0x20a21068
c_hundred DD 100
; GLOBAL: NUMERIC 0x20a2106c
c_thousand DD 1000
; GLOBAL: NUMERIC 0x20a21070
c_tenThousand DD 10000
; GLOBAL: NUMERIC 0x20a21074
c_fullCircle DD FULL_CIRCLE
; GLOBAL: NUMERIC 0x20a21078
c_inchesToMillibars DD 2219287
; GLOBAL: NUMERIC 0x20a2107c
c_fahrenheitToCelsius DD 36409
; GLOBAL: NUMERIC 0x20a21080
c_parsers DD OFFSET ParseUnsigned16              ; FMT_Unsigned16
    DD OFFSET ParseFixed32                 ; FMT_Fixed32
    DD OFFSET ParseBiasedFixed32           ; FMT_BiasedFixed32
    DD OFFSET ParseAltitudeFeet            ; FMT_AltitudeFeet
    DD OFFSET ParseMagneticHeading         ; FMT_MagneticHeading
    DD OFFSET ParseUnsupported             ; FMT_Unused05
    DD OFFSET ParseHeightFeet              ; FMT_HeightFeet
    DD OFFSET ParseByte                    ; FMT_Byte
    DD OFFSET ParseUnsupported             ; FMT_Unused08
    DD OFFSET ParseUnsupported             ; FMT_Unused09
    DD OFFSET ParseLengthFeet              ; FMT_LengthFeet
    DD OFFSET ParseLevel                   ; FMT_Level
    DD OFFSET ParsePercent                 ; FMT_Percent
    DD OFFSET ParseUnsupported             ; FMT_Unused0D
    DD OFFSET ParseTrueHeading             ; FMT_TrueHeading
    DD OFFSET ParseSigned16                ; FMT_Signed16
    DD OFFSET ParseUnsupported             ; FMT_Unused10
    DD OFFSET ParseUnsupported             ; FMT_Unused11
    DD OFFSET ParseComFrequency            ; FMT_ComFrequency
    DD OFFSET ParseZoom                    ; FMT_Zoom
    DD OFFSET ParseLongitude               ; FMT_Longitude
    DD OFFSET ParseLatitude                ; FMT_Latitude
    DD OFFSET ParsePositionFeet            ; FMT_PositionFeet
    DD OFFSET ParsePositionMeters          ; FMT_PositionMeters
    DD OFFSET ParseUnsupported             ; FMT_Unused18
    DD OFFSET ParseTransponder             ; FMT_Transponder
    DD OFFSET ParseSixDigits               ; FMT_SixDigits
    DD OFFSET ParseSevenDigits             ; FMT_SevenDigits
    DD OFFSET ParseSmallFixed32            ; FMT_SmallFixed32
    DD OFFSET ParseLengthMeters            ; FMT_LengthMeters
    DD OFFSET ParseAltitudeMeters          ; FMT_AltitudeMeters
    DD OFFSET ParseOneDigit                ; FMT_OneDigit
    DD OFFSET ParseTwoDigits               ; FMT_TwoDigits
    DD OFFSET ParseThreeDigits             ; FMT_ThreeDigits
    DD OFFSET ParseFourDigits              ; FMT_FourDigits
    DD OFFSET ParseHeadingDegrees          ; FMT_HeadingDegrees
    DD OFFSET ParsePressureMillibars       ; FMT_PressureMillibars
    DD OFFSET ParsePressureInches          ; FMT_PressureInches
    DD OFFSET ParseTemperatureCelsius      ; FMT_TemperatureCelsius
    DD OFFSET ParseTemperatureFahrenheit   ; FMT_TemperatureFahrenheit
    DD OFFSET ParseFixed1x1                ; FMT_Fixed1x1
    DD OFFSET ParseFixed2x1                ; FMT_Fixed2x1
    DD OFFSET ParseFixed3x1                ; FMT_Fixed3x1
    DD OFFSET ParseFixed4x1                ; FMT_Fixed4x1
    DD OFFSET ParseFixed1x2                ; FMT_Fixed1x2
    DD OFFSET ParseFixed2x2                ; FMT_Fixed2x2
    DD OFFSET ParseFixed3x2                ; FMT_Fixed3x2
    DD OFFSET ParseFixed1x3                ; FMT_Fixed1x3
    DD OFFSET ParseFixed2x3                ; FMT_Fixed2x3
    DD OFFSET ParseFixed1x4                ; FMT_Fixed1x4
    DD OFFSET ParseNavFrequency            ; FMT_NavFrequency
    DD OFFSET ParseNauticalMiles           ; FMT_NauticalMiles
    DD OFFSET ParseKilometers              ; FMT_Kilometers
    DD OFFSET ParseUnsupported             ; FMT_Unused35
    DD OFFSET ParseMagneticHeading2        ; FMT_MagneticHeading2
    DD OFFSET ParseUnsupported             ; FMT_Unused37
    DD OFFSET ParseHeight                  ; FMT_Height
    DD OFFSET ParseAltitude                ; FMT_Altitude
    DD OFFSET ParseLength                  ; FMT_Length
    DD OFFSET ParsePressure                ; FMT_Pressure
    DD OFFSET ParseTemperature             ; FMT_Temperature
    DD OFFSET ParsePosition                ; FMT_Position
    DD OFFSET ParseDistanceFeet            ; FMT_DistanceFeet
    DD OFFSET ParseDistance                ; FMT_Distance
    DD OFFSET ParseDistanceMeters          ; FMT_DistanceMeters
    DD OFFSET ParseSignedFixed1x1          ; FMT_SignedFixed1x1
    DD OFFSET ParseSignedFixed2x1          ; FMT_SignedFixed2x1
    DD OFFSET ParseSignedFixed3x1          ; FMT_SignedFixed3x1
    DD OFFSET ParseSignedFixed4x1          ; FMT_SignedFixed4x1
    DD OFFSET ParseSignedFixed1x2          ; FMT_SignedFixed1x2
    DD OFFSET ParseSignedFixed2x2          ; FMT_SignedFixed2x2
    DD OFFSET ParseSignedFixed3x2          ; FMT_SignedFixed3x2
    DD OFFSET ParseSignedFixed1x3          ; FMT_SignedFixed1x3
    DD OFFSET ParseSignedFixed2x3          ; FMT_SignedFixed2x3
    DD OFFSET ParseSignedFixed1x4          ; FMT_SignedFixed1x4
    DD OFFSET ParseTrueCourse              ; FMT_TrueCourse
    DD OFFSET ParseMagneticCourse          ; FMT_MagneticCourse
    DD OFFSET ParseMagneticCourse2         ; FMT_MagneticCourse2
    DD OFFSET ParsePositionWholeFeet       ; FMT_PositionWholeFeet
    DD OFFSET ParsePositionWholeMeters     ; FMT_PositionWholeMeters
    DD OFFSET ParsePositionWhole           ; FMT_PositionWhole
    DD OFFSET ParsePercent7                ; FMT_Percent7
    DD OFFSET ParsePercent8                ; FMT_Percent8
    DD OFFSET ParsePercent14               ; FMT_Percent14
    DD OFFSET ParsePercent15               ; FMT_Percent15
    DD OFFSET ParsePercent16               ; FMT_Percent16
    DD OFFSET ParsePercent23               ; FMT_Percent23
    DD OFFSET ParsePercent24               ; FMT_Percent24
    DD OFFSET ParsePercent31               ; FMT_Percent31
    DD OFFSET ParsePercent32               ; FMT_Percent32
    DD OFFSET ParsePercentSigned14         ; FMT_PercentSigned14
    DD OFFSET ParseFixed3x2Word            ; FMT_Fixed3x2Word
    DD OFFSET ParseLongitudeSeconds        ; FMT_LongitudeSeconds
    DD OFFSET ParseLatitudeSeconds         ; FMT_LatitudeSeconds
parsersEnd LABEL DWORD

; Parse a value without caller-supplied limits. EAX returns status.
; FUNCTION: NUMERIC 0x20a211f8
ParseValue PROC USES ebx esi edi, text:DWORD, formatId:DWORD, destination:DWORD
    push    0
    push    destination
    push    formatId
    push    text
    call    DispatchParser
    ret
ParseValue ENDP

; Parse with two limits in the destination representation. EAX returns status.
; FUNCTION: NUMERIC 0x20a21215
ParseValueInRange PROC USES ebx esi edi, text:DWORD, formatId:DWORD, destination:DWORD, limits:DWORD
    push    limits
    push    destination
    push    formatId
    push    text
    call    DispatchParser
    ret
ParseValueInRange ENDP

; Reject a null destination before looking up the format. Only the output trimming bit is ignored. EAX returns status.
; FUNCTION: NUMERIC 0x20a21233
DispatchParser PROC USES ebx esi edi, text:DWORD, formatId:DWORD, destination:DWORD, limits:DWORD
    mov     ebx, destination
    or      ebx, ebx
    je      noDestination
    mov     eax, formatId
    and     eax, NOT OUTPUT_TRIMMED
    cmp     eax, (parsersEnd - c_parsers) / 4
    jae     unsupported
    push    limits
    push    destination
    push    text
    call    c_parsers[eax*4]
    jmp     done

noDestination:
    mov     eax, ERR_NO_DESTINATION
    jmp     done

unsupported:
    mov     eax, ERR_UNSUPPORTED
    jmp     done

done:
    ret
DispatchParser ENDP
