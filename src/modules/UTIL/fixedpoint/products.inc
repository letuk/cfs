; Products, quotients and rotations. Factors have 15 fraction bits.

; Multiply a 48-bit number by a factor. The product has 32 fraction bits.
; FUNCTION: UTIL 0x20aa5893
MultiplyFixed48 PROC USES eax ebx ecx edx esi edi, value:DWORD, factor:WORD, product:DWORD
    mov     ebx, value
    LOAD_FIXED48 [ebx].FIXED48
    movsx   ecx, factor

    ; Multiply the magnitudes. The sign bit of ESI is the sign of the product.
    mov     esi, edx
    xor     esi, ecx
    or      ecx, ecx
    jns     factorPositive
    neg     ecx

factorPositive:
    or      edx, edx
    jns     valuePositive
    neg     eax
    not     edx
    sbb     edx, -1

valuePositive:
    push    edx
    mul     ecx
    mov     edi, eax
    mov     ebx, edx
    pop     eax
    mul     ecx
    add     eax, ebx
    mov     edx, edi
    add     edx, edx
    adc     eax, eax
    or      esi, esi
    jns     store
    neg     edx
    not     eax
    sbb     eax, -1

store:
    mov     ebx, product
    mov     [ebx].FIXED64.lowPart, edx
    mov     [ebx].FIXED64.highPart, eax
    ret
MultiplyFixed48 ENDP

; Length of a vector
; FUNCTION: UTIL 0x20aa58f5
VectorLength PROC USES ebx, x:WORD, y:WORD
    movsx   eax, x
    imul    eax
    mov     ebx, eax
    movsx   eax, y
    imul    eax
    add     eax, ebx
    je      done
    INVOKE  SquareRoot32, eax

done:
    ret
VectorLength ENDP
