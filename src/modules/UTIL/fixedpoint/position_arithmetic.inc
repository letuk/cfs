; Arithmetic with positions, shifts and rounding

COMBINE_COORDINATE MACRO operation, borrowOperation, coordinate
    mov     bx, [ecx].POSITION.coordinate.fraction
    mov     eax, [ecx].POSITION.coordinate.whole
    operation bx, [edx].POSITION.coordinate.fraction
    borrowOperation eax, [edx].POSITION.coordinate.whole
    mov     [edi].POSITION.coordinate.fraction, bx
    mov     [edi].POSITION.coordinate.whole, eax
ENDM

COMPARE_COORDINATE MACRO coordinate
    mov     bx, [ecx].POSITION.coordinate.fraction
    cmp     bx, [edx].POSITION.coordinate.fraction
    jne     different
    mov     ebx, [ecx].POSITION.coordinate.whole
    cmp     ebx, [edx].POSITION.coordinate.whole
    jne     different
ENDM

; FUNCTION: UTIL 0x20aa62d4
AddPositions PROC USES ebx esi edi, sum:DWORD, first:DWORD, second:DWORD
    mov     ecx, first
    mov     edx, second
    mov     edi, sum
    COMBINE_COORDINATE add, adc, latitude
    COMBINE_COORDINATE add, adc, longitude
    COMBINE_COORDINATE add, adc, altitude
    ret
AddPositions ENDP

; FUNCTION: UTIL 0x20aa6329
SubtractPositions PROC USES ebx esi edi, difference:DWORD, first:DWORD, second:DWORD
    mov     ecx, first
    mov     edx, second
    mov     edi, difference
    COMBINE_COORDINATE sub, sbb, latitude
    COMBINE_COORDINATE sub, sbb, longitude
    COMBINE_COORDINATE sub, sbb, altitude
    ret
SubtractPositions ENDP

; FUNCTION: UTIL 0x20aa637e
CopyPosition PROC USES ebx esi edi, target:DWORD, source:DWORD
    mov     ecx, SIZEOF POSITION / 4
    mov     esi, source
    mov     edi, target
    rep     movsd
    ret
CopyPosition ENDP

; Returns 1 if the positions are equal. The fillers are ignored. The zero flag gives the same
; result.
; FUNCTION: UTIL 0x20aa6398
EqualPositions PROC USES ebx esi edi, first:DWORD, second:DWORD
    mov     eax, 0
    mov     ecx, first
    mov     edx, second
    COMPARE_COORDINATE latitude
    COMPARE_COORDINATE longitude
    COMPARE_COORDINATE altitude
    mov     eax, 1
    jmp     done

different:
    mov     eax, 0
    cmp     eax, 1

done:
    ret
EqualPositions ENDP

; Arithmetic shift of a 48-bit number by up to 31 bits
; FUNCTION: UTIL 0x20aa63f5
ShiftRight48 PROC USES ebx esi edi, target:DWORD, source:DWORD, bits:DWORD
    mov     esi, source
    mov     edi, target
    mov     ecx, bits
    mov     eax, [esi].FIXED48.whole
    mov     dx, [esi].FIXED48.fraction
    shl     edx, 10h
    shrd    edx, eax, cl
    sar     eax, cl
    shr     edx, 10h
    mov     [edi].FIXED48.whole, eax
    mov     [edi].FIXED48.fraction, dx
    ret
ShiftRight48 ENDP

; Both functions use the rounding mode of the processor.
; FUNCTION: UTIL 0x20aa6424
RoundToInteger PROC USES ebx esi edi, value:QWORD
    LOCAL result:DWORD

    fld     value
    fistp   result
    mov     eax, result
    ret
RoundToInteger ENDP

; Lower half of the 64-bit result, for unsigned numbers
; FUNCTION: UTIL 0x20aa643d
RoundToUnsigned PROC USES ebx esi edi, value:QWORD
    LOCAL result:QWORD

    fld     value
    fistp   result
    mov     eax, DWORD PTR result
    ret
RoundToUnsigned ENDP
