; Conversion between longitudes and meters along a circle of latitude

; ESI = circumference in meters at the latitude in EBX. Keeps the other registers.
GET_CIRCUMFERENCE MACRO
    LOCAL northern
    push    eax
    push    ebx
    push    edx
    push    edi
    mov     esi, [ebx].FIXED48.whole
    shrd    eax, esi, 10h
    sar     esi, 10h
    mov     ax, [ebx].FIXED48.fraction
    or      esi, esi
    jns     northern
    neg     eax
    not     esi
    sbb     esi, -1

northern:
    ; ESI = offset of the entry, EAX = position between it and the next one
    mov     edi, esi
    and     esi, NOT 1
    add     esi, esi
    sar     edi, 1
    rcr     eax, 1
    mov     ebx, g_longitudeScale[esi]
    sub     ebx, g_longitudeScale[esi+4]
    mul     ebx
    add     eax, eax
    adc     edx, 0
    mov     esi, g_longitudeScale[esi]
    sub     esi, edx
    pop     edi
    pop     edx
    pop     ebx
    pop     eax
ENDM

; Store EDX:EAX as 48-bit number.
STORE_FIXED48 MACRO target
    mov     ebx, target
    mov     [ebx].FIXED48.fraction, ax
    shld    edx, eax, 10h
    mov     [ebx].FIXED48.whole, edx
ENDM

; FUNCTION: UTIL 0x20aa5ce9
MetersToLongitude PROC USES eax ebx ecx edx esi, meters:DWORD, latitude:DWORD, longitude:DWORD
    mov     ebx, meters
    mov     edx, [ebx].FIXED48.whole
    mov     ax, [ebx].FIXED48.fraction
    shl     eax, 10h
    mov     ebx, latitude
    GET_CIRCUMFERENCE
    or      edx, edx
    jns     positive
    not     edx
    neg     eax
    sbb     edx, -1
    mov     ebx, esi
    div     ebx
    mov     ecx, eax
    xor     eax, eax
    div     ebx
    xor     ax, ax
    not     ecx
    neg     eax
    sbb     edx, -1 ; Retail defect: the borrow belongs to ECX.
    shrd    eax, ecx, 10h
    shld    edx, ecx, 10h
    STORE_FIXED48 longitude
    ret

positive:
    mov     ebx, esi
    div     ebx
    mov     ecx, eax
    xor     eax, eax
    div     ebx
    shrd    eax, ecx, 10h
    shld    edx, ecx, 10h
    STORE_FIXED48 longitude
    ret
MetersToLongitude ENDP

; The same for a signed 32-bit distance with 16 fraction bits
; FUNCTION: UTIL 0x20aa5daf
ShortMetersToLongitude PROC USES eax ebx edx, meters:DWORD, latitude:DWORD, longitude:DWORD
    LOCAL distance:FIXED48

    mov     ebx, meters
    mov     eax, DWORD PTR [ebx]
    cdq
    shld    edx, eax, 10h
    mov     distance.fraction, ax
    mov     distance.whole, edx
    INVOKE  MetersToLongitude, ADDR distance, latitude, longitude
    ret
ShortMetersToLongitude ENDP

; FUNCTION: UTIL 0x20aa5ddf
LongitudeToMeters PROC USES eax ecx ebx edx edi esi, longitude:DWORD, latitude:DWORD, meters:DWORD
    mov     ebx, longitude
    mov     ecx, [ebx].FIXED48.whole
    shrd    edi, ecx, 10h
    sar     ecx, 10h
    mov     di, [ebx].FIXED48.fraction
    mov     ebx, latitude
    or      ecx, ecx
    jns     positive
    not     ecx
    neg     edi
    sbb     ecx, -1
    GET_CIRCUMFERENCE
    mov     eax, edi
    mul     esi
    mov     eax, ecx
    mov     ecx, edx
    xchg    esi, eax
    mul     esi
    add     eax, ecx
    adc     edx, 0
    not     edx
    neg     eax
    sbb     edx, -1
    STORE_FIXED48 meters
    ret

positive:
    mov     eax, [ebx].FIXED48.whole
    GET_CIRCUMFERENCE
    mov     eax, edi
    mul     esi
    mov     eax, ecx
    mov     ecx, edx
    mul     esi
    add     eax, ecx
    adc     edx, 0
    STORE_FIXED48 meters
    ret
LongitudeToMeters ENDP
