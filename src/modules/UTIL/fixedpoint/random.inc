; Linear congruential generator

RANDOM_MULTIPLIER EQU 2416
RANDOM_INCREMENT EQU 374441
RANDOM_MODULUS EQU 1771875

; Returns a number below RANDOM_MODULUS.
; FUNCTION: UTIL 0x20aa6295
Random PROC USES edx ebx
    mov     eax, g_randomSeed
    mov     edx, RANDOM_MULTIPLIER
    mul     edx
    add     eax, RANDOM_INCREMENT
    adc     edx, 0
    mov     ebx, RANDOM_MODULUS
    div     ebx
    mov     eax, edx
    mov     g_randomSeed, eax
    ret
Random ENDP

; 32 bits from the lower words of two numbers
; FUNCTION: UTIL 0x20aa62bc
Random32 PROC USES edx
    call    Random
    mov     dx, ax
    shl     edx, 10h
    call    Random
    mov     dx, ax
    mov     eax, edx
    ret
Random32 ENDP
