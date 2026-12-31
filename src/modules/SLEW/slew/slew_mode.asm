; Slew mode. One MASM object with the update loop, the height above ground
; calculation and the nonlinear response of an input increment. EDI holds
; GLOBAL. See reference/slew_mode_reference.c for the C description.
INCLUDE module\common.inc
INCLUDE slew\slew_mode.inc

.data

PUBLIC max_altitude, latitude_rate, longitude_rate, vertical_rate
PUBLIC side_increment, forward_increment, height_above_ground, ground_clearance
PUBLIC ground_elevation, ground_fixed, speed_squared, map_mode, height_threshold
PUBLIC fixed_scale, unused_scale

; Maximum altitude in 32.16 meters, 100000 feet.
; GLOBAL: SLEW 0x20a73000
max_altitude FIXED48 <0, 0, 30480>
; Rotated horizontal and vertical increments. latitude_rate is subtracted from
; the latitude and longitude_rate is converted to longitude meters.
; GLOBAL: SLEW 0x20a73008
latitude_rate DD 0
; GLOBAL: SLEW 0x20a7300c
longitude_rate DD 0
; GLOBAL: SLEW 0x20a73010
vertical_rate DD 0
; Responses of the high bytes of slew_sideways and slew_ahead.
; GLOBAL: SLEW 0x20a73014
side_increment DW 0
; GLOBAL: SLEW 0x20a73016
forward_increment DW 0
; Height of the aircraft above the ground and of the ground plus clearance,
; in meters.
; GLOBAL: SLEW 0x20a73018
height_above_ground REAL8 0.0
; GLOBAL: SLEW 0x20a73020
ground_clearance REAL8 0.0
; Ground elevation in meters returned by G3D queryGround.
; GLOBAL: SLEW 0x20a73028
ground_elevation REAL8 0.0
; Ground elevation in 32.16 meters.
; GLOBAL: SLEW 0x20a73030
ground_fixed FIXED48 <>
; Sum of the squares of the three rates.
; GLOBAL: SLEW 0x20a73038
speed_squared FIXED64 <>
; Nonzero when the active view is the map at a zoom of at least 700h.
; GLOBAL: SLEW 0x20a73040
map_mode DW 0
; Retail stores the integer 5000 here and reads this qword as a double.
; Its value as a double is 2.4703e-320.
; GLOBAL: SLEW 0x20a73042
height_threshold DQ 5000
; Scale of the fractional altitude fields and of static_cg_to_ground.
; GLOBAL: SLEW 0x20a7304a
fixed_scale REAL8 65536.0
; Not referenced by the module.
; GLOBAL: SLEW 0x20a73052
unused_scale REAL8 256.0

; The retail object's data ends on a 16-byte boundary. MASM aligns .data to
; four bytes, so these bytes keep ImportTable at 0x20a73060.
alignmentGap DB 6 DUP (0)

.code

; FUNCTION: SLEW 0x20a71020
Update PROC USES ebx esi edi eax ebx ecx edx esi edi
    LOCAL sine:DWORD, cosine:DWORD, latitudeStep:FIXED48
    LOCAL longitudeMeters:FIXED48, longitudeDelta:FIXED48

    mov     edi, ImportTable.global.link
    cmp     BYTE PTR [edi].GLOBAL.fs_clamp, 0
    je      active
    ret

