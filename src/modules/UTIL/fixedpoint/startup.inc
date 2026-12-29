; Startup of the module

; FUNCTION: UTIL 0x20aa5860
ModuleInit PROC
    CALL_API application_time_get
    mov     g_randomSeed, eax
    call    InitializeRandomFraction
    call    InitializeChecksum
    ret
ModuleInit ENDP

; FUNCTION: UTIL 0x20aa5892
ModuleDeinit PROC
    ret
ModuleDeinit ENDP
