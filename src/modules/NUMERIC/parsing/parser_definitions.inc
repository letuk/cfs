; Parser results. DIGITS_DROPPED can accompany a stored value.
PARSE_OK                       EQU 0
ERR_UNSUPPORTED                EQU 1
ERR_NO_DESTINATION             EQU 2
ERR_CHARACTER                  EQU 4
ERR_BELOW_MINIMUM              EQU 5
ERR_ABOVE_MAXIMUM              EQU 6
ERR_MISPLACED                  EQU 8
ERR_NO_DIGITS                  EQU 9
ERR_DECIMAL_POINT              EQU 0Ah
ERR_TOO_LARGE                  EQU 0Bh
ERR_TOO_SMALL                  EQU 0Ch
DIGITS_DROPPED                 EQU 0Dh
ERR_MINUS_OR_SYMBOL            EQU 0Eh
ERR_TRANSPONDER                EQU 0Fh
ERR_DIRECTION                  EQU 10h

; Format indices in the dispatch table.
FMT_Unsigned16                 EQU 0
FMT_Fixed32                    EQU 1
FMT_BiasedFixed32              EQU 2
FMT_AltitudeFeet               EQU 3
FMT_MagneticHeading            EQU 4
FMT_Unused05                   EQU 5
FMT_HeightFeet                 EQU 6
FMT_Byte                       EQU 7
FMT_Unused08                   EQU 8
FMT_Unused09                   EQU 9
FMT_LengthFeet                 EQU 10
FMT_Level                      EQU 11
FMT_Percent                    EQU 12
FMT_Unused0D                   EQU 13
FMT_TrueHeading                EQU 14
FMT_Signed16                   EQU 15
FMT_Unused10                   EQU 16
FMT_Unused11                   EQU 17
FMT_ComFrequency               EQU 18
FMT_Zoom                       EQU 19
FMT_Longitude                  EQU 20
FMT_Latitude                   EQU 21
FMT_PositionFeet               EQU 22
FMT_PositionMeters             EQU 23
FMT_Unused18                   EQU 24
FMT_Transponder                EQU 25
FMT_SixDigits                  EQU 26
FMT_SevenDigits                EQU 27
FMT_SmallFixed32               EQU 28
FMT_LengthMeters               EQU 29
FMT_AltitudeMeters             EQU 30
FMT_OneDigit                   EQU 31
FMT_TwoDigits                  EQU 32
FMT_ThreeDigits                EQU 33
FMT_FourDigits                 EQU 34
FMT_HeadingDegrees             EQU 35
FMT_PressureMillibars          EQU 36
FMT_PressureInches             EQU 37
FMT_TemperatureCelsius         EQU 38
FMT_TemperatureFahrenheit      EQU 39
FMT_Fixed1x1                   EQU 40
FMT_Fixed2x1                   EQU 41
FMT_Fixed3x1                   EQU 42
FMT_Fixed4x1                   EQU 43
FMT_Fixed1x2                   EQU 44
FMT_Fixed2x2                   EQU 45
FMT_Fixed3x2                   EQU 46
FMT_Fixed1x3                   EQU 47
FMT_Fixed2x3                   EQU 48
FMT_Fixed1x4                   EQU 49
FMT_NavFrequency               EQU 50
FMT_NauticalMiles              EQU 51
FMT_Kilometers                 EQU 52
FMT_Unused35                   EQU 53
FMT_MagneticHeading2           EQU 54
FMT_Unused37                   EQU 55
FMT_Height                     EQU 56
FMT_Altitude                   EQU 57
FMT_Length                     EQU 58
FMT_Pressure                   EQU 59
FMT_Temperature                EQU 60
FMT_Position                   EQU 61
FMT_DistanceFeet               EQU 62
FMT_Distance                   EQU 63
FMT_DistanceMeters             EQU 64
FMT_SignedFixed1x1             EQU 65
FMT_SignedFixed2x1             EQU 66
FMT_SignedFixed3x1             EQU 67
FMT_SignedFixed4x1             EQU 68
FMT_SignedFixed1x2             EQU 69
FMT_SignedFixed2x2             EQU 70
FMT_SignedFixed3x2             EQU 71
FMT_SignedFixed1x3             EQU 72
FMT_SignedFixed2x3             EQU 73
FMT_SignedFixed1x4             EQU 74
FMT_TrueCourse                 EQU 75
FMT_MagneticCourse             EQU 76
FMT_MagneticCourse2            EQU 77
FMT_PositionWholeFeet          EQU 78
FMT_PositionWholeMeters        EQU 79
FMT_PositionWhole              EQU 80
FMT_Percent7                   EQU 81
FMT_Percent8                   EQU 82
FMT_Percent14                  EQU 83
FMT_Percent15                  EQU 84
FMT_Percent16                  EQU 85
FMT_Percent23                  EQU 86
FMT_Percent24                  EQU 87
FMT_Percent31                  EQU 88
FMT_Percent32                  EQU 89
FMT_PercentSigned14            EQU 90
FMT_Fixed3x2Word               EQU 91
FMT_LongitudeSeconds           EQU 92
FMT_LatitudeSeconds            EQU 93

