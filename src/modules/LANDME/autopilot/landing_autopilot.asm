; A single object with packed data, aligned calls and a register ABI.
; EDI points at GLOBAL, ESI selects a record and EBX indexes maneuvers.
; The C description is in reference/landing_autopilot_reference.c.
INCLUDE module\common.inc
INCLUDE autopilot\landing_autopilot.inc

.data

PUBLIC requestedFlaps, firstEnd, halfEast, halfLength
PUBLIC secondEnd, centerPoint, nearestSquare, nearestHigh
PUBLIC acrossMeters, heightMeters, alongMeters, nextRule
PUBLIC runwaySin, runwayCos, maneuverOffset, runwayBearing
PUBLIC runwayClass, activeRules, announcementTick, firstNumber
PUBLIC secondNumber, savedAutoCoord, pendingState, landingState
PUBLIC stateHandlers, runwayLabel, sideLetters, sceneryRecord
PUBLIC ruleNumber, approachRules, endRules, classOneRules
PUBLIC otherRules, maneuvers, FinalTarget, DownwindEntry
PUBLIC DownwindDescent, BaseTarget, EntryTarget, DownwindTurn
PUBLIC Departure, CrosswindTurn, UnusedTarget

; GLOBAL: LANDME 0x20923000
requestedFlaps DD 0 ; handle travel, 0 to 3fffh
; GLOBAL: LANDME 0x20923004
firstEnd LATLONALT <>
; GLOBAL: LANDME 0x2092301c
halfEast DD 0
; GLOBAL: LANDME 0x20923020
halfLength DD 0 ; north component until BeginLanding rotates it
; GLOBAL: LANDME 0x20923024
secondEnd LATLONALT <>
; GLOBAL: LANDME 0x2092303c
centerPoint LATLONALT <>
; GLOBAL: LANDME 0x20923054
nearestSquare DD 0 ; low 32 bits of squared distance in square meters
; GLOBAL: LANDME 0x20923058
nearestHigh DW 0 ; upper 16 bits, also the no-runway sentinel
; GLOBAL: LANDME 0x2092305a
acrossMeters DD 0
; GLOBAL: LANDME 0x2092305e
heightMeters DD 0
; GLOBAL: LANDME 0x20923062
alongMeters DD 0
; GLOBAL: LANDME 0x20923066
nextRule DD 0
; GLOBAL: LANDME 0x2092306a
runwaySin DW 0
; GLOBAL: LANDME 0x2092306c
runwayCos DW 0
; GLOBAL: LANDME 0x2092306e
maneuverOffset DD 0
; GLOBAL: LANDME 0x20923072
runwayBearing DW 0
; GLOBAL: LANDME 0x20923074
runwayClass DW 0 ; signed table selector, exact scenery meaning unknown
; GLOBAL: LANDME 0x20923076
activeRules DD 0
; GLOBAL: LANDME 0x2092307a
announcementTick DD 0
; GLOBAL: LANDME 0x2092307e
firstNumber DB 0
; GLOBAL: LANDME 0x2092307f
secondNumber DB 0
; GLOBAL: LANDME 0x20923080
savedAutoCoord DD 0
; GLOBAL: LANDME 0x20923084
pendingState DD 0
; GLOBAL: LANDME 0x20923088
landingState DD 0
; GLOBAL: LANDME 0x2092308c
stateHandlers DD OFFSET Idle,
    OFFSET BeginLanding,
    OFFSET SelectManeuver,
    OFFSET TrackManeuver,
    OFFSET ReleaseControls,
    OFFSET AnnounceRunway,
    OFFSET ReportLanding
; GLOBAL: LANDME 0x209230a8
runwayLabel DB RUNWAY_LABEL_SIZE DUP (0)
; GLOBAL: LANDME 0x209230cb
sideLetters DB ' LRC'
; GLOBAL: LANDME 0x209230cf
sceneryRecord DD 0
; GLOBAL: LANDME 0x209230d3
ruleNumber DD 0 ; one-based scan index, purpose beyond counting unknown