active:
    ; One-shot reset of the attitude and motion.
    mov     eax, 0
    xchg    DWORD PTR [edi].GLOBAL.slew_zero_pbh, eax
    cmp     eax, 0
    je      check_reset
    xor     eax, eax
    mov     DWORD PTR [edi].GLOBAL.attitude.pitch, eax
    mov     DWORD PTR [edi].GLOBAL.attitude.bank, eax
    mov     DWORD PTR [edi].GLOBAL.attitude.heading, eax
    CALL_SIM ResetAngularMotion
    call    UpdateHeightAboveGround
    fld     QWORD PTR height_above_ground
    fcomp   QWORD PTR height_threshold
    fwait
    fnstsw  ax
    sahf
    ja      check_reset
    CALL_SIM ResetLinearMotion
    cmp     DWORD PTR [edi].GLOBAL.gear_pos1, GEAR_DOWN
    jb      check_reset
    cmp     DWORD PTR [edi].GLOBAL.gear_pos2, GEAR_DOWN
    jb      check_reset
    cmp     DWORD PTR [edi].GLOBAL.gear_pos3, GEAR_DOWN
    jb      check_reset
    push    edi
    mov     eax, [edi].GLOBAL.sim_module_ptr
    call    [eax].SimulatorLinkage.GetInitialPitch
    mov     DWORD PTR [edi].GLOBAL.attitude.pitch, eax
    pop     edi

check_reset:
    ; A nonzero low byte of slew_reset centers all input increments.
    test    WORD PTR [edi].GLOBAL.slew_reset, LOW_BYTE_MASK
    je      check_map
    xor     ax, ax
    mov     WORD PTR [edi].GLOBAL.slew_reset, 0
    mov     WORD PTR [edi].GLOBAL.slew_ahead, ax
    mov     WORD PTR [edi].GLOBAL.slew_sideways, ax
    mov     WORD PTR [edi].GLOBAL.slew_bank, ax
    mov     WORD PTR [edi].GLOBAL.slew_heading, ax
    mov     ah, CENTER_HIGH_BYTE
    mov     WORD PTR [edi].GLOBAL.slew_pitch, ax
    mov     WORD PTR [edi].GLOBAL.slew_alt, ax

check_map:
    ; The map view scales the increments at a zoom of 700h or more.
    mov     WORD PTR map_mode, 0
    mov     eax, [edi].GLOBAL.pactive_viewblock
    or      eax, eax
    je      scale_inputs
    cmp     DWORD PTR [eax].VIEWBLOCK.view_type, VIEW_TYPE_MAP
    jne     scale_inputs
    cmp     WORD PTR [eax].VIEWBLOCK.zoom_map, MAP_ZOOM_LIMIT
    jb      scale_inputs
    mov     WORD PTR map_mode, 1

scale_inputs:
    mov     al, BYTE PTR [edi].GLOBAL.slew_ahead + 1
    cbw
    call    ScaleSlewInput
    mov     WORD PTR forward_increment, ax
    mov     al, BYTE PTR [edi].GLOBAL.slew_sideways + 1
    cbw
    call    ScaleSlewInput
    mov     WORD PTR side_increment, ax

    ; Rotate the forward and sideways increments into the latitude and
    ; longitude axes with the aircraft heading.
    mov     cx, WORD PTR [edi].GLOBAL.attitude.heading + 2
    ALIGN_STACK
    PUSH_ARGUMENTS ADDR sine, ADDR cosine
    PUSH_WORD cx
    CALL_LINK utilities, UtilityLinkage, sinCos
    RESTORE_STACK

    mov     ax, WORD PTR sine
    cwde
    mov     DWORD PTR sine, eax
    mov     ax, WORD PTR cosine
    cwde
    mov     DWORD PTR cosine, eax

    movsx   ecx, WORD PTR side_increment
    imul    ecx, DWORD PTR sine
    movsx   ebx, WORD PTR forward_increment
    imul    ebx, DWORD PTR cosine
    add     ebx, ecx
    movsx   edx, WORD PTR side_increment
    imul    edx, DWORD PTR cosine
    movsx   ecx, WORD PTR forward_increment
    imul    ecx, DWORD PTR sine
    sub     edx, ecx
    mov     DWORD PTR latitude_rate, ebx
    mov     DWORD PTR longitude_rate, edx

    ; Multiply both horizontal rates by the frame time into 32.16 values.
    movsx   ecx, WORD PTR [edi].GLOBAL.frame_fract
    mov     eax, ebx
    imul    ecx
    add     eax, eax
    adc     dx, dx
    movsx   edx, dx
    mov     DWORD PTR latitudeStep.whole, edx
    sar     eax, FRACTION_SHIFT
    mov     WORD PTR latitudeStep.fraction, ax
    mov     eax, DWORD PTR longitude_rate
    imul    ecx
    add     eax, eax
    adc     dx, dx
    movsx   edx, dx
    mov     DWORD PTR longitudeMeters.whole, edx
    sar     eax, FRACTION_SHIFT
    mov     WORD PTR longitudeMeters.fraction, ax

    CALL_MODULE utilities, UtilityLinkage, metersToLongitude, ADDR longitudeMeters, ADDR [edi].GLOBAL.planePosition.lat, ADDR longitudeDelta

    ; Add the longitude step, multiplied by 16 in the map view.
    mov     ax, WORD PTR longitudeDelta.fraction
    mov     edx, DWORD PTR longitudeDelta.whole
    test    WORD PTR map_mode, LOW_WORD_MASK
    je      add_longitude
    MAP_SCALE_48
