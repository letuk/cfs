; Format numbers are indices in c_formatters. The flag is independent of the index.
FMT_UNSIGNED16                    EQU 000h
FMT_FIXED32                       EQU 001h
FMT_BIASED_FIXED32                EQU 002h
FMT_ALTITUDE_FEET                 EQU 003h
FMT_MAGNETIC_HEADING              EQU 004h
FMT_RESERVED_05                   EQU 005h
FMT_HEIGHT_FEET                   EQU 006h
FMT_BYTE                          EQU 007h
FMT_RESERVED_08                   EQU 008h
FMT_RESERVED_09                   EQU 009h
FMT_LENGTH_FEET                   EQU 00Ah
FMT_LEVEL                         EQU 00Bh
FMT_PERCENT                       EQU 00Ch
FMT_RESERVED_0D                   EQU 00Dh
FMT_TRUE_HEADING                  EQU 00Eh
FMT_SIGNED16                      EQU 00Fh
FMT_RESERVED_10                   EQU 010h
FMT_RESERVED_11                   EQU 011h
FMT_COM_FREQUENCY                 EQU 012h
FMT_ZOOM                          EQU 013h
FMT_LONGITUDE                     EQU 014h
FMT_LATITUDE                      EQU 015h
FMT_POSITION_FEET                 EQU 016h
FMT_POSITION_METERS               EQU 017h
FMT_RESERVED_18                   EQU 018h
FMT_TRANSPONDER                   EQU 019h
FMT_SIX_DIGITS                    EQU 01Ah
FMT_SEVEN_DIGITS                  EQU 01Bh
FMT_SMALL_FIXED32                 EQU 01Ch
FMT_LENGTH_METERS                 EQU 01Dh
FMT_ALTITUDE_METERS               EQU 01Eh
FMT_ONE_DIGIT                     EQU 01Fh
FMT_TWO_DIGITS                    EQU 020h
FMT_THREE_DIGITS                  EQU 021h
FMT_FOUR_DIGITS                   EQU 022h
FMT_HEADING_DEGREES               EQU 023h
FMT_PRESSURE_MILLIBARS            EQU 024h
FMT_PRESSURE_INCHES               EQU 025h
FMT_TEMPERATURE_CELSIUS           EQU 026h
FMT_TEMPERATURE_FAHRENHEIT        EQU 027h
FMT_FIXED1X1                      EQU 028h
FMT_FIXED2X1                      EQU 029h
FMT_FIXED3X1                      EQU 02Ah
FMT_FIXED4X1                      EQU 02Bh
FMT_FIXED1X2                      EQU 02Ch
FMT_FIXED2X2                      EQU 02Dh
FMT_FIXED3X2                      EQU 02Eh
FMT_FIXED1X3                      EQU 02Fh
FMT_FIXED2X3                      EQU 030h
FMT_FIXED1X4                      EQU 031h
FMT_NAV_FREQUENCY                 EQU 032h
FMT_NAUTICAL_MILES                EQU 033h
FMT_KILOMETERS                    EQU 034h
FMT_RESERVED_35                   EQU 035h
FMT_MAGNETIC_HEADING2             EQU 036h
FMT_SCALED128                     EQU 037h
FMT_HEIGHT                        EQU 038h
FMT_ALTITUDE                      EQU 039h
FMT_LENGTH                        EQU 03Ah
FMT_PRESSURE                      EQU 03Bh
FMT_TEMPERATURE                   EQU 03Ch
FMT_POSITION                      EQU 03Dh
FMT_DISTANCE_FEET                 EQU 03Eh
FMT_DISTANCE                      EQU 03Fh
FMT_DISTANCE_METERS               EQU 040h
FMT_SIGNED_FIXED1X1               EQU 041h
FMT_SIGNED_FIXED2X1               EQU 042h
FMT_SIGNED_FIXED3X1               EQU 043h
FMT_SIGNED_FIXED4X1               EQU 044h
FMT_SIGNED_FIXED1X2               EQU 045h
FMT_SIGNED_FIXED2X2               EQU 046h
FMT_SIGNED_FIXED3X2               EQU 047h
FMT_SIGNED_FIXED1X3               EQU 048h
FMT_SIGNED_FIXED2X3               EQU 049h
FMT_SIGNED_FIXED1X4               EQU 04Ah
FMT_TRUE_COURSE                   EQU 04Bh
FMT_MAGNETIC_COURSE               EQU 04Ch
FMT_MAGNETIC_COURSE2              EQU 04Dh
FMT_POSITION_WHOLE_FEET           EQU 04Eh
FMT_POSITION_WHOLE_METERS         EQU 04Fh
FMT_POSITION_WHOLE                EQU 050h
FMT_PERCENT7                      EQU 051h
FMT_PERCENT8                      EQU 052h
FMT_PERCENT14                     EQU 053h
FMT_PERCENT15                     EQU 054h
FMT_PERCENT16                     EQU 055h
FMT_PERCENT23                     EQU 056h
FMT_PERCENT24                     EQU 057h
FMT_PERCENT31                     EQU 058h
FMT_PERCENT32                     EQU 059h
FMT_PERCENT_SIGNED14              EQU 05Ah
FMT_FIXED3X2_WORD                 EQU 05Bh
FMT_LONGITUDE_SECONDS             EQU 05Ch
FMT_LATITUDE_SECONDS              EQU 05Dh