OUTPUT_TRIMMED                 EQU 10000h
UNITS_US                       EQU 0
UNITS_METRIC                   EQU 2
WEST_SETTING                   EQU 1
NORTH_SETTING                  EQU 2
DIR_POSITIVE                   EQU 2
DIR_NEGATIVE                   EQU 3
DEFAULT_EAST                       EQU 4
DEFAULT_WEST                       EQU 5
PART_DEGREES                   EQU 6
PART_MINUTES                   EQU 7
PART_SECONDS                   EQU 8
DEGREE_MARK                    EQU 0B9h
EXTRA_BLANK                    EQU 0BBh
WHOLE_MASK                     EQU 0FFFF0000h
FRACTION_MASK                  EQU 0FFFFh
FIXED_BIAS                     EQU 40000000h
MAX_FEET_HEIGHT                EQU 100000
MAX_FEET_LENGTH                EQU 55061424
MAX_LEVEL                      EQU 10
MAX_PERCENT                    EQU 100
FULL_CIRCLE                    EQU 360
MAX_ZOOM                       EQU 512
MIN_ZOOM_FRACTION              EQU 4000h
LONGITUDE_LIMIT                EQU 180
LATITUDE_LIMIT                 EQU 90
MAX_TRANSPONDER                EQU 7777
MAX_SIX_DIGITS                 EQU 999999
MAX_SEVEN_DIGITS               EQU 9999999
MAX_ONE_DIGIT                  EQU 9
MAX_TWO_DIGITS                 EQU 99
MAX_THREE_DIGITS               EQU 999
MAX_FOUR_DIGITS                EQU 9999
MAX_WORD                       EQU 65535
MAX_COMPONENT                  EQU 59
MAX_FRACTION                   EQU 9999
MAX_COM                        EQU 88F999h
MIN_COM                        EQU 120000h
MAX_LOW_COM                    EQU 24F999h
MIN_HIGH_COM                   EQU 640000h
MIN_NAV                        EQU 6C0000h
MAX_NAV                        EQU 75F333h
MIN_PRESSURE                   EQU 847 * 16
MAX_PRESSURE                   EQU 1185 * 16
MIN_INCHES                     EQU 25 * 65536
MAX_INCHES                     EQU 35 * 65536
MIN_CELSIUS                    EQU -95 * 65536
MAX_CELSIUS                    EQU 75 * 65536
MIN_FAHRENHEIT                 EQU -139 * 65536
MAX_FAHRENHEIT                 EQU 167 * 65536
FREEZING_F                     EQU 32 * 65536
MAX_DISTANCE_HIGH              EQU 3
MAX_DISTANCE_LOW               EQU 47B1h
MAX_FIXED8_INPUT               EQU 0F4240h
PERCENT_BIAS                   EQU 4000h
MILLIBAR_HIGH_LIMIT            EQU 36
INCH_HIGH_LIMIT                EQU 37
MAX_BYTE                       EQU 255
MHZ_OFFSET                     EQU 100
SIGN_MINUS                     EQU 1
INTERNAL_POINT                 EQU 46
COMMA                          EQU 44
TAB_CHAR                       EQU 9
RADIX_TEN                      EQU 10
QUARTER_CHANNEL                EQU 64
HALF_CHANNEL                   EQU 128
THREE_QUARTERS                 EQU 192
FIRST_DECIMAL_WEIGHT           EQU 1000
HALF_UNIT                      EQU 32768
SECONDS_PER_MINUTE             EQU 60
CODE_DIGITS                    EQU 4
ZOOM_SHIFT                     EQU 10
DIGIT_MASK                     EQU 15

; The scanner keeps 48.16 values in two dwords. The coordinate scanner
; uses a separate whole field and a 16-bit fraction in a full dword.
FixedPair STRUCT
    lowPart DD ?
    highPart DD ?
FixedPair ENDS

AngleParts STRUCT
    degrees DD ?
    minutes DD ?
    minuteFraction DD ?
    seconds DD ?
    secondFraction DD ?
AngleParts ENDS

AngleScales STRUCT
    degreeScale DQ ?
    minuteScale DQ ?
    secondScale DQ ?
    fractionScale DQ ?
AngleScales ENDS

SymbolEntry STRUCT
    character DD ?
    symbolCode DD ?
SymbolEntry ENDS

SymbolTable STRUCT
    entryCount DD ?
    entries DD ?
SymbolTable ENDS

