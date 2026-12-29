; FMT_LONGITUDE
; FUNCTION: NUMERIC 0x20a23f5f
FormatLongitude PROC
    push    ecx
    mov     ecx, g_fractionalMinutes
    cmp     ecx, 0
    pop     ecx
    je      LongitudeDMS
    push    ebx
    push    edi
    call    FormatLongitudeMinutes
    push    edi
    CALL_API string_length, edi
    pop     edi
    add     edi, eax
    ret

LongitudeDMS:
    LoadPacked48
    call    BeginLongitude
    mov     g_isLatitude, 0
    jmp     NEAR PTR WriteDMS
FormatLongitude ENDP

; FMT_LATITUDE
; FUNCTION: NUMERIC 0x20a23fc2
FormatLatitude PROC
    push    ecx
    mov     ecx, g_fractionalMinutes
    cmp     ecx, 0
    pop     ecx
    je      LatitudeDMS
    push    ebx
    push    edi
    call    FormatLatitudeMinutes
    push    edi
    CALL_API string_length, edi
    pop     edi
    add     edi, eax
    ret

LatitudeDMS:
    LoadPacked48
    call    BeginLatitude
    mov     g_isLatitude, 1
    jmp     NEAR PTR WriteDMS
FormatLatitude ENDP

; FMT_POSITION_FEET
; The conversion goes through the FPU to keep the full 48-bit range.
; FUNCTION: NUMERIC 0x20a24025
FormatPositionFeet PROC
    LOCAL feetHigh:DWORD, feetLow:DWORD
    LoadPacked48
    call    WriteSign64
    mov     feetHigh, edx
    mov     feetLow, eax
    fild    QWORD PTR feetLow
    fimul   c_metersToFeet
    fidiv   c_fixed24One
    fistp   QWORD PTR feetLow
    fwait
    mov     edx, feetHigh
    mov     eax, feetLow
    call    WriteFixed8Digits6
    ret
FormatPositionFeet ENDP

; FMT_POSITION_METERS
; FUNCTION: NUMERIC 0x20a24066
FormatPositionMeters PROC
    LoadPacked48
    call    WriteSign64
    shrd    eax, edx, 8
    shr     edx, 8
    call    WriteFixed8Digits6
    ret
FormatPositionMeters ENDP