add_longitude:
    add     WORD PTR [edi].GLOBAL.planePosition.lon.fraction, ax
    adc     DWORD PTR [edi].GLOBAL.planePosition.lon.whole, edx

    ; Subtract the latitude step, multiplied by 16 in the map view.
    mov     ax, WORD PTR latitudeStep.fraction
    mov     edx, DWORD PTR latitudeStep.whole
    test    WORD PTR map_mode, LOW_WORD_MASK
    je      subtract_latitude
    MAP_SCALE_48
subtract_latitude:
    sub     WORD PTR [edi].GLOBAL.planePosition.lat.fraction, ax
    sbb     DWORD PTR [edi].GLOBAL.planePosition.lat.whole, edx

    ; Vertical rate from the altitude input, centered at 4000h.
    movsx   eax, WORD PTR [edi].GLOBAL.slew_alt
    sub     eax, CENTER_INCREMENT
    push    eax
    shl     eax, VERTICAL_RATE_SHIFT
    mov     DWORD PTR vertical_rate, eax
    pop     eax
    movsx   edx, WORD PTR [edi].GLOBAL.frame_fract
    imul    edx
    ; The product difference * frame_fract is in Q15 seconds times the input.
    ; SHLD/SHL by 2 multiply it by 4. SHLD by 8 and SAR by 8 then form the
    ; low 48 bits of product / 64 in EDX:AX as 32.16 meters, so the change is
    ; (slew_alt - 4000h) * frame_fract / 2^22 m, or (slew_alt - 4000h) / 128
    ; meters per second at frame_fract = 7fffh.
    shld    edx, eax, 2
    shl     eax, 2
    shld    edx, eax, 8
    sar     eax, 8
    sub     WORD PTR [edi].GLOBAL.planePosition.alt.fraction, ax
    sbb     DWORD PTR [edi].GLOBAL.planePosition.alt.whole, edx

    ; Query the ground and keep the aircraft above it and its gear.
    ALIGN_STACK
    PUSH_ARGUMENTS ADDR [edi].GLOBAL.planePosition, OFFSET ground_elevation, 0, 0, QUERY_GROUND_FLAGS
    CALL_LINK graphics3d, Graphics3DLinkage, queryGround
    RESTORE_STACK
    CALL_MODULE utilities, UtilityLinkage, doubleToLatitude, OFFSET ground_elevation, OFFSET ground_fixed

    mov     edx, DWORD PTR ground_fixed.whole
    mov     ax, WORD PTR ground_fixed.fraction
    xor     ecx, ecx
    xor     ebx, ebx
    cmp     DWORD PTR [edi].GLOBAL.gear_pos1, GEAR_DOWN
    jb      gear_checked
    cmp     DWORD PTR [edi].GLOBAL.gear_pos2, GEAR_DOWN
    jb      gear_checked
    cmp     DWORD PTR [edi].GLOBAL.gear_pos3, GEAR_DOWN
    jb      gear_checked
    mov     ecx, DWORD PTR [edi].GLOBAL.static_cg_to_ground
    mov     ebx, ecx
    shr     ebx, FRACTION_SHIFT