TRIM_ZEROS      EQU 10000h
FORMAT_MASK     EQU NOT TRIM_ZEROS
END_OF_LIST     EQU -1
US_UNITS        EQU 0
METRIC_UNITS    EQU 2
DEFAULT_CAPACITY EQU 256

; Both SIF48 and ANGL48 have the same padded layout. The formatter interprets
; the high part as signed in both cases.
Packed48 STRUCT
    padding     DW ?
    lowPart     DW ?
    highPart    DD ?
Packed48 ENDS

AngleParts STRUCT
    lowPart     DD ?
    highPart    DD ?
AngleParts ENDS

ASCII_ZERO      EQU '0'
ASCII_FIVE      EQU '5'
ASCII_NINE      EQU '9'
PLUS_SIGN       EQU '+'
MINUS_SIGN      EQU '-'
DECIMAL_POINT   EQU '.'
DEGREE_MARK     EQU 202Ah       ; "* " in memory
MINUTE_MARK     EQU 2027h       ; apostrophe and space
SECOND_MARK     EQU 22h
NIBBLE_PAIR     EQU 0F0Fh
DIGIT_PAIR      EQU 3030h
FIXED_BIAS      EQU 40000000h
DEGREES_PER_TURN EQU 360
HALF_DEGREE     EQU 91          ; in binary angle units
FEET_PER_METER  EQU 347E5h      ; 16.16
LENGTH_ROUNDING EQU 39          ; 24.8 meters
FEET_PER_NM     EQU 6080
METERS_PER_KM   EQU 1000
PRESSURE_SCALE  EQU 43BAh
PRESSURE_ROUNDING EQU 15AC3h
FAHRENHEIT_SCALE EQU 18
FAHRENHEIT_DIVISOR EQU 2560
FREEZING_POINT  EQU 32
ZOOM_SCALE      EQU 1024
LONGITUDE_ROUNDING EQU 2A6Bh
LATITUDE_ROUNDING EQU 65h
PERCENT_SCALE   EQU 100
SIGNED14_BIAS   EQU 4000h

; EBX points to a Packed48. EDX:EAX receives the sign-extended 48-bit value,
; with the binary point between AX and the upper half of EAX.
LoadPacked48 MACRO
    mov     edx, [ebx].Packed48.highPart
    xor     eax, eax
    shrd    eax, edx, 10h
    sar     edx, 10h
    mov     ax, [ebx].Packed48.lowPart
ENDM

; EAX holds a fraction with the given number of bits. Clamp it below one and
; expand it to 32 bits, with the new low bits set. The comparison is signed,
; so 31 bits are always clamped and print as 100 percent.
ExpandFraction MACRO bits
    LOCAL scale
    cmp     eax, 1 SHL bits
    jl      scale
    mov     eax, (1 SHL bits) - 1

scale:
    mov     ecx, -1
    shld    eax, ecx, 32 - bits
    call    WriteFractionAsPercent
ENDM

; Forward to the format for the unit system. The alternate one applies if the
; setting is active. EBX and EDI are passed on unchanged.
SelectUnits MACRO setting, usualFormat, alternateFormat
    LOCAL alternateUnits
    push    edi
    mov     edi, ImportTable.global.state
    cmp     [edi].GLOBAL.units_of_measure, setting
    pop     edi
    je      alternateUnits
    call    usualFormat
    ret

alternateUnits:
    call    alternateFormat
ENDM

; EAX holds a 16-bit binary angle. Round to whole degrees, print north as 360.
WriteCourse MACRO
    LOCAL writeDegrees
    mul     g_fullCircle
    xor     edx, edx
    shrd    edx, eax, 10h
    shr     eax, 10h
    add     edx, edx
    adc     eax, 0
    or      eax, eax
    jne     writeDegrees
    add     eax, DEGREES_PER_TURN

writeDegrees:
    call    WriteDigits3
ENDM

; Public so that the linker map and the reports show the data by name.
PUBLIC g_hundredMillion, g_tenMillion, g_million, g_hundredThousand, g_tenThousand
PUBLIC g_thousand, g_hundred, g_ten, g_fullCircle, g_zoomScale, g_longitudeDegree
PUBLIC g_longitudeMinute, g_longitudeSecond, g_longitudeFraction, g_latitudeDegree
PUBLIC g_latitudeMinute, g_latitudeSecond, g_latitudeFraction, c_fixed24One
PUBLIC c_fixed32One, c_metersToFeet, c_formatters, c_untrimmedFormats