; First matching box with a nonzero sector wins. Sectors are indexed by
; heading relative to the reverse runway bearing, rounded to the nearest 45 degrees.
;                       across   height   along    across   height   along
;                       minimum  minimum  maximum  maximum  maximum  minimum
; GLOBAL: LANDME 0x209230d7
approachRules LABEL LandingRule
    LandingRule <BETWEEN_ENDS,  -2800,    450,   2800,   2800,  99999,  -2800, <MAN_LOWER, MAN_LOWER, MAN_LOWER, MAN_LOWER, MAN_LOWER, MAN_LOWER, MAN_LOWER, MAN_LOWER>>
    LandingRule <BETWEEN_ENDS,  -1400,      0,      0,   -300,   1000,      0, <MAN_ENTRY, MAN_ENTRY, MAN_ENTRY, MAN_ENTRY, MAN_ENTRY, MAN_ENTRY, MAN_ENTRY, MAN_ENTRY>>
    LandingRule <FROM_SECOND,  -1400,      0,      0,   -300,   1000, -11000, <MAN_ENTRY, MAN_ENTRY, MAN_ENTRY, MAN_ENTRY, MAN_ENTRY, MAN_ENTRY, MAN_ENTRY, MAN_ENTRY>>
    LandingRule <FROM_SECOND,  -9000,      0,      0,  -1400,   1000, -11000, <MAN_ENTRY, MAN_ENTRY, MAN_ENTRY, MAN_ENTRY, MAN_ENTRY, MAN_ENTRY, MAN_ENTRY, MAN_ENTRY>>
    LandingRule <BETWEEN_ENDS,  -9000,      0,      0,  -2000,   1000,      0, <MAN_BASE, MAN_BASE, MAN_BASE, MAN_BASE, MAN_BASE, MAN_BASE, MAN_BASE, MAN_BASE>>
    LandingRule <FROM_FIRST,  -9000,      0,   3000,  -2000,   1000,      0, <MAN_BASE, MAN_BASE, MAN_BASE, MAN_BASE, MAN_BASE, MAN_BASE, MAN_BASE, MAN_BASE>>
    LandingRule <FROM_FIRST,   2000,      0,   5000,   4000,   1000,   3000, <MAN_DOWNWIND, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_DOWNWIND, MAN_DOWNWIND>>
    LandingRule <FROM_FIRST,   4000,      0,   7000,   6000,   1000,   3000, <MAN_DOWNWIND, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_DOWNWIND, MAN_DOWNWIND>>
    LandingRule <FROM_FIRST,   7000,      0,  11000,   9000,   1000,   3000, <MAN_DOWNWIND, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_DOWNWIND, MAN_DOWNWIND>>
    LandingRule <FROM_FIRST,  -4000,      0,   5000,  -2000,   1000,   3000, <MAN_BASE, MAN_BASE, MAN_BASE, MAN_BASE, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_FINAL>>
    LandingRule <FROM_FIRST,  -6000,      0,   7000,  -4000,   1000,   3000, <MAN_BASE, MAN_BASE, MAN_BASE, MAN_BASE, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_FINAL>>
    LandingRule <FROM_FIRST,  -9000,      0,  11000,  -6000,   1000,   3000, <MAN_BASE, MAN_BASE, MAN_BASE, MAN_BASE, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_FINAL>>
    LandingRule <FROM_FIRST,  -9000,      0,  11000,   9000,   1000,   3000, <MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_FINAL>>
    LandingRule <FROM_FIRST,   3000,      0,   3000,   9000,   1000,      0, <MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND>>
    LandingRule <BETWEEN_ENDS,    200,      0,      0,   9000,   1000,      0, <MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND>>
    LandingRule <FROM_SECOND,   -300,      0,  -1100,   3000,   1000,  -3000, <MAN_CROSSWIND, MAN_CROSSWIND, MAN_CROSSWIND, MAN_CROSSWIND, MAN_CROSSWIND, MAN_CROSSWIND, MAN_CROSSWIND, MAN_CROSSWIND>>
    LandingRule <FROM_SECOND,   -300,      0,  -3000,   3000,   1000, -11000, <MAN_ENTRY, MAN_ENTRY, MAN_ENTRY, MAN_ENTRY, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND>>
    LandingRule <BETWEEN_ENDS,  -2000,      0,      0,  -1400,   1000,      0, <MAN_ANGLE45, MAN_ANGLE45, MAN_ANGLE45, MAN_BASE, MAN_BASE, MAN_DESCENT, MAN_DESCENT, MAN_ANGLE45>>
    LandingRule <FROM_SECOND,   -300,      0,   -600,   1200,   1000,  -1300, <MAN_CROSSWIND, MAN_CROSSWIND, MAN_CROSSWIND, MAN_CROSSWIND, MAN_CROSSWIND, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND>>
    LandingRule <FROM_SECOND,    200,      0,      0,   1200,   1000,   -600, <MAN_CROSSWIND, MAN_CROSSWIND, MAN_CROSSWIND, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND, MAN_CROSSWIND>>
    LandingRule <FROM_SECOND,   1200,      0,      0,   3000,   1000,  -1300, <MAN_CROSSWIND, MAN_CROSSWIND, MAN_CROSSWIND, MAN_CROSSWIND, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND>>
    LandingRule <FROM_FIRST,   1200,      0,   1400,   3000,   1000,      0, <MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND>>
    LandingRule <FROM_FIRST,    600,      0,   3000,   3000,   1000,   1400, <MAN_DOWNWIND, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND>>
    LandingRule <FROM_SECOND,   -300,      0,     10,   -100,   1000,   -600, <MAN_FLAPS, MAN_FLAPS, MAN_FLAPS, MAN_ENTRY, MAN_ENTRY, MAN_ENTRY, MAN_FLAPS, MAN_FLAPS>>
    LandingRule <FROM_SECOND,   -100,      0,     10,    200,   1000,   -600, <MAN_DEPART, MAN_DEPART, MAN_DEPART, MAN_ENTRY, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DEPART>>
    LandingRule <BETWEEN_ENDS,   -100,      0,      0,    200,   1000,      0, <MAN_DEPART, MAN_DEPART, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DEPART>>
    LandingRule <BETWEEN_ENDS,   -300,      0,      0,   -100,   1000,      0, <MAN_FLAPS, MAN_FLAPS, MAN_FLAPS, MAN_DESCENT, MAN_DESCENT, MAN_DESCENT, MAN_FLAPS, MAN_FLAPS>>
    LandingRule <FROM_FIRST,   -700,      0,   3000,    600,   1000,   1400, <MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_FINAL>>
    LandingRule <FROM_FIRST,  -2000,      0,   3000,   -700,   1000,   1200, <MAN_BASE, MAN_BASE, MAN_BASE, MAN_BASE, MAN_BASE, MAN_BASE, MAN_BASE, MAN_BASE>>
    LandingRule <FROM_FIRST,  -2000,      0,   3000,  -1000,   1000,   1200, <MAN_BASE, MAN_BASE, MAN_BASE, MAN_BASE, MAN_BASE, MAN_BASE, MAN_BASE, MAN_BASE>>
    LandingRule <FROM_FIRST,  -1000,      0,   1200,   -700,   1000,    500, <MAN_BASE, MAN_BASE, MAN_BASE, MAN_BASE, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_FINAL>>
    LandingRule <FROM_FIRST,  -2000,      0,    500,  -1400,   1000,      0, <MAN_DESCENT, MAN_DESCENT, MAN_DESCENT, MAN_DESCENT, MAN_DESCENT, MAN_DESCENT, MAN_DESCENT, MAN_DESCENT>>
    LandingRule <FROM_FIRST,  -1400,      0,    500,   -700,   1000,      0, <MAN_FLAPS, MAN_DESCENT, MAN_DESCENT, MAN_DESCENT, MAN_DESCENT, MAN_DESCENT, MAN_DESCENT, MAN_FLAPS>>
    LandingRule <FROM_FIRST,   -700,      0,    500,   -200,   1000,      0, <MAN_FLAPS, MAN_SKIP, MAN_SKIP, MAN_SKIP, MAN_SKIP, MAN_SKIP, MAN_SKIP, MAN_FLAPS>>
    LandingRule <FROM_FIRST,   -200,      0,    200,    200,   1000,      0, <MAN_SKIP, MAN_SKIP, MAN_SKIP, MAN_SKIP, MAN_SKIP, MAN_SKIP, MAN_SKIP, MAN_SKIP>>
    LandingRule <FROM_FIRST,    200,      0,    500,   1200,   1000,      0, <MAN_DOWNWIND, MAN_DOWNWIND, MAN_SKIP, MAN_SKIP, MAN_SKIP, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND>>
    LandingRule <FROM_FIRST,    600,      0,   1400,   1200,   1000,    500, <MAN_DOWNWIND, MAN_DOWNWIND, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_DOWNWIND, MAN_DOWNWIND>>
    LandingRule <FROM_FIRST,    200,      0,   1400,    600,   1000,    500, <MAN_DOWNWIND, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_DOWNWIND, MAN_DOWNWIND, MAN_DOWNWIND>>
    LandingRule <FROM_FIRST,   -200,      0,   1400,    200,   1000,    200, <MAN_FINAL, MAN_FINAL, MAN_FINAL, MAN_SKIP, MAN_SKIP, MAN_SKIP, MAN_FINAL, MAN_FINAL>>
    LandingRule <FROM_FIRST,   -700,      0,   1400,   -200,   1000,    500, <MAN_FINAL, MAN_SKIP, MAN_SKIP, MAN_SKIP, MAN_SKIP, MAN_FINAL, MAN_FINAL, MAN_FINAL>>
