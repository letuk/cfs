; Uninitialized variables are common symbols as in the C units. MASM 6.11 only creates
; these outside of the segments.
; GLOBAL: NUMERIC 0x20a271f0
COMM C g_isLatitude:DWORD
; GLOBAL: NUMERIC 0x20a27200
COMM C g_angleHigh:DWORD
; GLOBAL: NUMERIC 0x20a27208
COMM C g_angleLow:DWORD
; GLOBAL: NUMERIC 0x20a27220
COMM C g_defaultText:BYTE:DEFAULT_CAPACITY

.data
; GLOBAL: NUMERIC 0x20a27130
g_hundredMillion DD 100000000
; GLOBAL: NUMERIC 0x20a27134
g_tenMillion DD 10000000
; GLOBAL: NUMERIC 0x20a27138
g_million DD 1000000
; GLOBAL: NUMERIC 0x20a2713c
g_hundredThousand DD 100000
; GLOBAL: NUMERIC 0x20a27140
g_tenThousand DD 10000
; GLOBAL: NUMERIC 0x20a27144
g_thousand DD METERS_PER_KM
; GLOBAL: NUMERIC 0x20a27148
g_hundred DD 100
; GLOBAL: NUMERIC 0x20a2714c
g_ten DD 10
; GLOBAL: NUMERIC 0x20a27150
g_fullCircle DD DEGREES_PER_TURN
; GLOBAL: NUMERIC 0x20a27154
g_zoomScale DD ZOOM_SCALE
; GLOBAL: NUMERIC 0x20a27158
g_longitudeDegree DQ 5B05B05B05B05B05h
; GLOBAL: NUMERIC 0x20a27160
g_longitudeMinute DQ 611722833944A55Bh
; GLOBAL: NUMERIC 0x20a27168
g_longitudeSecond DQ 679024D03D1605B6h
; GLOBAL: NUMERIC 0x20a27170
g_longitudeFraction DQ 54D6BF8A3B0D88FBh
; GLOBAL: NUMERIC 0x20a27178
g_latitudeDegree DQ 0D90D471C71C71Ch
; GLOBAL: NUMERIC 0x20a27180
g_latitudeMinute DQ 0E785A12F684BDAh
; GLOBAL: NUMERIC 0x20a27188
g_latitudeSecond DQ 0F6F4F0329161F9h
; GLOBAL: NUMERIC 0x20a27190
g_latitudeFraction DQ 0CA4E97B6BCBAC1h

