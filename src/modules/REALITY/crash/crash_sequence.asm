; Chain callbacks, instrument failures and crash state. EDI points to GLOBAL
; in the internal routines. The frame and one-second handlers own that register.
INCLUDE module\common.inc
INCLUDE crash\crash_sequence.inc

ShowCrashDialog PROTO STDCALL
PUBLIC ModuleInit, ModuleDeinit, ResetFailures
PUBLIC failures, savedReplay, savedCycle, savedDamage, failureTimer, waitingForSound, request

.data
; GLOBAL: REALITY 0x20a64000
failures DD OFFSET FailAir, \
            OFFSET FailEmergencyLow, \
            OFFSET FailHeading, \
            OFFSET FailAltimeter, \
            OFFSET FailEmergencyHigh, \
            OFFSET FailNavigation, \
            OFFSET FailPitot, \
            OFFSET FailVacuum
; GLOBAL: REALITY 0x20a64020
savedReplay DD 0
; GLOBAL: REALITY 0x20a64024
savedCycle DW 0
; GLOBAL: REALITY 0x20a64026
savedDamage DW 0
; GLOBAL: REALITY 0x20a64028
failureTimer DD FAILURE_INTERVAL
; GLOBAL: REALITY 0x20a6402c
waitingForSound DD 0
; GLOBAL: REALITY 0x20a64030
request SoundRequest <0, 0>

.code

; FUNCTION: REALITY 0x20a61020
ModuleInit PROC USES ebx esi edi
    CALL_MODULE events, EventLinkage, addHandler, CHAIN_FRAME, OFFSET OnFrame
    CALL_MODULE events, EventLinkage, addHandler, CHAIN_1_HZ, OFFSET OnSecond
    ret
ModuleInit ENDP

; FUNCTION: REALITY 0x20a61079
ModuleDeinit PROC USES ebx esi edi
    CALL_MODULE events, EventLinkage, remove, CHAIN_FRAME, OFFSET OnFrame
    CALL_MODULE events, EventLinkage, remove, CHAIN_1_HZ, OFFSET OnSecond
    ret
ModuleDeinit ENDP

; FUNCTION: REALITY 0x20a610d2
OnFrame PROC USES ebx esi edi, eventValue:DWORD, eventData:DWORD
    READ_EVENT
    call    CheckCrash
    ret
OnFrame ENDP

; FUNCTION: REALITY 0x20a610ea
OnSecond PROC USES ebx esi edi, eventValue:DWORD, eventData:DWORD
    READ_EVENT
    mov     edi, ImportTable.global.link
    call    CountProtection
    call    AdvanceCrash
    call    CheckFailures

    ; Count consecutive seconds eligible for repair and refuelling.
    cmp     [edi].GLOBAL.repair_refuel, 0
    je      resetCounter
    cmp     [edi].GLOBAL.ground_velocity, REPAIR_SPEED_LIMIT
    ja      resetCounter
    cmp     [edi].GLOBAL.slew_active, 0
    jne     resetCounter
    inc     [edi].GLOBAL.repair_refuel_counter
    jmp     done
resetCounter:
    mov     [edi].GLOBAL.repair_refuel_counter, 0
done:
    ret
OnSecond ENDP

; EDI = GLOBAL. Slew suspends both tests.
; FUNCTION: REALITY 0x20a61144
CheckFailures PROC USES ebx esi edi
    cmp     [edi].GLOBAL.slew_active, 0
    jne     done
    call    CheckInstruments
    test    [edi].GLOBAL.realism_systems, LAMP_FAILURE_BIT
    je      checkRealism
    cmp     [edi].GLOBAL.panel_lights, 0
    je      checkRealism
    CALL_MODULE utility, UtilityLinkage, random32
    cmp     eax, LAMP_THRESHOLD
    ja      checkRealism
    mov     [edi].GLOBAL.panel_light_burnout, FAILED

checkRealism:
    ; Both outcomes of this retail comparison return.
    cmp     [edi].GLOBAL.realism_sense, 50
    jbe     done
done:
    ret
CheckFailures ENDP