gear_checked:
    add     ax, cx
    adc     edx, ebx
    cmp     edx, DWORD PTR [edi].GLOBAL.planePosition.alt.whole
    jl      ceiling
    jg      clamp_ground
    cmp     ax, WORD PTR [edi].GLOBAL.planePosition.alt.fraction
    jbe     ceiling

clamp_ground:
    mov     DWORD PTR [edi].GLOBAL.planePosition.alt.whole, edx
    mov     WORD PTR [edi].GLOBAL.planePosition.alt.fraction, ax
    mov     ax, CENTER_INCREMENT
    cmp     ax, WORD PTR [edi].GLOBAL.slew_alt
    ja      ceiling
    mov     WORD PTR [edi].GLOBAL.slew_alt, ax
    cmp     DWORD PTR [edi].GLOBAL.gear_pos1, GEAR_DOWN
    jb      reset_motion
    cmp     DWORD PTR [edi].GLOBAL.gear_pos2, GEAR_DOWN
    jb      reset_motion
    cmp     DWORD PTR [edi].GLOBAL.gear_pos3, GEAR_DOWN
    jb      reset_motion
    CALL_SIM GetInitialPitch
    mov     DWORD PTR [edi].GLOBAL.attitude.pitch, eax

reset_motion:
    CALL_SIM ResetAngularMotion
    CALL_SIM ResetLinearMotion

ceiling:
    mov     edx, DWORD PTR max_altitude.whole
    cmp     edx, DWORD PTR [edi].GLOBAL.planePosition.alt.whole
    jg      update_attitude
    mov     DWORD PTR [edi].GLOBAL.planePosition.alt.whole, edx
    mov     WORD PTR [edi].GLOBAL.planePosition.alt.fraction, 0
    mov     ax, CENTER_INCREMENT
    cmp     ax, WORD PTR [edi].GLOBAL.slew_alt
    jb      update_attitude
    mov     WORD PTR [edi].GLOBAL.slew_alt, ax

update_attitude:
    cmp     DWORD PTR [edi].GLOBAL.slew_scenery_edit, 0
    jne     update_heading

    ; Pitch input is reversed while the aircraft is banked past 90 degrees.
    movsx   eax, WORD PTR [edi].GLOBAL.slew_pitch
    sub     eax, CENTER_INCREMENT
    shl     eax, PITCH_STEP_SHIFT
    mov     ebx, DWORD PTR [edi].GLOBAL.attitude.bank
    add     ebx, QUARTER_TURN32
    jns     pitch_direction
    neg     eax
pitch_direction:
    add     eax, DWORD PTR [edi].GLOBAL.attitude.pitch
    js      pitch_negative
    cmp     eax, QUARTER_TURN32
    jle     store_pitch
    jmp     flip_attitude
pitch_negative:
    cmp     eax, NEG_QUARTER_TURN32
    jge     store_pitch
flip_attitude:
    ; Past 90 degrees of pitch, turn the attitude over by half a turn.
    neg     eax
    add     eax, HALF_TURN32
    add     DWORD PTR [edi].GLOBAL.attitude.bank, HALF_TURN32
    add     DWORD PTR [edi].GLOBAL.attitude.heading, HALF_TURN32
store_pitch:
    mov     DWORD PTR [edi].GLOBAL.attitude.pitch, eax
    movsx   eax, WORD PTR [edi].GLOBAL.slew_bank
    shl     eax, BANK_STEP_SHIFT
    add     DWORD PTR [edi].GLOBAL.attitude.bank, eax

update_heading:
    movsx   eax, WORD PTR [edi].GLOBAL.slew_heading
    shl     eax, HEADING_STEP_SHIFT
    sub     DWORD PTR [edi].GLOBAL.attitude.heading, eax

    ; Vertical speed in meters per second with 8 fraction bits, capped at 7fffh.
    neg     DWORD PTR vertical_rate
    mov     eax, DWORD PTR vertical_rate
    sar     eax, 8
    cmp     eax, MAX_VERTICAL_SPEED
    jle     store_vertical_speed
    mov     eax, MAX_VERTICAL_SPEED