.code
; GLOBAL: NUMERIC 0x20a23c60
c_fixed24One DD 1000000h
; GLOBAL: NUMERIC 0x20a23c64
c_fixed32One DQ 100000000h
; GLOBAL: NUMERIC 0x20a23c6c
c_metersToFeet DD FEET_PER_METER
; GLOBAL: NUMERIC 0x20a23c70
c_formatters DD OFFSET FormatUnsigned16            ; FMT_UNSIGNED16
    DD OFFSET FormatFixed32               ; FMT_FIXED32
    DD OFFSET FormatBiasedFixed32         ; FMT_BIASED_FIXED32
    DD OFFSET FormatAltitudeFeet          ; FMT_ALTITUDE_FEET
    DD OFFSET FormatMagneticHeading       ; FMT_MAGNETIC_HEADING
    DD OFFSET FormatUnsupported
    DD OFFSET FormatHeightFeet            ; FMT_HEIGHT_FEET
    DD OFFSET FormatByte                  ; FMT_BYTE
    DD OFFSET FormatUnsupported
    DD OFFSET FormatUnsupported
    DD OFFSET FormatLengthFeet            ; FMT_LENGTH_FEET
    DD OFFSET FormatLevel                 ; FMT_LEVEL
    DD OFFSET FormatPercent               ; FMT_PERCENT
    DD OFFSET FormatUnsupported
    DD OFFSET FormatTrueHeading           ; FMT_TRUE_HEADING
    DD OFFSET FormatSigned16              ; FMT_SIGNED16
    DD OFFSET FormatUnsupported
    DD OFFSET FormatUnsupported
    DD OFFSET FormatComFrequency          ; FMT_COM_FREQUENCY
    DD OFFSET FormatZoom                  ; FMT_ZOOM
    DD OFFSET FormatLongitude             ; FMT_LONGITUDE
    DD OFFSET FormatLatitude              ; FMT_LATITUDE
    DD OFFSET FormatPositionFeet          ; FMT_POSITION_FEET
    DD OFFSET FormatPositionMeters        ; FMT_POSITION_METERS
    DD OFFSET FormatUnsupported
    DD OFFSET FormatTransponder           ; FMT_TRANSPONDER
    DD OFFSET FormatSixDigits             ; FMT_SIX_DIGITS
    DD OFFSET FormatSevenDigits           ; FMT_SEVEN_DIGITS
    DD OFFSET FormatSmallFixed32          ; FMT_SMALL_FIXED32
    DD OFFSET FormatLengthMeters          ; FMT_LENGTH_METERS
    DD OFFSET FormatAltitudeMeters        ; FMT_ALTITUDE_METERS
    DD OFFSET FormatOneDigit              ; FMT_ONE_DIGIT
    DD OFFSET FormatTwoDigits             ; FMT_TWO_DIGITS
    DD OFFSET FormatThreeDigits           ; FMT_THREE_DIGITS
    DD OFFSET FormatFourDigits            ; FMT_FOUR_DIGITS
    DD OFFSET FormatHeadingDegrees        ; FMT_HEADING_DEGREES
    DD OFFSET FormatPressureMillibars     ; FMT_PRESSURE_MILLIBARS
    DD OFFSET FormatPressureInches        ; FMT_PRESSURE_INCHES
    DD OFFSET FormatTemperatureCelsius    ; FMT_TEMPERATURE_CELSIUS
    DD OFFSET FormatTemperatureFahrenheit ; FMT_TEMPERATURE_FAHRENHEIT
    DD OFFSET FormatFixed1x1              ; FMT_FIXED1X1
    DD OFFSET FormatFixed2x1              ; FMT_FIXED2X1
    DD OFFSET FormatFixed3x1              ; FMT_FIXED3X1
    DD OFFSET FormatFixed4x1              ; FMT_FIXED4X1
    DD OFFSET FormatFixed1x2              ; FMT_FIXED1X2
    DD OFFSET FormatFixed2x2              ; FMT_FIXED2X2
    DD OFFSET FormatFixed3x2              ; FMT_FIXED3X2
    DD OFFSET FormatFixed1x3              ; FMT_FIXED1X3
    DD OFFSET FormatFixed2x3              ; FMT_FIXED2X3
    DD OFFSET FormatFixed1x4              ; FMT_FIXED1X4
    DD OFFSET FormatNavFrequency          ; FMT_NAV_FREQUENCY
    DD OFFSET FormatNauticalMiles         ; FMT_NAUTICAL_MILES
    DD OFFSET FormatKilometers            ; FMT_KILOMETERS
    DD OFFSET FormatUnsupported
    DD OFFSET FormatMagneticHeading2      ; FMT_MAGNETIC_HEADING2
    DD OFFSET FormatScaled128             ; FMT_SCALED128
    DD OFFSET FormatHeight                ; FMT_HEIGHT
    DD OFFSET FormatAltitude              ; FMT_ALTITUDE
    DD OFFSET FormatLength                ; FMT_LENGTH
    DD OFFSET FormatPressure              ; FMT_PRESSURE
    DD OFFSET FormatTemperature           ; FMT_TEMPERATURE
    DD OFFSET FormatPosition              ; FMT_POSITION
    DD OFFSET FormatDistanceFeet          ; FMT_DISTANCE_FEET
    DD OFFSET FormatDistance              ; FMT_DISTANCE
    DD OFFSET FormatDistanceMeters        ; FMT_DISTANCE_METERS
    DD OFFSET FormatSignedFixed1x1        ; FMT_SIGNED_FIXED1X1
    DD OFFSET FormatSignedFixed2x1        ; FMT_SIGNED_FIXED2X1
    DD OFFSET FormatSignedFixed3x1        ; FMT_SIGNED_FIXED3X1
    DD OFFSET FormatSignedFixed4x1        ; FMT_SIGNED_FIXED4X1
    DD OFFSET FormatSignedFixed1x2        ; FMT_SIGNED_FIXED1X2
    DD OFFSET FormatSignedFixed2x2        ; FMT_SIGNED_FIXED2X2
    DD OFFSET FormatSignedFixed3x2        ; FMT_SIGNED_FIXED3X2
    DD OFFSET FormatSignedFixed1x3        ; FMT_SIGNED_FIXED1X3
    DD OFFSET FormatSignedFixed2x3        ; FMT_SIGNED_FIXED2X3
    DD OFFSET FormatSignedFixed1x4        ; FMT_SIGNED_FIXED1X4
    DD OFFSET FormatTrueCourse            ; FMT_TRUE_COURSE
    DD OFFSET FormatMagneticCourse        ; FMT_MAGNETIC_COURSE
    DD OFFSET FormatMagneticCourse2       ; FMT_MAGNETIC_COURSE2
    DD OFFSET FormatPositionWholeFeet     ; FMT_POSITION_WHOLE_FEET
    DD OFFSET FormatPositionWholeMeters   ; FMT_POSITION_WHOLE_METERS
    DD OFFSET FormatPositionWhole         ; FMT_POSITION_WHOLE
    DD OFFSET FormatPercent7              ; FMT_PERCENT7
    DD OFFSET FormatPercent8              ; FMT_PERCENT8
    DD OFFSET FormatPercent14             ; FMT_PERCENT14
    DD OFFSET FormatPercent15             ; FMT_PERCENT15
    DD OFFSET FormatPercent16             ; FMT_PERCENT16
    DD OFFSET FormatPercent23             ; FMT_PERCENT23
    DD OFFSET FormatPercent24             ; FMT_PERCENT24
    DD OFFSET FormatPercent31             ; FMT_PERCENT31
    DD OFFSET FormatPercent32             ; FMT_PERCENT32
    DD OFFSET FormatPercentSigned14       ; FMT_PERCENT_SIGNED14
    DD OFFSET FormatFixed3x2Word          ; FMT_FIXED3X2_WORD
    DD OFFSET FormatLongitudeSeconds      ; FMT_LONGITUDE_SECONDS
    DD OFFSET FormatLatitudeSeconds       ; FMT_LATITUDE_SECONDS
