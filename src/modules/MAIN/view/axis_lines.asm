; Axis indicator in the forward view of the cockpit.

INCLUDE module\common.inc

AXIS_OFF EQU 0
AXIS_DOTS EQU 1
AXIS_SMALL EQU 2
AXIS_LARGE EQU 3
AXIS_COLOR EQU 0f00fh

; Horizontal or vertical distance from the center in a register.
AxisPosition MACRO register, center
    mov     register, edi
    add     register, center
ENDM

AxisPositionBefore MACRO register, center
    mov     register, edi
    neg     register
    add     register, center
ENDM

DrawAxisDot MACRO x, y
    CALL_MODULE graphics2d, Graphics2DLinkage, pixel, esi, x, y
ENDM

DrawAxisLine MACRO x1, y1, x2, y2
    CALL_MODULE graphics2d, Graphics2DLinkage, line, esi, x1, y1, x2, y2
ENDM

.code

; Draws four dots, or two wings with a V between them, around the center of the view. The
; size follows the width of the view.
; FUNCTION: MAIN 0x20931310
DrawAxisIndicator PROC USES ebx esi edi, window:DWORD
    mov     edi, ImportTable.global.state
    mov     esi, window
    mov     ebx, [esi].AWIND.viewblock
    ASSUME  ebx:PTR VIEWBLOCK
    mov     eax, [ebx].size_x
    lea     esi, [esi].AWIND.offscreen
    cmp     [ebx].view_type, VIEW_TYPE_MAP
    je      done
    cmp     [ebx].view_mode, VIEW_MODE_COCKPIT
    jne     done
    cmp     [ebx].view_dir, VIEW_DIR_FORWARD
    jne     done

    mov     [edi].GLOBAL.color_var, AXIS_COLOR
    cmp     [edi].GLOBAL.axis_cycl, AXIS_OFF
    je      done
    cmp     [edi].GLOBAL.axis_cycl, AXIS_DOTS
    je      drawDots
    cmp     [edi].GLOBAL.axis_cycl, AXIS_SMALL
    je      drawSmallWings
    cmp     [edi].GLOBAL.axis_cycl, AXIS_LARGE
    je      drawWings
    jmp     done

drawDots:
    shr     eax, 6
    mov     edi, eax
    AxisPositionBefore ecx, [ebx].bias_x
    DrawAxisDot ecx, [ebx].bias_y
    AxisPosition ecx, [ebx].bias_x
    DrawAxisDot ecx, [ebx].bias_y
    AxisPositionBefore ecx, [ebx].bias_y
    DrawAxisDot [ebx].bias_x, ecx
    AxisPosition ecx, [ebx].bias_y
    DrawAxisDot [ebx].bias_x, ecx
    jmp     done

drawSmallWings:
    shr     eax, 1

drawWings:
    shr     eax, 4
    mov     edi, eax

    ; Left wing
    mov     ecx, edi
    add     ecx, ecx
    neg     ecx
    add     ecx, [ebx].bias_x
    AxisPositionBefore edx, [ebx].bias_x
    DrawAxisLine ecx, [ebx].bias_y, edx, [ebx].bias_y

    ; V below the center
    AxisPosition ecx, [ebx].bias_y
    AxisPositionBefore edx, [ebx].bias_x
    DrawAxisLine edx, [ebx].bias_y, [ebx].bias_x, ecx
    AxisPosition ecx, [ebx].bias_y
    AxisPosition edx, [ebx].bias_x
    DrawAxisLine [ebx].bias_x, ecx, edx, [ebx].bias_y

    ; Right wing
    mov     ecx, edi
    add     ecx, ecx
    add     ecx, [ebx].bias_x
    AxisPosition edx, [ebx].bias_x
    DrawAxisLine edx, [ebx].bias_y, ecx, [ebx].bias_y
    ASSUME  ebx:NOTHING

done:
    ret
DrawAxisIndicator ENDP

END
