; FMT_TRUE_COURSE
; FUNCTION: NUMERIC 0x20a2444d
FormatTrueCourse PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    WriteCourse
    ret
FormatTrueCourse ENDP

; FMT_MAGNETIC_COURSE
; FUNCTION: NUMERIC 0x20a24475
FormatMagneticCourse PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    sub     ax, [esi].GLOBAL.magvar
    WriteCourse
    ret
FormatMagneticCourse ENDP

; FMT_MAGNETIC_COURSE2
; FUNCTION: NUMERIC 0x20a244a4
FormatMagneticCourse2 PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    sub     ax, [esi].GLOBAL.magvar
    WriteCourse
    ret
FormatMagneticCourse2 ENDP

; FMT_POSITION_WHOLE_FEET
; FUNCTION: NUMERIC 0x20a244d3
FormatPositionWholeFeet PROC
    LOCAL feetHigh:DWORD, feetLow:DWORD
    LoadPacked48
    call    WriteSign64
    mov     feetHigh, edx
    mov     feetLow, eax
    fild    QWORD PTR feetLow
    fimul   c_metersToFeet
    fild    QWORD PTR c_fixed32One
    fdivp   st(1), st
    fistp   QWORD PTR feetLow
    fwait
    mov     edx, feetHigh
    mov     eax, feetLow
    call    WriteDigits6
    ret
FormatPositionWholeFeet ENDP

; FMT_POSITION_WHOLE_METERS
; FUNCTION: NUMERIC 0x20a24516
FormatPositionWholeMeters PROC
    LoadPacked48
    call    WriteSign64
    shrd    eax, edx, 10h
    shr     edx, 10h
    call    WriteDigits6
    ret
FormatPositionWholeMeters ENDP

; FMT_POSITION_WHOLE
; FUNCTION: NUMERIC 0x20a24538
FormatPositionWhole PROC
    SelectUnits METRIC_UNITS, FormatPositionWholeFeet, FormatPositionWholeMeters
    ret
FormatPositionWhole ENDP
