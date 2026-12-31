; One-second dispatch states, in table order.
STATE_IDLE EQU 0
STATE_BEGIN EQU 1
STATE_SELECT EQU 2
STATE_TRACK EQU 3
STATE_RELEASE EQU 4
STATE_ANNOUNCE EQU 5
STATE_LANDED EQU 6

; The strings are in ENGLISH.FLL. The two departure entries share one message.
MSG_INSTRUCTOR EQU 500
MSG_STUDENT EQU 501
MSG_LANDED EQU 504
MSG_NO_AIRPORT EQU 532
MAN_SKIP EQU 0 ; continue
MAN_FINAL EQU 1 ; final turn
MAN_ENTRY EQU 2 ; enter downwind
MAN_DESCENT EQU 3 ; descend downwind
MAN_BASE EQU 4 ; turn base
MAN_RETURN EQU 5 ; return to field
MAN_ANGLE45 EQU 6 ; enter at 45
MAN_DOWNWIND EQU 7 ; turn downwind
MAN_DEPART EQU 8 ; depart
MAN_CROSSWIND EQU 9 ; turn crosswind
MAN_FLAPS EQU 10 ; depart with flaps
MAN_LOWER EQU 11 ; descend to pattern

MSG_CONTINUE EQU 502
MSG_FINAL_TURN EQU 508
MSG_ENTER_DOWNWIND EQU 505
MSG_DESCEND_DOWNWIND EQU 506
MSG_TURN_BASE EQU 507
MSG_RETURN_TO_FIELD EQU 517
MSG_ENTER_AT_45 EQU 531
MSG_TURN_DOWNWIND EQU 510
MSG_DEPART EQU 514
MSG_TURN_CROSSWIND EQU 515
MSG_DESCEND_TO_PATTERN EQU 520

MESSAGE_CLASS EQU 4
MESSAGE_TICKS EQU 90
TEXT_CAPACITY EQU 256
AIRPORT_NAME_SIZE EQU 31
RUNWAY_LABEL_SIZE EQU AIRPORT_NAME_SIZE + 4
RUNWAY_RECORD EQU 7
SEARCH_RADIUS_METERS EQU 100000
NO_RUNWAY EQU 0ffffh
; Event sent on final when the lights are off. Exact event name unknown.
LIGHTS_EVENT EQU 100d7h
PATTERN_METERS EQU 305
LOW_CLEARANCE_METERS EQU 30
SURFACE_WIND_MIN EQU 5 ; knots
DAYLIGHT EQU 1
ANGLE_FRACTION_BITS EQU 16
HALF_METER EQU 8000h
RUNWAY_NUMBER_MASK EQU 3fh
RUNWAY_SIDE_SHIFT EQU 6
WIND_LOOKAHEAD EQU 6 ; 6/2 meters per projected knot, about six seconds
SECTOR_SHIFT EQU 13
SECTOR_BIAS EQU BAM_HALF + 1000h ; reverse the reference and round to 45 degrees
FULL_TRAVEL EQU 3fffh
HALF_FLAPS EQU 1fffh
FIRST_FLAPS EQU 0fffh
SPEED_SCALE EQU 128 ; indicated airspeed units per knot
FULL_LIMIT EQU 100 * SPEED_SCALE
HALF_LIMIT EQU 120 * SPEED_SCALE
FIRST_LIMIT EQU 140 * SPEED_SCALE

; Coordinates are in meters. The longitudinal limits run from high to low.
; Between the ends only the lateral and vertical limits are used.
RULE_END EQU 0
FROM_FIRST EQU 1
FROM_SECOND EQU 2
BETWEEN_ENDS EQU 3
LandingRule STRUCT 1
    kind DD ?
    minAcross DD ?
    minHeight DD ?
    maxAlong DD ?
    maxAcross DD ?
    maxHeight DD ?
    minAlong DD ?
    sectors DB 8 DUP (?)
LandingRule ENDS

Maneuver STRUCT 1
    startProc DD ?
    updateProc DD ?
    threshold DD ?
    messageId DD ?
Maneuver ENDS

BeamGoal STRUCT 1
    origin DD ?
    across DD ?
    height DD ?
    along DD ?
    incline DW ?
    courseOffset DW ?
BeamGoal ENDS

; The scenery record contains two 9-byte positions, followed by the
; runway class, the airport name and a packed number/side for each end.
Position24 STRUCT 1
    latLow DB ?
    latHigh DW ?
    lonLow DB ?
    lonHigh DW ?
    altLow DB ?
    altHigh DW ?