formattersEnd LABEL DWORD
; GLOBAL: NUMERIC 0x20a23de8
c_untrimmedFormats DD FMT_MAGNETIC_HEADING, FMT_TRUE_HEADING, FMT_LONGITUDE, FMT_LATITUDE, FMT_MAGNETIC_HEADING2, END_OF_LIST

; Returns the start of the text, or zero for an unknown format.
; FUNCTION: NUMERIC 0x20a23e00
FormatValue PROC USES ebx esi edi, value:DWORD, formatCode:DWORD, text:DWORD
    mov     esi, ImportTable.global.state
    mov     eax, formatCode
    mov     ebx, value
    mov     edi, text
    or      edi, edi
    jne     CheckFormat
    lea     edi, g_defaultText

CheckFormat:
    and     eax, FORMAT_MASK
    cmp     eax, (formattersEnd - c_formatters) / 4
    jae     InvalidFormat
    push    edi
    call    c_formatters[eax*4]
    mov     BYTE PTR [edi], 0
    pop     eax
    test    formatCode, TRIM_ZEROS
    je      ReturnText
    mov     esi, OFFSET c_untrimmedFormats

; formatCode still contains TRIM_ZEROS here, so no entry of the list ever matches.
CheckTrimException:
    mov     ebx, DWORD PTR [esi]
    cmp     ebx, END_OF_LIST
    je      RemovePadding
    cmp     ebx, formatCode
    je      ReturnText
    add     esi, 4
    jmp     CheckTrimException

RemovePadding:
    push    eax
    push    eax
    call    TrimLeadingZeros
    pop     eax

ReturnText:
    ret

InvalidFormat:
    xor     eax, eax
    ret
FormatValue ENDP
