; An angle is a 48-bit fraction in EDX:EAX. The remainder stays in g_angleHigh:g_angleLow.

; Write the hemisphere letter, round to 1/10000 second and store the magnitude.
; FUNCTION: NUMERIC 0x20a24977
BeginLongitude PROC
    mov     cl, BYTE PTR g_eastLetter
    or      edx, edx
    jns     EmitLongitudeLetter
    mov     cl, BYTE PTR g_westLetter
    not     eax
    not     edx
    add     eax, 1
    adc     edx, 0

EmitLongitudeLetter:
    mov     BYTE PTR [edi], cl
    inc     edi
    add     eax, LONGITUDE_ROUNDING
    adc     edx, 0
    shld    edx, eax, 10h
    shl     eax, 10h
    call    StoreAngle
    ret
BeginLongitude ENDP

; Write the hemisphere letter, round to 1/10000 second and store the magnitude.
; FUNCTION: NUMERIC 0x20a249a9
BeginLatitude PROC
    mov     cl, BYTE PTR g_northLetter
    or      edx, edx
    jns     EmitLatitudeLetter
    mov     cl, BYTE PTR g_southLetter
    neg     eax
    not     edx
    sbb     edx, -1

EmitLatitudeLetter:
    mov     BYTE PTR [edi], cl
    inc     edi
    add     eax, LATITUDE_ROUNDING
    adc     edx, 0
    shld    edx, eax, 10h
    shl     eax, 10h
    call    StoreAngle
    ret
BeginLatitude ENDP

; FUNCTION: NUMERIC 0x20a249d6
StoreAngle PROC
    mov     g_angleLow, eax
    mov     g_angleHigh, edx
    ret
StoreAngle ENDP

; The Extract procedures return the next part of the angle in EAX.
; FUNCTION: NUMERIC 0x20a249e2
ExtractDegrees PROC
    lea     ebx, g_longitudeDegree
    cmp     g_isLatitude, 0
    je      DivideDegrees
    lea     ebx, g_latitudeDegree

DivideDegrees:
    push    edi
    mov     edx, g_angleLow
    mov     edi, g_angleHigh
    shr     edi, 1
    rcr     edx, 1
    mov     ecx, 9
    jmp     DivideAngle
ExtractDegrees ENDP

; FUNCTION: NUMERIC 0x20a24a0f
ExtractMinutes PROC
    lea     ebx, g_longitudeMinute
    cmp     g_isLatitude, 0
    je      DivideSexagesimal
    lea     ebx, g_latitudeMinute

DivideSexagesimal::
    push    edi
    mov     edx, g_angleLow
    mov     edi, g_angleHigh
    add     edx, edx
    adc     edi, edi
    mov     ecx, 6
    jmp     DivideAngle
ExtractMinutes ENDP

; FUNCTION: NUMERIC 0x20a24a3c
ExtractSeconds PROC
    lea     ebx, g_longitudeSecond
    cmp     g_isLatitude, 0
    je      DivideSexagesimal
    lea     ebx, g_latitudeSecond
    jmp     DivideSexagesimal
ExtractSeconds ENDP

; FUNCTION: NUMERIC 0x20a24a53
ExtractSecondFraction PROC
    lea     ebx, g_longitudeFraction
    cmp     g_isLatitude, 0
    je      DivideFraction
    lea     ebx, g_latitudeFraction

DivideFraction:
    push    edi
    mov     edx, g_angleLow
    mov     edi, g_angleHigh
    mov     ecx, 0Eh
    jmp     DivideAngle

; Restoring division of EDI:EDX by the scale at EBX. ECX is the number of quotient
; bits. EDI of the caller is on the stack.
DivideAngle::
    xor     eax, eax

TrialSubtract:
    sub     edx, [ebx].AngleParts.lowPart
    sbb     edi, [ebx].AngleParts.highPart
    jns     AcceptBit
    add     eax, eax
    add     edx, [ebx].AngleParts.lowPart
    adc     edi, [ebx].AngleParts.highPart
    jmp     NextBit

AcceptBit:
    stc
    rcl     eax, 1

NextBit:
    dec     ecx
    je      SaveRemainder
    add     edx, edx
    adc     edi, edi
    jmp     TrialSubtract

SaveRemainder:
    mov     g_angleLow, edx
    mov     g_angleHigh, edi
    pop     edi
    ret
ExtractSecondFraction ENDP