Position24 ENDS

RunwayRecord STRUCT 1
    recordType DB ?
    recordSize DB ?
    firstEnd Position24 <>
    secondEnd Position24 <>
    runwayClass DW ?
    airportName DB AIRPORT_NAME_SIZE DUP (?)
    firstNumber DB ?
    secondNumber DB ?
RunwayRecord ENDS

; Word arguments occupy a full stack slot in the simulator ABI.
PUSH_WORD MACRO value
    sub esp, 2
    push value
ENDM

ROTATE_POINT MACRO x, y, outX, outY
    ALIGN_STACK
    PUSH_ARGUMENTS ADDR outX, ADDR outY
    PUSH_WORD runwayCos
    PUSH_WORD runwaySin
    PUSH_ARGUMENTS x, y
    CALL_LINK utilities, UtilityLinkage, rotatePoint
    RESTORE_STACK
ENDM

; EDI addresses GLOBAL throughout the state machine.
; EBX is the byte offset of the current maneuver.
CHECK_LIMIT MACRO compareProc, branch
    call compareProc
    branch Reselect
ENDM

; Project the wind onto the commanded direction. The Q15 cosine and
; the six-unit lookahead are scaled together by 2^16.
WIND_LIMIT MACRO factor
    mov cx, [edi].GLOBAL.ambient_wind_dir
    sub cx, [edi].GLOBAL.landme_vars.beam_direction
    ALIGN_STACK
    PUSH_ARGUMENTS 0, ADDR projection
    PUSH_WORD cx
    CALL_LINK utilities, UtilityLinkage, sinCos
    RESTORE_STACK

    mov ax, projection
    imul [edi].GLOBAL.ambient_wind_vel
    shl edx, 16
    mov dx, ax
    mov eax, factor
    imul edx
    shrd eax, edx, 16
    add eax, maneuvers[ebx].threshold
ENDM

; Average the two unsigned 48-bit bit patterns, including the carry.
MIDPOINT MACRO coordinate
    mov ax, firstEnd.coordinate.fraction
    mov edx, firstEnd.coordinate.whole
    add ax, secondEnd.coordinate.fraction
    adc edx, secondEnd.coordinate.whole
    rcr edx, 1
    rcr ax, 1
    mov centerPoint.coordinate.fraction, ax
    mov centerPoint.coordinate.whole, edx
ENDM

; Difference in EDX:AX. Preserve the fractional borrow.
SUBTRACT_48 MACRO left, right
    mov ax, left.fraction
    mov edx, left.whole
    sub ax, right.fraction
    sbb edx, right.whole
ENDM

; The return and descent paths use the same height above the field.
PATTERN_HEIGHT MACRO
    LOCAL setHeight
    mov [edi].GLOBAL.landme_vars.beam_target.alt.fraction, 0
    mov eax, centerPoint.alt.whole
    add eax, PATTERN_METERS
    mov [edi].GLOBAL.landme_vars.beam_target.alt.whole, eax

    mov eax, [edi].GLOBAL.planePosition.alt.whole
    mov edx, [edi].GLOBAL.ground_alt
    shr edx, GROUND_FRACTION_BITS
    sub eax, edx
    cmp eax, LOW_CLEARANCE_METERS
    jg setHeight
    add edx, PATTERN_METERS
    mov [edi].GLOBAL.landme_vars.beam_target.alt.whole, edx
setHeight:
    mov [edi].GLOBAL.landme_vars.landme_autopilot_engaged, 1
ENDM

; Bounds are inclusive and signed. Both kinds of box test height first.
CHECK_BOX MACRO reject
    mov eax, heightMeters
    cmp [esi].LandingRule.minHeight, eax
    jg reject
    cmp [esi].LandingRule.maxHeight, eax
    jl reject
    mov eax, acrossMeters
    cmp [esi].LandingRule.minAcross, eax
    jg reject
    cmp [esi].LandingRule.maxAcross, eax
    jl reject
ENDM

; EDI = GLOBAL. Speeds are whole knots. Base and return retain the
; previous gear setting. SIM1 consumes all three commands.
SET_CONFIGURATION MACRO knots, flaps, gear
    mov [edi].GLOBAL.landme_vars.airspeed_set, knots
    mov requestedFlaps, flaps
    IFNB <gear>
        mov [edi].GLOBAL.landme_vars.gear_set, gear
    ENDIF
ENDM
