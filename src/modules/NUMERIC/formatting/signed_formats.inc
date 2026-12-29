; FMT_SIGNED_FIXED1X1
; FUNCTION: NUMERIC 0x20a243b7
FormatSignedFixed1x1 PROC
    movsx   eax, WORD PTR [ebx]
    cdq
    call    WriteSign32
    call    WriteFixed4Digits1
    ret
FormatSignedFixed1x1 ENDP

; FMT_SIGNED_FIXED2X1
; FUNCTION: NUMERIC 0x20a243c6
FormatSignedFixed2x1 PROC
    movsx   eax, WORD PTR [ebx]
    cdq
    call    WriteSign32
    call    WriteFixed4Digits2
    ret
FormatSignedFixed2x1 ENDP

; FMT_SIGNED_FIXED3X1
; FUNCTION: NUMERIC 0x20a243d5
FormatSignedFixed3x1 PROC
    movsx   eax, WORD PTR [ebx]
    cdq
    call    WriteSign32
    call    WriteFixed4Digits3
    ret
FormatSignedFixed3x1 ENDP

; FMT_SIGNED_FIXED4X1
; FUNCTION: NUMERIC 0x20a243e4
FormatSignedFixed4x1 PROC
    movsx   eax, WORD PTR [ebx]
    cdq
    call    WriteSign32
    call    WriteFixed4Digits4
    ret
FormatSignedFixed4x1 ENDP

; FMT_SIGNED_FIXED1X2
; FUNCTION: NUMERIC 0x20a243f3
FormatSignedFixed1x2 PROC
    movsx   eax, WORD PTR [ebx]
    cdq
    call    WriteSign32
    call    WriteFixed8Digits1
    ret
FormatSignedFixed1x2 ENDP

; FMT_SIGNED_FIXED2X2
; FUNCTION: NUMERIC 0x20a24402
FormatSignedFixed2x2 PROC
    movsx   eax, WORD PTR [ebx]
    cdq
    call    WriteSign32
    call    WriteFixed8Digits2
    ret
FormatSignedFixed2x2 ENDP

; FMT_SIGNED_FIXED3X2
; FUNCTION: NUMERIC 0x20a24411
FormatSignedFixed3x2 PROC
    movsx   eax, WORD PTR [ebx]
    cdq
    call    WriteSign32
    call    WriteFixed8Digits3
    ret
FormatSignedFixed3x2 ENDP

; FMT_SIGNED_FIXED1X3
; FUNCTION: NUMERIC 0x20a24420
FormatSignedFixed1x3 PROC
    movsx   eax, WORD PTR [ebx]
    cdq
    call    WriteSign32
    call    WriteFixed12Digits1
    ret
FormatSignedFixed1x3 ENDP

; FMT_SIGNED_FIXED2X3
; FUNCTION: NUMERIC 0x20a2442f
FormatSignedFixed2x3 PROC
    movsx   eax, WORD PTR [ebx]
    cdq
    call    WriteSign32
    call    WriteFixed12Digits2
    ret
FormatSignedFixed2x3 ENDP

; FMT_SIGNED_FIXED1X4
; FUNCTION: NUMERIC 0x20a2443e
FormatSignedFixed1x4 PROC
    movsx   eax, WORD PTR [ebx]
    cdq
    call    WriteSign32
    call    WriteFixed16Digits1
    ret
FormatSignedFixed1x4 ENDP