; EDI = GLOBAL. The timer expires on underflow, every 121 eligible seconds.
; FUNCTION: REALITY 0x20a611a8
CheckInstruments PROC
    dec     failureTimer
    jns     done
    mov     failureTimer, FAILURE_INTERVAL
    CALL_MODULE utility, UtilityLinkage, random
    xor     ah, ah
    cmp     al, RELIABILITY_MAX
    jae     done
    cmp     ax, [edi].GLOBAL.reliability_sense
    jb      done
    call    ReportFailure
done:
    ret
CheckInstruments ENDP

; EDI = GLOBAL. Select one of eight faults with bits 1..3 of the clock.
; FUNCTION: REALITY 0x20a611f1
ReportFailure PROC
    LOCAL messageText[TEXT_SIZE]:BYTE
    SHOW_MESSAGE SYSTEM_FAILURE_TEXT, FAILURE_TICKS
    mov     eax, [edi].GLOBAL.elapsed_1hz_sync
    and     eax, FAILURE_MASK
    call    failures[eax*2]
    ret
ReportFailure ENDP

; EDI = GLOBAL. Instrument handlers pass the address of a status byte in EBX.
; FUNCTION: REALITY 0x20a61265
FailAir PROC
    lea     ebx, [edi].GLOBAL.pp_air
    call    MarkFailed
    ret
FailAir ENDP

; FUNCTION: REALITY 0x20a61271
FailEmergencyLow PROC
    or      [edi].GLOBAL.emergency, 3
    ret
FailEmergencyLow ENDP

; FUNCTION: REALITY 0x20a61279
FailHeading PROC
    lea     ebx, [edi].GLOBAL.pp_heading
    call    MarkFailed
    ret
FailHeading ENDP

; FUNCTION: REALITY 0x20a61285
FailAltimeter PROC
    lea     ebx, [edi].GLOBAL.pp_altim
    call    MarkFailed
    ret
FailAltimeter ENDP

; FUNCTION: REALITY 0x20a61291
FailEmergencyHigh PROC
    or      [edi].GLOBAL.emergency, 0ch
    ret
FailEmergencyHigh ENDP

; FUNCTION: REALITY 0x20a61299
FailNavigation PROC
    lea     ebx, [edi].GLOBAL.pp_nav
    call    MarkFailed
    ret
FailNavigation ENDP

; FUNCTION: REALITY 0x20a612a5
FailPitot PROC
    lea     ebx, [edi].GLOBAL.pp_pitot
    call    MarkFailed
    ret
FailPitot ENDP

; FUNCTION: REALITY 0x20a612b1
FailVacuum PROC
    lea     ebx, [edi].GLOBAL.pp_vacuum
    call    MarkFailed
    ret
FailVacuum ENDP

; EBX = address of the instrument. Keep an existing nonzero status.
; FUNCTION: REALITY 0x20a612bd
MarkFailed PROC
    cmp     BYTE PTR [ebx], 0
    jne     done
    mov     BYTE PTR [ebx], FAILED
done:
    ret
MarkFailed ENDP

; SOUND completion callback. Release the control even if the timer is still running.
; FUNCTION: REALITY 0x20a612c6
SoundFinished PROC
    mov     waitingForSound, 0
    CALL_MODULE controls, ControlLinkage, setControl, CRASH_CONTROL, 0
    ret
SoundFinished ENDP

; Passes a crash to AI_PLAYR. Without a crash it keeps the current speeds for the crash
; dialog. The code from localCrash to disableMenus handled the crash in this module.
; Retail jumps over it, so it never runs.
; FUNCTION: REALITY 0x20a612f7
CheckCrash PROC
    LOCAL messageText[TEXT_SIZE]:BYTE
    mov     edi, ImportTable.global.link
    mov     bl, BYTE PTR [edi].GLOBAL.crash_flag
    or      bl, bl
    je      sampleSpeed
    cmp     [edi].GLOBAL.demo_rec_run, 0
    jne     checkSimulation
    cmp     [edi].GLOBAL.sysmode, DEMO_MODE
    je      clearFlag