store_vertical_speed:
    mov     DWORD PTR [edi].GLOBAL.vertical_speed, eax

    ; The three conditional negations are dead because the dword TEST masks
    ; the sign bit. See NEGATE_IF_NEGATIVE and docs/modules/SLEW.md.
    NEGATE_IF_NEGATIVE latitude_rate
    NEGATE_IF_NEGATIVE longitude_rate
    NEGATE_IF_NEGATIVE vertical_rate

    ; Sum the squares of the three rates and report the magnitude. Retail adds
    ; the high words before the low words, so carries run the wrong way.
    mov     eax, DWORD PTR latitude_rate
    imul    eax
    mov     DWORD PTR speed_squared.highPart, edx
    mov     DWORD PTR speed_squared.lowPart, eax
    mov     eax, DWORD PTR longitude_rate
    imul    eax
    add     DWORD PTR speed_squared.highPart, edx
    adc     DWORD PTR speed_squared.lowPart, eax
    mov     eax, DWORD PTR vertical_rate
    imul    eax
    add     DWORD PTR speed_squared.highPart, edx
    adc     DWORD PTR speed_squared.lowPart, eax

    CALL_MODULE utilities, UtilityLinkage, squareRoot64, OFFSET speed_squared
    mov     ebx, eax
    sar     ebx, 8
    test    WORD PTR map_mode, LOW_WORD_MASK
    je      store_slew_velocity
    shl     ebx, MAP_STEP_SHIFT
store_slew_velocity:
    mov     DWORD PTR [edi].GLOBAL.slew_vel, ebx
    test    WORD PTR map_mode, LOW_WORD_MASK
    je      scale_airspeed
    cmp     eax, MAX_SPEED_MAP
    jb      map_airspeed_shift
    mov     eax, MAX_SPEED_MAP_CLAMP
map_airspeed_shift:
    shl     eax, MAP_STEP_SHIFT
scale_airspeed:
    sar     eax, 8
    mov     DWORD PTR [edi].GLOBAL.airspeed_true, eax
    mov     DWORD PTR [edi].GLOBAL.airspeed_indicated, eax
    ret
Update ENDP

; FUNCTION: SLEW 0x20a715d1
UpdateHeightAboveGround PROC
    fild    WORD PTR [edi].GLOBAL.planePosition.alt.fraction
    fdiv    QWORD PTR fixed_scale
    fiadd   DWORD PTR [edi].GLOBAL.planePosition.alt.whole
    fld     QWORD PTR ground_elevation
    fild    DWORD PTR [edi].GLOBAL.static_cg_to_ground
    fdiv    QWORD PTR fixed_scale
    faddp   st(1), st(0)
    fst     QWORD PTR ground_clearance
    fsubp   st(1), st(0)
    fstp    QWORD PTR height_above_ground
    ret
UpdateHeightAboveGround ENDP

; AX = signed 8-bit increment in the low byte. Returns the response in AX with
; the sign of the input. The magnitude grows by M += (M >> 2) + 1 once for
; every unit of |AX| and saturates at 7fffh.
; FUNCTION: SLEW 0x20a71606
ScaleSlewInput PROC
    mov     cx, ax
    mov     bx, ax
    or      cx, cx
    jns     positive
    neg     cx
positive:
    je      done
    xor     ax, ax
grow:
    movzx   ecx, cx
    mov     dx, ax
    shr     dx, 1
    shr     dx, 1
    inc     dx
    add     ax, dx
    jo      overflow
    loop    grow
    jmp     finish
overflow:
    mov     ax, INPUT_SATURATION
finish:
    neg     ax
    mov     cx, ax
    or      bx, bx
    js      store
    neg     cx
store:
    mov     ax, cx
done:
    ret
ScaleSlewInput ENDP

END
