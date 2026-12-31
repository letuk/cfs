; Chain rates and notification
CHAIN_FRAME EQU 1
CHAIN_1_HZ EQU 3
CHAIN_NOTIFICATION EQU 20
NOTIFY_CRASH EQU 82h
EVENT_SLEW_OFF EQU 100c2h
EVENT_SLEW_ON EQU 100c3h

; Failure tests
LAMP_FAILURE_BIT EQU 8
LAMP_THRESHOLD EQU 0d1b71h ; 0.0002 of 2^32
FAILURE_INTERVAL EQU 120
RELIABILITY_MAX EQU 100
FAILURE_MASK EQU 0eh
FAILED EQU 1
REPAIR_SPEED_LIMIT EQU 7fffh
SYSTEM_FAILURE_TEXT EQU 276h
MESSAGE_CLASS EQU 5
FAILURE_TICKS EQU 108
CRASH_TICKS EQU 60
TEXT_SIZE EQU 64

; Crash codes and stages
DEMO_MODE EQU 5
CRASH_TEXT_BASE EQU 258h ; Texts 602 to 620 for the even codes
CRASH_GENERIC EQU 4
CRASH_BUILDING EQU 6
CRASH_WATER EQU 8
CRASH_BUILDING_ALT EQU 14
CRASH_AIRCRAFT EQU 16
CRASH_FUEL_TRUCK EQU 18
CRASH_OBJECT EQU 20
CRASH_SOUND EQU 13
CRASH_CONTROL EQU 8
VIEW_WINDOW EQU 3
NORMAL_VIEW EQU 0
SPOT_MODE EQU 4
START_CRASH EQU 5
START_SPOT EQU 7
WAIT_DAMAGE EQU 6
RELEASE_CONTROL EQU 4
WAIT_SOUND EQU 3
CHECK_CYCLE EQU 2
FINISH_CRASH EQU 1
; GLOBAL.vertical_speed has 256 units per m/s. The limit is 32767 feet per minute.
SPEED_LIMIT EQU 0a674h
; 196.85 / 256 * 2^32, feet per minute for one unit. The signed IMUL takes it as a
; negative number, so the factor is 0.769 - 1 = -0.231. Retail defect.
FEET_PER_MINUTE EQU 0c4d9b366h
KNOT_SHIFT EQU 7

SoundRequest STRUCT
    crashCode DD ?
    finished DD ?
SoundRequest ENDS

; The chain dispatcher supplies two words of application data. Both handlers
; load the arguments into EAX in order, even though neither uses their values.
READ_EVENT MACRO
    mov     eax, eventValue
    mov     eax, eventData
ENDM

SHOW_MESSAGE MACRO textId, ticks
    CALL_API resource_string_get, textId, ADDR messageText, TEXT_SIZE
    CALL_MODULE messages, MessageLinkage, show, ADDR messageText, MESSAGE_CLASS, ticks, 0
ENDM

RESET_FAILURE MACRO field
    LOCAL nextField
    cmp     [edi].GLOBAL.field, FAILED
    jne     nextField
    mov     [edi].GLOBAL.field, 0
nextField:
ENDM