; GLOBAL: LANDME 0x20923677
endRules DD RULE_END
; The alternate runway classes immediately fall through to ReturnToField.
; GLOBAL: LANDME 0x2092367b
classOneRules DD RULE_END
; GLOBAL: LANDME 0x2092367f
otherRules DD RULE_END

; GLOBAL: LANDME 0x20923683
maneuvers LABEL Maneuver
    Maneuver <OFFSET KeepCourse, OFFSET KeepCourse, 0, MSG_CONTINUE>
    Maneuver <OFFSET StartFinalTurn, OFFSET UntilAlongPlusBelow, 0, MSG_FINAL_TURN>
    Maneuver <OFFSET StartEnterDownwind, OFFSET UntilAlongMinusAbove, 0, MSG_ENTER_DOWNWIND>
    Maneuver <OFFSET StartDescendDownwind, OFFSET UntilAlongMinusAbove, 1300, MSG_DESCEND_DOWNWIND>
    Maneuver <OFFSET StartTurnBase, OFFSET UntilAcrossAbove, -650, MSG_TURN_BASE>
    Maneuver <OFFSET StartReturnToField, OFFSET KeepCourse, 0, MSG_RETURN_TO_FIELD>
    Maneuver <OFFSET StartEnterAt45, OFFSET UntilAcrossAbove, -1700, MSG_ENTER_AT_45>
    Maneuver <OFFSET StartTurnDownwind, OFFSET UntilAcrossBelow, -1400, MSG_TURN_DOWNWIND>
    Maneuver <OFFSET StartDepart, OFFSET UntilAlongPlusBelow, -700, MSG_DEPART>
    Maneuver <OFFSET StartTurnCrosswind, OFFSET UntilAcrossBelow, -1400, MSG_TURN_CROSSWIND>
    Maneuver <OFFSET StartDepartWithFlaps, OFFSET UntilAlongPlusBelow, -2000, MSG_DEPART>
    Maneuver <OFFSET StartDescendToPattern, OFFSET UntilBelowAltitude, 460, MSG_DESCEND_TO_PATTERN>

; Origin, lateral offset, height above midpoint, longitudinal offset,
; beam incline and course offset. Angles are signed 16-bit binary turns.
; GLOBAL: LANDME 0x20923743
FinalTarget BeamGoal <FROM_FIRST, 0, -60, -928, -673, 0>
; GLOBAL: LANDME 0x20923757
DownwindEntry BeamGoal <FROM_FIRST, -1500, 305, 2400, 0, -32768>
; GLOBAL: LANDME 0x2092376b
DownwindDescent BeamGoal <FROM_FIRST, -1500, 0, 4716, -673, -32768>
; GLOBAL: LANDME 0x2092377f
BaseTarget BeamGoal <FROM_FIRST, 1716, 0, 1500, -673, -16384>
; GLOBAL: LANDME 0x20923793
EntryTarget BeamGoal <BETWEEN_ENDS, -1000, 305, 0, 0, -24576>
; GLOBAL: LANDME 0x209237a7
DownwindTurn BeamGoal <BETWEEN_ENDS, -2000, 305, -300, 0, 16384>
; GLOBAL: LANDME 0x209237bb
Departure BeamGoal <FROM_FIRST, 0, 420, -4000, 1092, 0>
; GLOBAL: LANDME 0x209237cf
CrosswindTurn BeamGoal <FROM_SECOND, -2000, 450, -700, 1092, 16384>
; No maneuver refers to the last goal.
; GLOBAL: LANDME 0x209237e3
UnusedTarget BeamGoal <FROM_SECOND, -200, 232, -2200, 1092, 0>

.code

