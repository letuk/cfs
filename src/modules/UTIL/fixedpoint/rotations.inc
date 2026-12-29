; Rotation of a point in the plane

; rotatedX = x * cosine - y * sine, rotatedY = y * cosine + x * sine
; FUNCTION: UTIL 0x20aa5af5
RotatePoint PROC x:DWORD, y:DWORD, sine:WORD, cosine:WORD, rotatedX:DWORD, rotatedY:DWORD
    pushad
    mov     eax, x
    mov     ebx, y
    movsx   ecx, cosine
    movsx   edx, sine
    push    eax
    push    edx
    imul    ecx
    TAKE_PRODUCT
    mov     edi, edx
    mov     eax, ebx
    imul    ecx
    TAKE_PRODUCT
    mov     eax, ebx
    mov     esi, edx
    pop     ecx
    imul    ecx
    TAKE_PRODUCT
    sub     edi, edx
    pop     eax
    imul    ecx
    TAKE_PRODUCT
    add     esi, edx
    mov     ebx, rotatedX
    mov     DWORD PTR [ebx], edi
    mov     ebx, rotatedY
    mov     DWORD PTR [ebx], esi
    popad
    ret
RotatePoint ENDP