; SIF48 and ANGL48 have the same storage. Keep the pad word intact.
Coordinate48 STRUCT
    padding DW ?
    fractionWord DW ?
    wholePart DD ?
Coordinate48 ENDS

CoordinateLimits STRUCT
    minimum Coordinate48 <>
    maximum Coordinate48 <>
CoordinateLimits ENDS

ByteLimits STRUCT
    minimum DB ?
    maximum DB ?
ByteLimits ENDS

WordLimits STRUCT
    minimum DW ?
    maximum DW ?
WordLimits ENDS

DwordLimits STRUCT
    minimum DD ?
    maximum DD ?
DwordLimits ENDS

RadioScratch STRUCT
    unusedWord DW ?
    packedCode DW ?
RadioScratch ENDS

; Each format receives text, destination and optional limits on the stack.
; The scanners advance a private copy of text. EAX carries their status.
UnsupportedFormat MACRO
    mov     eax, text
    mov     eax, destination
    mov     eax, limits
    mov     eax, ERR_UNSUPPORTED
ENDM

ForwardFormat MACRO parser
    push    limits
    push    destination
    push    text
    call    parser
ENDM

SelectUnits MACRO setting, usualParser, alternateParser
    mov     edi, ImportTable.global.state
    cmp     [edi].GLOBAL.units_of_measure, setting
    je      alternateUnits
    ForwardFormat usualParser
    ret

alternateUnits:
    ForwardFormat alternateParser
ENDM

ReadNumber MACRO scanner
    lea     eax, number
    push    eax
    lea     eax, text
    push    eax
    call    scanner
ENDM

AcceptTruncation MACRO
    cmp     eax, DIGITS_DROPPED
    je      convertNumber
    cmp     eax, PARSE_OK
    jne     done

convertNumber:
ENDM

; Inclusive scalar limits. Pass the signed or unsigned branches for the
; destination type. Above the range falls through to the error return.
CheckLimits MACRO pointer, candidate, rangeType, lowerBranch, upperBranch
    mov     pointer, limits
    cmp     pointer, 0
    je      storeResult
    cmp     candidate, [pointer].rangeType.minimum
    lowerBranch belowMinimum
    cmp     candidate, [pointer].rangeType.maximum
    upperBranch storeResult
    mov     eax, ERR_ABOVE_MAXIMUM
    jmp     done

belowMinimum:
    mov     eax, ERR_BELOW_MINIMUM
    jmp     done
ENDM

; The caller has either left the scanner result in EAX or saved it
; before using EAX for the conversion.
StoreNumber MACRO pointer, width, candidate, savedStatus
    mov     pointer, destination
    mov     width PTR [pointer], candidate
    IFNB <savedStatus>
        mov     eax, savedStatus
    ENDIF
    cmp     eax, DIGITS_DROPPED
    je      done
    mov     eax, PARSE_OK
ENDM

; Reject a high dword outside +/-65535, then use the low 32 bits of
; the shifted number. The check allows the result to wrap.
ExtractSigned MACRO shiftCount
    mov     eax, number.highPart
    mov     ebx, number.lowPart
    shrd    ebx, eax, shiftCount
    cdq
    xor     eax, edx
    sub     eax, edx
    cmp     eax, FRACTION_MASK
    ja      tooLarge
ENDM

ConvertFeet MACRO inputFeet
    lea     eax, meters
    push    eax
    push    inputFeet
    call    FeetToMeters
ENDM

; Input in degrees (16.16). Zero is below range and 360 wraps to north.
; AX receives a binary angle, with one turn equal to 65536.
ConvertHeading MACRO
    mov     status, eax
    cmp     number.highPart, 0
    ja      tooLarge
    mov     eax, number.lowPart
    cmp     eax, 0
    je      belowMinimum
    xor     edx, edx
    shld    edx, eax, 10h
    cmp     edx, FULL_CIRCLE
    ja      aboveMaximum
    jne     convertHeading
    mov     eax, number.lowPart
    cmp     ax, 0
    ja      aboveMaximum
    xor     eax, eax

convertHeading:
    xor     edx, edx
    div     c_fullCircle
ENDM

; Round to the nearest decimal unit. Only DX is checked, so high
; digits of the product can wrap before the limit test.
ScaleDecimal MACRO scale, bound
    mov     status, eax
    cmp     number.highPart, 0
    ja      tooLarge
    mov     eax, number.lowPart
    mul     scale
    shld    edx, eax, 10h
    add     ax, ax
    adc     dx, 0
    jb      tooLarge
    cmp     dx, bound
    ja      tooLarge
ENDM

; EAX holds MHz in 16.16, BX the whole MHz. Pack the two low
; decimal digits of the whole part into BH. The fractional part
; uses a biased product and exact byte tests for channel spacing.
PackFrequency MACRO
    pushad
    mov     cx, ax
    mov     di, bx
    sub     bx, bx
    cmp     di, MHZ_OFFSET
    jb      getTens
    sub     di, MHZ_OFFSET
    cmp     di, MHZ_OFFSET
    ja      tooLarge