; FUNCTION: LANDME 0x20921020
ModuleInit PROC USES ebx esi edi
    CALL_MODULE events, EventLinkage, addHandler, CHAIN_1_HZ, OFFSET LandingTick
    ret
ModuleInit ENDP

; FUNCTION: LANDME 0x20921050
ModuleDeinit PROC USES ebx esi edi
    CALL_MODULE events, EventLinkage, removeHandler, CHAIN_1_HZ, OFFSET LandingTick
    ret
ModuleDeinit ENDP

; MAIN requests a landing. The chain handler does the work on the next tick.
; FUNCTION: LANDME 0x20921080
Update PROC USES ebx esi edi
    mov edi, ImportTable.global.link
    cmp landingState, STATE_IDLE
    jne done
    cmp [edi].GLOBAL.land_me, 0
    je done
    or [edi].GLOBAL.sysmode_bitmap, LANDME_MODE
    mov landingState, STATE_BEGIN
done:
    ret
Update ENDP

; Cancellation takes precedence over touchdown. Even an idle tick sets flaps.
; FUNCTION: LANDME 0x209210af
LandingTick PROC USES ebx esi edi, eventValue:DWORD, eventData:DWORD
    ; Retail reads both callback arguments and discards them.
    mov eax, eventValue
    mov eax, eventData
    mov edi, ImportTable.global.link
    cmp landingState, STATE_IDLE
    je setFlaps
    cmp landingState, STATE_RELEASE
    je dispatch
    cmp [edi].GLOBAL.land_me, 0
    jne checkTouchdown
    mov landingState, STATE_RELEASE
    jmp dispatch
checkTouchdown:
    cmp [edi].GLOBAL.landme_vars.landing_complete, 0
    je dispatch
    mov landingState, STATE_LANDED
    mov [edi].GLOBAL.landme_vars.landing_complete, 0

dispatch:
    mov eax, landingState
    ; Retail checks both ends of the unsigned state range.
    cmp eax, STATE_IDLE
    jb setFlaps
    cmp eax, STATE_LANDED
    ja setFlaps
    call stateHandlers[eax*4]
    jmp setFlaps ; the dispatch path joins the idle and invalid-state exits
setFlaps:
    call SetFlaps
    ret
LandingTick ENDP

; FUNCTION: LANDME 0x20921129
Idle PROC
    ret
Idle ENDP

; EDI = GLOBAL. Find the runway and measure its half length along the axis.
; FUNCTION: LANDME 0x2092112a
BeginLanding PROC
    LOCAL crossOffset:DWORD, lengthAlong:DWORD
    call FindRunway
    call MeasureRunway
    ROTATE_POINT halfEast, halfLength, crossOffset, lengthAlong
    mov eax, lengthAlong
    mov halfLength, eax

    mov maneuverOffset, -1
    mov ax, runwayClass
    mov ebx, OFFSET approachRules
    cmp ax, 1
    jl selected
    mov ebx, OFFSET classOneRules
    je selected
    mov ebx, OFFSET otherRules
selected:
    mov activeRules, ebx

    ; Clear conflicting autopilot modes and neutralize the pilot controls.
    mov [edi].GLOBAL.autop_master, 0
    mov [edi].GLOBAL.altit_lock, 0
    mov [edi].GLOBAL.apr_hold, 0
    mov [edi].GLOBAL.att_hold, 0
    mov [edi].GLOBAL.bc_hold, 0
    mov [edi].GLOBAL.gs_hold, 0
    mov [edi].GLOBAL.heading_lock, 0
    mov [edi].GLOBAL.nav1_lock, 0
    mov [edi].GLOBAL.wing_leveler, 0
    mov [edi].GLOBAL.yaw_damper, 0
    mov [edi].GLOBAL.airspeed_hold, 0
    mov [edi].GLOBAL.yoke_pos_x, 0
    mov [edi].GLOBAL.yoke_pos_y, 0
    mov [edi].GLOBAL.rudped_pos, 0

    push MSG_INSTRUCTOR
    call ShowMessage
    mov landingState, STATE_ANNOUNCE
    mov announcementTick, 0
    mov eax, [edi].GLOBAL.auto_coord
    mov savedAutoCoord, eax
    mov [edi].GLOBAL.auto_coord, 0
    ret
BeginLanding ENDP

; EDI = GLOBAL. ESI walks the packed rules. EBX passes the selected
; maneuver's byte offset to its start routine.
; FUNCTION: LANDME 0x20921277
SelectManeuver PROC
    call LocateAircraft
    mov eax, activeRules
    mov nextRule, eax
    mov ruleNumber, 0
scan:
    mov esi, nextRule
    inc ruleNumber
    mov eax, [esi].LandingRule.kind
    cmp eax, RULE_END
    je fallback
    cmp eax, FROM_FIRST
    je relativeToFirst
    cmp eax, FROM_SECOND
    je relativeToSecond
    cmp eax, BETWEEN_ENDS
    je betweenEnds
    ret

fallback:
    mov al, MAN_RETURN
    jmp startManeuver
relativeToFirst:
    mov ecx, alongMeters
    sub ecx, halfLength
    jmp checkBox
relativeToSecond:
    mov ecx, alongMeters
    add ecx, halfLength
checkBox:
    add nextRule, SIZEOF LandingRule
    CHECK_BOX scan
    cmp [esi].LandingRule.minAlong, ecx
    jg scan
    cmp [esi].LandingRule.maxAlong, ecx
    jl scan
    jmp chooseSector

betweenEnds:
    add nextRule, SIZEOF LandingRule
    CHECK_BOX scan
    mov ecx, alongMeters
    mov eax, halfLength
    cmp ecx, eax
    jg scan
    neg eax
    cmp ecx, eax
    jl scan

