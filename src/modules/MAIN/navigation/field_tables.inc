; Tables in the code segment.

.code

PUBLIC g_daylightRules, g_adfFields, g_foundNdbFields, g_nav1Fields, g_nav2Fields, g_foundVorFields

; Copies bytes or converts values of a packed record for UTIL.DLL.
ByteField MACRO target, count
    FieldTransfer <count, FIELD_BYTE, FIELD_BYTE, OFFSET target>
ENDM

WordField MACRO target
    FieldTransfer <1, FIELD_WORD, FIELD_WORD_TARGET, OFFSET target>
ENDM

PositionField MACRO target
    FieldTransfer <SIZEOF LATLONALT / SIZEOF FIXED48, FIELD_FIXED48, FIELD_FIXED48_TARGET, OFFSET target>
ENDM

NdbFields MACRO station
    PositionField station.lla
    WordField station.signalStrength
    ByteField station.ident, IDENT_LENGTH
    ByteField station.stationName, NAME_LENGTH
ENDM

VorFields MACRO station
    PositionField station.lla
    WordField station.signalStrength
    WordField station.magvar
    ByteField station.code, 1
    WordField station.rangeMiles
    WordField station.localizerDirection
    ByteField station.ident, IDENT_LENGTH
    ByteField station.stationName, NAME_LENGTH
    ByteField station.glideSlopeLla, SIZEOF PackedPosition
    WordField station.glideSlopeQ17
ENDM

DmeFields MACRO station
    WordField station.dmeFlags
    ByteField station.dmeLla, SIZEOF PackedPosition
ENDM

; Day numbers are inclusive at the start and exclusive at the end.
; GLOBAL: MAIN 0x20943c00
g_daylightRules DaylightRule <94, 304, MINUTES_PER_HOUR>
                DaylightRule <94, 304, MINUTES_PER_HOUR>
                DaylightRule <87, 297, MINUTES_PER_HOUR>
                DaylightRule <87, 269, MINUTES_PER_HOUR>
                DaylightRule <87, 269, MINUTES_PER_HOUR>
g_daylightRuleCount EQU ($ - g_daylightRules) / SIZEOF DaylightRule

; GLOBAL: MAIN 0x20943c1e
g_adfFields LABEL FieldTransfer
    NdbFields g_adf
g_adfFieldsCount EQU ($ - g_adfFields) / SIZEOF FieldTransfer

; GLOBAL: MAIN 0x20943c5e
g_foundNdbFields LABEL FieldTransfer
    NdbFields g_foundNdb
g_foundNdbFieldsCount EQU ($ - g_foundNdbFields) / SIZEOF FieldTransfer

; GLOBAL: MAIN 0x20943c9e
g_nav1Fields LABEL FieldTransfer
    VorFields g_nav1
    DmeFields g_nav1
g_nav1FieldsCount EQU ($ - g_nav1Fields) / SIZEOF FieldTransfer

; GLOBAL: MAIN 0x20943d5e
g_nav2Fields LABEL FieldTransfer
    VorFields g_nav2
    DmeFields g_nav2
g_nav2FieldsCount EQU ($ - g_nav2Fields) / SIZEOF FieldTransfer

; The query omits both DME fields.
; GLOBAL: MAIN 0x20943e1e
g_foundVorFields LABEL FieldTransfer
    VorFields g_foundVor
g_foundVorFieldsCount EQU ($ - g_foundVorFields) / SIZEOF FieldTransfer
