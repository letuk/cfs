; FMT_PERCENT7
; FUNCTION: NUMERIC 0x20a24556
FormatPercent7 PROC
    movzx   eax, BYTE PTR [ebx]
    xor     edx, edx
    ExpandFraction 7
    ret
FormatPercent7 ENDP

; FMT_PERCENT8
; FUNCTION: NUMERIC 0x20a24576
FormatPercent8 PROC
    movzx   eax, BYTE PTR [ebx]
    xor     edx, edx
    ExpandFraction 8
    ret
FormatPercent8 ENDP

; FMT_PERCENT14
; FUNCTION: NUMERIC 0x20a24596
FormatPercent14 PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    ExpandFraction 14
    ret
FormatPercent14 ENDP

; FMT_PERCENT15
; FUNCTION: NUMERIC 0x20a245b6
FormatPercent15 PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    ExpandFraction 15
    ret
FormatPercent15 ENDP

; FMT_PERCENT16
; FUNCTION: NUMERIC 0x20a245d6
FormatPercent16 PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    ExpandFraction 16
    ret
FormatPercent16 ENDP

; FMT_PERCENT23
; FUNCTION: NUMERIC 0x20a245f6
FormatPercent23 PROC
    mov     eax, DWORD PTR [ebx]
    xor     edx, edx
    ExpandFraction 23
    ret
FormatPercent23 ENDP

; FMT_PERCENT24
; FUNCTION: NUMERIC 0x20a24615
FormatPercent24 PROC
    mov     eax, DWORD PTR [ebx]
    xor     edx, edx
    ExpandFraction 24
    ret
FormatPercent24 ENDP

; FMT_PERCENT31
; FUNCTION: NUMERIC 0x20a24634
FormatPercent31 PROC
    mov     eax, DWORD PTR [ebx]
    xor     edx, edx
    ExpandFraction 31
    ret
FormatPercent31 ENDP

; FMT_PERCENT32
; FUNCTION: NUMERIC 0x20a24653
FormatPercent32 PROC
    mov     eax, DWORD PTR [ebx]
    xor     edx, edx
    call    WriteFractionAsPercent
    ret
FormatPercent32 ENDP

; FMT_PERCENT_SIGNED14
; FUNCTION: NUMERIC 0x20a2465d
FormatPercentSigned14 PROC
    movsx   eax, WORD PTR [ebx]
    cdq
    add     eax, SIGNED14_BIAS
    cmp     eax, 7FFFh
    jl      ScaleSigned14
    mov     eax, 7FFFh

ScaleSigned14:
    mov     ecx, -1
    shld    eax, ecx, 11h
    call    WriteFractionAsPercent
    ret
FormatPercentSigned14 ENDP

; FMT_FIXED3X2_WORD
; FUNCTION: NUMERIC 0x20a24681
FormatFixed3x2Word PROC
    movzx   eax, WORD PTR [ebx]
    xor     edx, edx
    call    WriteFixed8Digits3
    ret
FormatFixed3x2Word ENDP

; FMT_LONGITUDE_SECONDS
; FUNCTION: NUMERIC 0x20a2468c
FormatLongitudeSeconds PROC
    LOCAL savedMinutes:DWORD
    push    eax
    mov     eax, g_fractionalMinutes
    mov     savedMinutes, eax
    mov     g_fractionalMinutes, 0
    pop     eax
    call    FormatLongitude
    push    eax
    mov     eax, savedMinutes
    mov     g_fractionalMinutes, eax
    pop     eax
    ret
FormatLongitudeSeconds ENDP

; FMT_LATITUDE_SECONDS
; FUNCTION: NUMERIC 0x20a246b7
FormatLatitudeSeconds PROC
    LOCAL savedMinutes:DWORD
    push    eax
    mov     eax, g_fractionalMinutes
    mov     savedMinutes, eax
    mov     g_fractionalMinutes, 0
    pop     eax
    call    FormatLatitude
    push    eax
    mov     eax, savedMinutes
    mov     g_fractionalMinutes, eax
    pop     eax
    ret
FormatLatitudeSeconds ENDP

; EAX holds a 0.32 fraction. Writes a percentage with two decimals.
; FUNCTION: NUMERIC 0x20a246e2
WriteFractionAsPercent PROC
    mov     ecx, PERCENT_SCALE
    mul     ecx
    add     eax, ecx
    adc     edx, 0
    shld    edx, eax, 8
    mov     eax, edx
    call    WriteFixed8Digits3
    ret
WriteFractionAsPercent ENDP