chooseSector:
    mov eax, [edi].GLOBAL.heading
    shr eax, ANGLE_FRACTION_BITS
    sub ax, runwayBearing
    add ax, SECTOR_BIAS
    movzx eax, ax
    shr eax, SECTOR_SHIFT
    mov al, [esi+eax*1].LandingRule.sectors
    or al, al
    je scan

startManeuver:
    movzx ebx, al
    imul ebx, ebx, SIZEOF Maneuver
    cmp ebx, maneuverOffset
    je startCurrent
    mov maneuverOffset, ebx
    push maneuvers[ebx].messageId
    call ShowMessage
startCurrent:
    call maneuvers[ebx].startProc
    ret
SelectManeuver ENDP

; EDI = GLOBAL. Update the coordinates before checking the exit condition.
; FUNCTION: LANDME 0x209213a3
TrackManeuver PROC
    call LocateAircraft
    mov ebx, maneuverOffset
    call maneuvers[ebx].updateProc
    ret
TrackManeuver ENDP

; EDI = GLOBAL. Return control on cancellation or after the landing message.
; FUNCTION: LANDME 0x209213b5
ReleaseControls PROC
    push MSG_STUDENT
    call ShowMessage
    mov landingState, STATE_IDLE
    mov [edi].GLOBAL.land_me, 0
    and [edi].GLOBAL.sysmode_bitmap, NOT LANDME_MODE
    mov [edi].GLOBAL.landme_vars.landme_autopilot_engaged, 0
    mov eax, savedAutoCoord
    mov [edi].GLOBAL.auto_coord, eax
    ret
ReleaseControls ENDP

; Announce on the second tick. Apply the decision on the fifth.
; FUNCTION: LANDME 0x209213ef
AnnounceRunway PROC
    mov eax, announcementTick
    inc announcementTick
    cmp eax, 1
    je announce
    cmp eax, 4
    je resume
    ret
announce:
    cmp nearestHigh, NO_RUNWAY
    je missing
    CALL_MODULE messages, MessageLinkage, showMessage, OFFSET runwayLabel, MESSAGE_CLASS, MESSAGE_TICKS, 0
    mov pendingState, STATE_SELECT
    ret
missing:
    push MSG_NO_AIRPORT
    call ShowMessage
    mov pendingState, STATE_RELEASE
    ret
resume:
    mov eax, pendingState
    mov landingState, eax
    ret
AnnounceRunway ENDP

; FUNCTION: LANDME 0x20921467
ReportLanding PROC
    push MSG_LANDED
    call ShowMessage
    mov landingState, STATE_RELEASE
    ret
ReportLanding ENDP

; Empty start/update slot, also the update for ReturnToField.
; FUNCTION: LANDME 0x2092147c
KeepCourse PROC
    ret
KeepCourse ENDP

; EDI = GLOBAL. Set the final beam and request landing lights if needed.
; FUNCTION: LANDME 0x2092147d
StartFinalTurn PROC
    mov esi, OFFSET FinalTarget
    call SetGoalBeam
    SET_CONFIGURATION 65, FULL_TRAVEL, FULL_TRAVEL

    test [edi].GLOBAL.time_of_day_master, DAYLIGHT
    jne done
    cmp [edi].GLOBAL.landing_lights, 0
    jne done
    CALL_API application_event, LIGHTS_EVENT, 0
done:
    ret
StartFinalTurn ENDP

; EDI = GLOBAL. Enter the right downwind leg.
; FUNCTION: LANDME 0x209214e1
StartEnterDownwind PROC
    mov esi, OFFSET DownwindEntry
    call SetGoalBeam
    SET_CONFIGURATION 75, FIRST_FLAPS, FULL_TRAVEL
    ret
StartEnterDownwind ENDP

; EDI = GLOBAL. Descend on downwind.
; FUNCTION: LANDME 0x20921508
StartDescendDownwind PROC
    mov esi, OFFSET DownwindDescent
    call SetGoalBeam
    SET_CONFIGURATION 75, HALF_FLAPS, FULL_TRAVEL
    ret
StartDescendDownwind ENDP

; EDI = GLOBAL. Turn onto base, retaining the gear command.
; FUNCTION: LANDME 0x2092152f
StartTurnBase PROC
    mov esi, OFFSET BaseTarget
    call SetGoalBeam
    SET_CONFIGURATION 70, HALF_FLAPS
    ret
StartTurnBase ENDP

; EDI = GLOBAL. Head for the field, retaining the gear command.
; FUNCTION: LANDME 0x2092154d
StartReturnToField PROC
    ; Retail passes the midpoint in ESI even though the callee uses the global.
    mov esi, OFFSET centerPoint
    call SetReturnBeam
    SET_CONFIGURATION 120, 0
    ret
StartReturnToField ENDP

; EDI = GLOBAL. Join the pattern diagonally.
; FUNCTION: LANDME 0x2092156b
StartEnterAt45 PROC
    mov esi, OFFSET EntryTarget
    call SetGoalBeam
    SET_CONFIGURATION 80, FIRST_FLAPS, FULL_TRAVEL
    ret
StartEnterAt45 ENDP

; EDI = GLOBAL. Turn onto downwind.
; FUNCTION: LANDME 0x20921592
StartTurnDownwind PROC
    mov esi, OFFSET DownwindTurn
    call SetGoalBeam
    SET_CONFIGURATION 90, FIRST_FLAPS, FULL_TRAVEL
    ret
StartTurnDownwind ENDP

; EDI = GLOBAL. Fly the departure leg.
; FUNCTION: LANDME 0x209215b9
StartDepart PROC
    mov esi, OFFSET Departure
    call SetGoalBeam
    SET_CONFIGURATION 80, 0, 0
    ret
StartDepart ENDP

; EDI = GLOBAL. Turn onto crosswind.
; FUNCTION: LANDME 0x209215e0
StartTurnCrosswind PROC
    mov esi, OFFSET CrosswindTurn
    call SetGoalBeam
    SET_CONFIGURATION 80, 0, 0
    ret
