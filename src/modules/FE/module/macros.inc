; Macros for calls of functions with an unknown calling convention. Every such call in
; the retail assembler code has this form. Names are reconstructions.

; Aligns the stack and leaves the number of skipped bytes at its top. The constant at
; ESP - 7 puts 4 to 7 at the address that becomes the new top. The stack below ESP is
; overwritten. Retail encodes the mask with 32 bits. MASM only does that if the value
; depends on labels.
ALIGN_STACK MACRO
    LOCAL start
start:
    mov     DWORD PTR [esp-7], 04050607h
    and     esp, 0FFFFFFFCh
    sub     esp, 4
    and     DWORD PTR [esp], 7 + (start - start)
ENDM

; Removes the alignment after the called function has removed its arguments.
RESTORE_STACK MACRO
    add     esp, DWORD PTR [esp]
ENDM

; Pushes arguments from the last to the first. ADDR loads an address through EAX.
PUSH_ARGUMENTS MACRO first, rest:VARARG
    IFNB <rest>
        PUSH_ARGUMENTS rest
    ENDIF
    IFNB <first>
        IF @InStr(1, <first>, <ADDR >) EQ 1
            lea     eax, @SubStr(<first>, 6)
            push    eax
        ELSE
            push    first
        ENDIF
    ENDIF
ENDM

; Calls a member of the callback table of another module. Clobbers EAX, ECX and EDX.
CALL_LINK MACRO module, type, member
    nop
    nop
    mov     eax, ImportTable.module.link
    call    [eax].type.member
ENDM

CALL_MODULE MACRO module, type, member, arguments:VARARG
    ALIGN_STACK
    PUSH_ARGUMENTS arguments
    CALL_LINK module, type, member
    RESTORE_STACK
ENDM

CALL_API MACRO member, arguments:VARARG
    CALL_MODULE api, FS6API, member, arguments
ENDM

CALL_UTILITY MACRO member, arguments:VARARG
    CALL_MODULE utilities, UtilityLinkage, member, arguments
ENDM

; Calls a function by its name.
CALL_ALIGNED MACRO function, arguments:VARARG
    ALIGN_STACK
    PUSH_ARGUMENTS arguments
    call    function
    RESTORE_STACK
ENDM

LOCK_DATABASE MACRO
    pushad
    CALL_ALIGNED EnterCriticalSection, OFFSET g_databaseLock
    popad
ENDM

UNLOCK_DATABASE MACRO
    pushad
    CALL_ALIGNED LeaveCriticalSection, OFFSET g_databaseLock
    popad
ENDM