getTens:
    sub     di, RADIX_TEN
    js      packMHz
    add     bh, 10h
    jmp     getTens

packMHz:
    add     di, RADIX_TEN
    mov     ax, di
    or      bh, al
    mov     ax, RADIX_TEN
    mul     cx
    add     ax, RADIX_TEN
    adc     dl, 0
    shl     dl, 1
    shl     dl, 1
    shl     dl, 1
    shl     dl, 1
    mov     bl, dl
    or      ah, ah
    je      saveFrequency
ENDM

; EDX:AX holds the 48-bit result. Positions use unsigned fractions
; and an exclusive upper limit. Angles use signed fraction comparisons.
CheckCoordinate MACRO lowerFraction, upperWhole, upperFraction
    mov     esi, limits
    cmp     esi, 0
    je      storeResult
    cmp     edx, [esi].CoordinateLimits.minimum.wholePart
    jl      belowMinimum
    jg      checkMaximum
    cmp     ax, [esi].CoordinateLimits.minimum.fractionWord
    lowerFraction belowMinimum

checkMaximum:
    cmp     edx, [esi].CoordinateLimits.maximum.wholePart
    upperWhole aboveMaximum
    jl      storeResult
    cmp     ax, [esi].CoordinateLimits.maximum.fractionWord
    upperFraction storeResult
aboveMaximum:
    mov     eax, ERR_ABOVE_MAXIMUM
    jmp     done

belowMinimum:
    mov     eax, ERR_BELOW_MINIMUM
    jmp     done
ENDM

StoreCoordinate MACRO
    mov     esi, destination
    mov     [esi].Coordinate48.wholePart, edx
    mov     [esi].Coordinate48.fractionWord, ax
ENDM

ReadCoordinate MACRO degreeBound, scaleTable, defaultDir, symbolTable
    push    degreeBound
    lea     eax, number
    push    eax
    push    OFFSET scaleTable
    lea     eax, text
    push    eax
    push    defaultDir
    push    OFFSET symbolTable
    call    ParseAngle
ENDM

; Convert the shared 0.32 fraction to the requested binary precision.
StorePercent MACRO bits, width, candidate
    push    limits
    lea     eax, fraction
    push    eax
    push    text
    call    ParsePercentFraction
    cmp     eax, PARSE_OK
    jne     done
    mov     eax, fraction
    IF bits LT 32
        shr     eax, 32 - bits
    ENDIF
    mov     esi, destination
    mov     width PTR [esi], candidate
    mov     eax, PARSE_OK
ENDM

; Heading limits share the error branches for zero and over 360.
CheckHeading MACRO
    mov     esi, limits
    cmp     esi, 0
    je      storeResult
    cmp     ax, [esi].WordLimits.minimum
    jb      belowMinimum
    cmp     ax, [esi].WordLimits.maximum
    jbe     storeResult

aboveMaximum:
    mov     eax, ERR_ABOVE_MAXIMUM
    jmp     done

belowMinimum:
    mov     eax, ERR_BELOW_MINIMUM
    jmp     done
ENDM

; EDX:AX is already in the destination representation.
StorePosition MACRO
    StoreCoordinate
    mov     eax, status
    cmp     eax, DIGITS_DROPPED
    je      done
    mov     eax, PARSE_OK
ENDM

; Validate the whole string before converting any digits.
ValidateText MACRO validator
    push    esi
    call    validator
    cmp     eax, PARSE_OK
    jne     done
ENDM

ReadPart MACRO marker
    push    marker
    lea     eax, parts
    push    eax
    push    cursor
    call    ParseAnglePart
    cmp     eax, PARSE_OK
    jne     done
ENDM

; Accumulate the smallest units first, rounding between scales.
AccumulatePart MACRO component, bound, factor, bitWidth, shiftCount
    mov     edx, [ecx].AngleParts.component
    cmp     edx, bound
    ja      outOfRange
    push    esi
    lea     eax, [ebx].AngleScales.factor
    push    eax
    push    bitWidth
    push    edx
    call    AddScaledUnit
    push    shiftCount
    push    esi
    call    RoundShiftRight
ENDM

; Public so that the linker map and the reports show the data by name.
PUBLIC s_partSymbols, g_partSymbols, s_latitudeSymbols, g_latitudeSymbols
PUBLIC s_longitudeSymbols, g_longitudeSymbols, s_signSymbols, g_signSymbols
PUBLIC c_feetToMeters, c_longitudeUnits, c_latitudeUnits, c_ten, c_hundred
PUBLIC c_thousand, c_tenThousand, c_fullCircle, c_inchesToMillibars
PUBLIC c_fahrenheitToCelsius, c_parsers