StartTurnCrosswind ENDP

; EDI = GLOBAL. Use the departure beam with partial flaps.
; FUNCTION: LANDME 0x20921607
StartDepartWithFlaps PROC
    mov esi, OFFSET Departure
    call SetGoalBeam
    SET_CONFIGURATION 80, FIRST_FLAPS, 0
    ret
StartDepartWithFlaps ENDP

; EDI = GLOBAL. Set a perpendicular beam for descent to pattern height.
; FUNCTION: LANDME 0x2092162e
StartDescendToPattern PROC
    call SetDescentBeam
    SET_CONFIGURATION 120, 0, 0
    ret
StartDescendToPattern ENDP

; EDI = GLOBAL, EBX = maneuver offset. No table entry uses this test.
; FUNCTION: LANDME 0x20921650
UntilAlongMinusBelow PROC
    CHECK_LIMIT CompareAlongMinus, jl
    ret
UntilAlongMinusBelow ENDP

; EDI = GLOBAL, EBX = maneuver offset.
; FUNCTION: LANDME 0x20921658
UntilAcrossBelow PROC
    CHECK_LIMIT CompareAcross, jl
    ret
UntilAcrossBelow ENDP

; EDI = GLOBAL, EBX = maneuver offset.
; FUNCTION: LANDME 0x20921660
UntilAlongMinusAbove PROC
    CHECK_LIMIT CompareAlongMinus, jg
    ret
UntilAlongMinusAbove ENDP

; EDI = GLOBAL, EBX = maneuver offset.
; FUNCTION: LANDME 0x20921668
UntilAcrossAbove PROC
    CHECK_LIMIT CompareAcross, jg
    ret
UntilAcrossAbove ENDP

; EDI = GLOBAL, EBX = maneuver offset.
; FUNCTION: LANDME 0x20921670
UntilAlongPlusBelow PROC
    CHECK_LIMIT CompareAlongPlus, jl
    ret
UntilAlongPlusBelow ENDP

; EDI = GLOBAL, EBX = maneuver offset. No table entry uses this test.
; FUNCTION: LANDME 0x20921678
UntilAlongPlusAbove PROC
    CHECK_LIMIT CompareAlongPlus, jg
    ret
UntilAlongPlusAbove ENDP

; EDI = GLOBAL, EBX = maneuver offset. Compare absolute altitude in meters.
; FUNCTION: LANDME 0x20921680
UntilBelowAltitude PROC
    mov eax, [edi].GLOBAL.planePosition.alt.whole
    cmp eax, maneuvers[ebx].threshold
    jl Reselect
    ret
UntilBelowAltitude ENDP

; Shared exit for all seven tests. Reselect on the next tick.
Reselect:
    mov landingState, STATE_SELECT
    ret

; EDI = GLOBAL, EBX = maneuver offset. Return signed comparison in flags.
; FUNCTION: LANDME 0x2092169a
CompareAlongMinus PROC
    LOCAL projection:WORD
    WIND_LIMIT WIND_LOOKAHEAD
    mov ecx, alongMeters
    sub ecx, halfLength
    cmp ecx, eax
    ret
CompareAlongMinus ENDP

; EDI = GLOBAL, EBX = maneuver offset. Return signed comparison in flags.
; FUNCTION: LANDME 0x2092170d
CompareAcross PROC
    LOCAL projection:WORD
    WIND_LIMIT -WIND_LOOKAHEAD
    mov ecx, acrossMeters
    cmp ecx, eax
    ret
CompareAcross ENDP

; EDI = GLOBAL, EBX = maneuver offset. Return signed comparison in flags.
; FUNCTION: LANDME 0x2092177a
CompareAlongPlus PROC
    LOCAL projection:WORD
    WIND_LIMIT WIND_LOOKAHEAD
    mov ecx, alongMeters
    add ecx, halfLength
    cmp ecx, eax
    ret
CompareAlongPlus ENDP

; EDI = GLOBAL, ESI = BeamGoal. Convert the runway offsets back into
; world coordinates. The two end-relative origins shift the along component.
; FUNCTION: LANDME 0x209217ed
SetGoalBeam PROC USES edi
    LOCAL east:DWORD, north:DWORD, longitude:FIXED48
    mov ax, [esi].BeamGoal.incline
    mov [edi].GLOBAL.landme_vars.beam_incline, ax
    mov ax, runwayBearing
    add ax, [esi].BeamGoal.courseOffset
    mov [edi].GLOBAL.landme_vars.beam_direction, ax

    mov ecx, [esi].BeamGoal.along
    cmp [esi].BeamGoal.origin, FROM_FIRST
    je fromFirst
    cmp [esi].BeamGoal.origin, FROM_SECOND
    je fromSecond
    jg rotate
fromFirst:
    add ecx, halfLength
    jmp rotate
fromSecond:
    sub ecx, halfLength
rotate:
    neg runwaySin
    ROTATE_POINT [esi].BeamGoal.across, ecx, east, north
    neg runwaySin

    mov [edi].GLOBAL.landme_vars.beam_target.lat.fraction, 0
    mov eax, centerPoint.lat.whole
    add eax, north
    mov [edi].GLOBAL.landme_vars.beam_target.lat.whole, eax

    shl east, 16
    CALL_MODULE utilities, UtilityLinkage, shortMetersToLongitude, ADDR east, OFFSET centerPoint, ADDR longitude
    mov [edi].GLOBAL.landme_vars.beam_target.lon.fraction, 0
    mov eax, centerPoint.lon.whole
    add eax, longitude.whole
    mov [edi].GLOBAL.landme_vars.beam_target.lon.whole, eax

    ; Round the midpoint altitude before adding the goal height.
    mov [edi].GLOBAL.landme_vars.beam_target.alt.fraction, 0
    mov ax, centerPoint.alt.fraction
    add ax, HALF_METER
    mov eax, centerPoint.alt.whole
    adc eax, [esi].BeamGoal.height
    mov [edi].GLOBAL.landme_vars.beam_target.alt.whole, eax
    mov [edi].GLOBAL.landme_vars.landme_autopilot_engaged, 1
    mov landingState, STATE_TRACK
    ret