checkSimulation:
    cmp     [edi].GLOBAL.fs_clamp, 0
    jne     clearFlag
    cmp     [edi].GLOBAL.sim_disabled, 0
    jne     clearFlag
    cmp     [edi].GLOBAL.crash_seq, 0
    jne     clearFlag
    cmp     [edi].GLOBAL.crash_protector, 0
    jne     sampleSpeed
    CALL_MODULE aiPlayer, AiPlayerLinkage, handleCrash
    jmp     done

localCrash:
    cmp     [edi].GLOBAL.crash_cycl, 0
    je      clearFlag
    mov     eax, [edi].GLOBAL.replay_record_ptr
    mov     savedReplay, eax
    cmp     bl, CRASH_BUILDING_ALT
    jne     checkCollision
    mov     bl, CRASH_BUILDING
checkCollision:
    cmp     bl, CRASH_AIRCRAFT
    je      requireOther
    cmp     bl, CRASH_FUEL_TRUCK
    je      requireOther
    cmp     bl, CRASH_OBJECT
    jne     validateCode
requireOther:
    cmp     [edi].GLOBAL.crash_with_other, 0
    je      clearFlag
validateCode:
    test    bl, 1
    jne     genericCrash
    cmp     bl, CRASH_OBJECT
    jbe     announce
genericCrash:
    mov     bl, CRASH_GENERIC
announce:
    movzx   ebx, bl
    mov     [edi].GLOBAL.crash_type, ebx
    mov     request.crashCode, ebx
    add     ebx, CRASH_TEXT_BASE
    SHOW_MESSAGE ebx, CRASH_TICKS
    CALL_MODULE controls, ControlLinkage, setControl, CRASH_CONTROL, 1

    cmp     [edi].GLOBAL.sound_master, 0
    je      playSound
    mov     waitingForSound, 1
    mov     request.finished, OFFSET SoundFinished
playSound:
    CALL_MODULE sound, SoundLinkage, control, CRASH_SOUND, OFFSET request
    cmp     eax, 0
    je      startSequence
    mov     waitingForSound, 0
startSequence:
    mov     [edi].GLOBAL.crash_seq, START_CRASH
    mov     [edi].GLOBAL.crash_cracks, 1
    cmp     [edi].GLOBAL.crash_aircraft_damage, 0
    je      disableMenus
    cmp     [edi].GLOBAL.crash_model_available, 0
    je      disableMenus
    mov     ebx, [edi].GLOBAL.pcurrent_awind
    or      ebx, ebx
    je      disableMenus
    cmp     [ebx].AWIND.window_type, VIEW_WINDOW
    jne     disableMenus
    mov     ebx, [edi].GLOBAL.pcurrent_viewblock
    cmp     [ebx].VIEWBLOCK.view_type, NORMAL_VIEW
    jne     disableMenus
    CALL_MODULE windows, WindowLinkage, setViewMode, [edi].GLOBAL.pcurrent_awind, SPOT_MODE
    mov     [edi].GLOBAL.crash_seq, START_SPOT
disableMenus:
    CALL_MODULE main, MainLinkage, disableMenus
clearFlag:
    mov     [edi].GLOBAL.crash_flag, 0
    ret

sampleSpeed:
    cmp     [edi].GLOBAL.crash_seq, 0
    jne     done
    mov     eax, [edi].GLOBAL.vertical_speed
    cmp     eax, SPEED_LIMIT
    jle     checkDescent
    ; Retail replaces only the low word for excessive climb rates.
    mov     ax, SPEED_LIMIT
checkDescent:
    cmp     eax, -SPEED_LIMIT
    jge     convertSpeed
    mov     eax, -SPEED_LIMIT
convertSpeed:
    mov     edx, FEET_PER_MINUTE
    imul    edx
    mov     [edi].GLOBAL.crash_vertical_speed, dx
    mov     eax, [edi].GLOBAL.airspeed_true
    shr     eax, KNOT_SHIFT
    mov     [edi].GLOBAL.crash_airspeed_true, ax
done:
    ret
CheckCrash ENDP

