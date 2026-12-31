; Constants and macros of the slew mode.
CENTER_INCREMENT EQU 4000h ; neutral stick input
CENTER_HIGH_BYTE EQU 40h ; high byte of CENTER_INCREMENT
QUARTER_TURN32 EQU 40000000h ; 32-bit binary angles have a full turn of 2^32
NEG_QUARTER_TURN32 EQU 0c0000000h
HALF_TURN32 EQU 80000000h
MAP_ZOOM_LIMIT EQU 700h ; map view zoom at which the step is scaled
VIEW_TYPE_MAP EQU 1 ; view_block.h
QUERY_GROUND_FLAGS EQU 0fh ; G3D queryGround passes used by SLEW
MAP_STEP_SHIFT EQU 4 ; map view moves 16 times as far
PITCH_STEP_SHIFT EQU 8
BANK_STEP_SHIFT EQU 0eh
HEADING_STEP_SHIFT EQU 10h
VERTICAL_RATE_SHIFT EQU 9
FRACTION_SHIFT EQU 16
LOW_BYTE_MASK EQU 0ffh
LOW_WORD_MASK EQU 0ffffh
GEAR_DOWN EQU 3fffh
MAX_SPEED_MAP EQU 3fffffh
MAX_SPEED_MAP_CLAMP EQU 3ffffh ; retail value; probably a typing error for 3fffffh
MAX_VERTICAL_SPEED EQU 7fffh
INPUT_SATURATION EQU 7fffh

; Word arguments occupy a full stack slot in the simulator ABI.
PUSH_WORD MACRO value
    sub esp, 2
    push value
ENDM

; Calls the SIM1 Linkage named by GLOBAL::sim_module_ptr. EDI is saved on the
; stack across the call.
CALL_SIM MACRO member
    push    edi
    mov     eax, [edi].GLOBAL.sim_module_ptr
    call    [eax].SimulatorLinkage.member
    pop     edi
ENDM

; Retail tests the sign of the component with TEST DWORD PTR [value+2], 0FFFFh.
; The mask clears the sign bit of the dword result, so JNS is always taken and
; the NEG is unreachable. The instruction is kept as the retail defect.
NEGATE_IF_NEGATIVE MACRO value
    LOCAL done
    test    DWORD PTR value + 2, 0ffffh
    jns     done
    neg     DWORD PTR value
done:
ENDM

; Multiply a 48-bit value in EDX:AX by 16 in map view.
MAP_SCALE_48 MACRO
    add     ax, ax
    adc     edx, edx
    add     ax, ax
    adc     edx, edx
    add     ax, ax
    adc     edx, edx
    add     ax, ax
    adc     edx, edx
ENDM