SetGoalBeam ENDP

; EDI = GLOBAL. MAIN computes the bearing from field to aircraft.
; The return beam leaves the selector active.
; FUNCTION: LANDME 0x20921916
SetReturnBeam PROC
    LOCAL distance:DWORD
    CALL_MODULE main, MainLinkage, computeBearing, OFFSET centerPoint, ADDR [edi].GLOBAL.planePosition, ADDR [edi].GLOBAL.landme_vars.beam_direction, ADDR distance
    mov [edi].GLOBAL.landme_vars.beam_incline, 0
    mov [edi].GLOBAL.landme_vars.beam_target.lat.fraction, 0
    mov eax, centerPoint.lat.whole
    mov [edi].GLOBAL.landme_vars.beam_target.lat.whole, eax
    mov [edi].GLOBAL.landme_vars.beam_target.lon.fraction, 0
    mov eax, centerPoint.lon.whole
    mov [edi].GLOBAL.landme_vars.beam_target.lon.whole, eax
    PATTERN_HEIGHT
    ret
SetReturnBeam ENDP

; EDI = GLOBAL. Only the direction and altitude change on this path.
; FUNCTION: LANDME 0x209219ca
SetDescentBeam PROC
    mov eax, [edi].GLOBAL.heading
    shr eax, ANGLE_FRACTION_BITS
    add ax, BAM_QUARTER
    mov [edi].GLOBAL.landme_vars.beam_direction, ax
    PATTERN_HEIGHT
    ret
SetDescentBeam ENDP

; Preserve EAX across the resource lookup and the message queue call.
; FUNCTION: LANDME 0x20921a21
ShowMessage PROC USES eax, stringId:DWORD
    LOCAL buffer[TEXT_CAPACITY]:BYTE
    CALL_API resource_string_get, stringId, ADDR buffer, TEXT_CAPACITY
    CALL_MODULE messages, MessageLinkage, showMessage, ADDR buffer, MESSAGE_CLASS, MESSAGE_TICKS, 0
    ret
ShowMessage ENDP

; EDI = GLOBAL. Subtract the midpoint, convert longitude to meters at
; aircraft latitude and rotate east/north into runway coordinates.
; FUNCTION: LANDME 0x20921a93
LocateAircraft PROC
    LOCAL east:DWORD, north:DWORD, longitude:FIXED48, meters:FIXED48
    SUBTRACT_48 [edi].GLOBAL.planePosition.lat, centerPoint.lat
    mov alongMeters, edx
    SUBTRACT_48 [edi].GLOBAL.planePosition.alt, centerPoint.alt
    mov heightMeters, edx
    SUBTRACT_48 [edi].GLOBAL.planePosition.lon, centerPoint.lon
    mov longitude.fraction, ax
    mov longitude.whole, edx
    CALL_MODULE utilities, UtilityLinkage, longitudeToMeters, ADDR longitude, ADDR [edi].GLOBAL.planePosition, ADDR meters
    mov eax, meters.whole
    mov acrossMeters, eax

    ROTATE_POINT acrossMeters, alongMeters, east, north
    mov eax, east
    mov acrossMeters, eax
    mov eax, north
    mov alongMeters, eax
    ret
LocateAircraft ENDP

; EDI = GLOBAL. Search type 7 records by squared distance to the first
; endpoint. Only the upper word is reset. A candidate must beat the
; previous 48-bit distance and the high word doubles as the failure flag.
; FUNCTION: LANDME 0x20921b8f
FindRunway PROC USES eax ebx ecx esi
    LOCAL recordSize:DWORD, longitude:FIXED48, meters:FIXED48
    CALL_MODULE facilities, FacilityLinkage, setSearchBounds, ADDR [edi].GLOBAL.planePosition, SEARCH_RADIUS_METERS, ADDR [edi].GLOBAL.far_scan_bound
    mov nearestHigh, NO_RUNWAY
    mov bx, 0
scan:
    ALIGN_STACK
    PUSH_ARGUMENTS OFFSET sceneryRecord, ADDR recordSize
    PUSH_WORD bx
    CALL_LINK facilities, FacilityLinkage, nextSceneryRecord
    RESTORE_STACK
    or eax, eax
    je finishSearch
    mov esi, sceneryRecord
    cmp [esi].RunwayRecord.recordType, RUNWAY_RECORD
    jne advance

    ; Expand the packed longitude to a 32-bit turn before subtracting.
    mov cx, [esi].RunwayRecord.firstEnd.lonHigh
    shl ecx, 8
    mov cl, [esi].RunwayRecord.firstEnd.lonLow
    shl ecx, 8
    sub ecx, [edi].GLOBAL.planePosition.lon.whole
    mov longitude.fraction, 0
    mov longitude.whole, ecx
    CALL_MODULE utilities, UtilityLinkage, longitudeToMeters, ADDR longitude, ADDR [edi].GLOBAL.planePosition, ADDR meters
    mov eax, meters.whole
    imul eax
    mov ebx, eax
    mov cx, dx

    ; Latitude is a signed 24-bit count of two-meter units.
    movsx eax, [esi].RunwayRecord.firstEnd.latHigh
    shl eax, 8
    mov al, [esi].RunwayRecord.firstEnd.latLow
    shl eax, 1
    sub eax, [edi].GLOBAL.planePosition.lat.whole
    imul eax
    add ebx, eax
    adc cx, dx
    sub ebx, nearestSquare
    sbb cx, nearestHigh
    jae advance

    ; FE supplies a size, but retail assumes every type 7 record is complete.
    ; Recover the new minimum from the difference, including the carry.
    add nearestSquare, ebx
    adc nearestHigh, cx
    mov ax, [esi].RunwayRecord.runwayClass
    mov runwayClass, ax
    mov al, [esi].RunwayRecord.firstNumber
    mov firstNumber, al
    mov al, [esi].RunwayRecord.secondNumber
    mov secondNumber, al
    lea eax, [esi].RunwayRecord.firstEnd
    mov edx, OFFSET firstEnd
    call DecodeEndpoint
    lea eax, [esi].RunwayRecord.secondEnd
    mov edx, OFFSET secondEnd
    call DecodeEndpoint
    CALL_API memory_set, OFFSET runwayLabel, 0, RUNWAY_LABEL_SIZE
    CALL_API memory_copy, OFFSET runwayLabel, ADDR [esi].RunwayRecord.airportName, AIRPORT_NAME_SIZE