; EDI = GLOBAL. Keep a water crash on the last protected tick.
; FUNCTION: REALITY 0x20a61595
CountProtection PROC
    mov     eax, [edi].GLOBAL.crash_protector
    dec     eax
    js      done
    mov     [edi].GLOBAL.crash_protector, eax
    je      expired
    mov     [edi].GLOBAL.crash_flag, 0
    jmp     done
expired:
    cmp     [edi].GLOBAL.crash_flag, CRASH_WATER
    jne     done
    mov     [edi].GLOBAL.crash_cycl, 0
done:
    ret
CountProtection ENDP

; EDI = GLOBAL. AH holds the current stage, AL the next stage.
; FUNCTION: REALITY 0x20a615c5
AdvanceCrash PROC USES edi
    mov     al, [edi].GLOBAL.crash_seq
    mov     ah, al
    dec     al
    js      done
    cmp     ah, WAIT_DAMAGE
    jne     checkSound
    cmp     [edi].GLOBAL.crash_aircraft_damage, 0
    jne     done
checkSound:
    cmp     ah, WAIT_SOUND
    jne     advance
    cmp     waitingForSound, 0
    jne     done
advance:
    mov     [edi].GLOBAL.crash_seq, al
    cmp     ah, RELEASE_CONTROL
    jne     checkCracks
    CALL_MODULE controls, ControlLinkage, setControl, CRASH_CONTROL, 0
    jmp     done
checkCracks:
    cmp     ah, WAIT_SOUND
    jne     checkCycle
    mov     [edi].GLOBAL.crash_cracks, 0
    mov     ax, [edi].GLOBAL.crash_cycl
    mov     savedCycle, ax
    ; The retail save and restore surrounds the snapshot of the damage word.
    push    [edi].GLOBAL.crash_aircraft_damage
    mov     ax, [edi].GLOBAL.crash_aircraft_damage
    mov     savedDamage, ax
    pop     [edi].GLOBAL.crash_aircraft_damage
    jmp     done
checkCycle:
    cmp     ah, CHECK_CYCLE
    jne     checkFinish
    ; The branch and fall-through meet at the next test in retail.
    cmp     savedCycle, 2
    jne     checkFinish
checkFinish:
    cmp     ah, FINISH_CRASH
    jne     done
    mov     [edi].GLOBAL.crash_flag, 0
    mov     ax, savedDamage
    mov     [edi].GLOBAL.crash_aircraft_damage, ax
    CALL_MODULE main, MainLinkage, enableMenus
    cmp     [edi].GLOBAL.slew_active, 0
    je      leaveSlew
    CALL_API application_event, EVENT_SLEW_ON, 0
    jmp     notify
leaveSlew:
    CALL_API application_event, EVENT_SLEW_OFF, 0
notify:
    CALL_MODULE events, EventLinkage, post, CHAIN_NOTIFICATION, NOTIFY_CRASH, 0
done:
    ret
AdvanceCrash ENDP

; EAX = dialog result. Both outcomes reach the same return.
; FUNCTION: REALITY 0x20a61745
OpenCrashDialog PROC USES ebx
    call    ShowCrashDialog
    cmp     eax, 0
    je      done
done:
    ret
OpenCrashDialog ENDP

; FUNCTION: REALITY 0x20a61752
ResetFailures PROC USES ebx esi edi
    mov     edi, ImportTable.global.link
    mov     [edi].GLOBAL.panel_light_burnout, 0
    mov     [edi].GLOBAL.emergency, 0
    RESET_FAILURE pp_adf
    RESET_FAILURE pp_air
    RESET_FAILURE pp_altim
    RESET_FAILURE pp_attitude
    RESET_FAILURE pp_com
    RESET_FAILURE pp_compass
    RESET_FAILURE pp_elect
    RESET_FAILURE pp_engine
    RESET_FAILURE pp_fuel_ind
    RESET_FAILURE pp_heading
    RESET_FAILURE pp_nav
    RESET_FAILURE pp_pitot
    RESET_FAILURE pp_turn_coord
    RESET_FAILURE pp_vacuum
    RESET_FAILURE pp_vert_vel
    RESET_FAILURE pp_xpndr
    ret
ResetFailures ENDP

END