advance:
    mov bx, 1
    jmp scan

finishSearch:
    ; Orient the ends to the surface wind. The caller measures again
    ; after the swap. Retail also runs this block on a failed search.
    call MeasureRunway
    cmp [edi].GLOBAL.surfaceWindSpeed, SURFACE_WIND_MIN
    jl formatNumber
    mov ax, runwayBearing
    add ax, BAM_HALF
    sub ax, [edi].GLOBAL.surfaceWindDirection
    add ax, BAM_QUARTER
    jns formatNumber

    mov ebx, SIZEOF LATLONALT - 1
swapEnds:
    mov al, firstEnd[ebx]
    xchg secondEnd[ebx], al
    mov firstEnd[ebx], al
    dec ebx
    jns swapEnds
    mov al, firstNumber
    xchg secondNumber, al
    mov firstNumber, al

formatNumber:
    ; The low six bits are decimal digits, the upper two select space/L/R/C.
    mov al, firstNumber
    movzx ebx, al
    and al, RUNWAY_NUMBER_MASK
    aam
    add ax, '00'
    shr ebx, RUNWAY_SIDE_SHIFT
    mov dl, sideLetters[ebx]
    ; Index 30 is skipped by the predecrement. A full name can lose its last character.
    mov ebx, AIRPORT_NAME_SIZE - 1
trimName:
    dec ebx
    je done
    cmp runwayLabel[ebx], ' '
    je trimName
    mov runwayLabel[ebx+2], ah
    mov runwayLabel[ebx+3], al
    mov runwayLabel[ebx+4], dl
done:
    ret
FindRunway ENDP

; Compute the midpoint and the east/north vector from it to the first
; end. Return the bearing and its Q15 sine/cosine in module storage.
; FUNCTION: LANDME 0x20921ddf
MeasureRunway PROC
    LOCAL longitude:FIXED48, meters:FIXED48
    MIDPOINT lat
    MIDPOINT lon
    MIDPOINT alt

    SUBTRACT_48 firstEnd.lat, centerPoint.lat
    mov halfLength, edx
    SUBTRACT_48 firstEnd.lon, centerPoint.lon
    mov longitude.fraction, ax
    mov longitude.whole, edx
    CALL_MODULE utilities, UtilityLinkage, longitudeToMeters, ADDR longitude, OFFSET firstEnd, ADDR meters
    mov eax, meters.whole
    mov halfEast, eax

    CALL_MODULE utilities, UtilityLinkage, vectorAngle, halfEast, halfLength
    mov runwayBearing, ax
    ALIGN_STACK
    PUSH_ARGUMENTS OFFSET runwaySin, OFFSET runwayCos
    PUSH_WORD runwayBearing
    CALL_LINK utilities, UtilityLinkage, sinCos
    RESTORE_STACK
    ret
MeasureRunway ENDP

; EAX = packed position, EDX = destination. UTIL expands the position,
; then LANDME replaces altitude with the signed 24-bit value in Q16.
; FUNCTION: LANDME 0x20921f45
DecodeEndpoint PROC
    push eax
    push edx
    CALL_MODULE utilities, UtilityLinkage, convertPosition24, eax, edx

    ; Restore the pointers before using the packed altitude.
    pop edx
    pop eax
    mov cx, [eax].Position24.altHigh
    shl ecx, 8
    mov cl, [eax].Position24.altLow
    shl ecx, 8
    mov [edx].LATLONALT.alt.fraction, cx
    sar ecx, 16
    mov [edx].LATLONALT.alt.whole, ecx
    ret
DecodeEndpoint ENDP

; EDI = GLOBAL. Indicated airspeed has seven fractional bits.
; Select the greatest permitted extension at or below the requested one.
; FUNCTION: LANDME 0x20921f85
SetFlaps PROC
    cmp requestedFlaps, FULL_TRAVEL
    jb checkHalf
    cmp [edi].GLOBAL.airspeed_indicated, FULL_LIMIT
    ja limitHalf
    mov [edi].GLOBAL.landme_vars.flaps_set, FULL_TRAVEL
    jmp done
checkHalf:
    cmp requestedFlaps, HALF_FLAPS
    jb checkFirst
limitHalf:
    cmp [edi].GLOBAL.airspeed_indicated, HALF_LIMIT
    ja limitFirst
    mov [edi].GLOBAL.landme_vars.flaps_set, HALF_FLAPS
    jmp done
checkFirst:
    cmp requestedFlaps, FIRST_FLAPS
    jb retract
limitFirst:
    cmp [edi].GLOBAL.airspeed_indicated, FIRST_LIMIT
    ja retract
    mov [edi].GLOBAL.landme_vars.flaps_set, FIRST_FLAPS
    jmp done
retract:
    mov [edi].GLOBAL.landme_vars.flaps_set, 0
done:
    ret
SetFlaps ENDP

END
