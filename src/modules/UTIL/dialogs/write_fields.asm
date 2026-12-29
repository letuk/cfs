; Transfer from variables to the controls of a dialog. This is an object of its own in retail.

INCLUDE module\common.inc
INCLUDE dialogs\dialog_fields.inc

; Public for the symbols of the comparison
PUBLIC g_writeControls, g_showFlag, g_showChoice, g_showValue, g_showControl3

.code

; Handlers by control
; GLOBAL: UTIL 0x20aa2f50
g_writeControls DD WriteFlag, WriteChoice, WriteValueControl, WriteControl3, WriteEdit
    DD WriteBareFlag, WriteBareChoice, WriteBareInt, WriteText

; Conversions by format
; GLOBAL: UTIL 0x20aa2f74
g_showFlag DD ShowFlagInt, ShowFlagWord, ShowFlagByte
; GLOBAL: UTIL 0x20aa2f80
g_showChoice DD ShowChoiceInt, ShowChoiceWord, ShowChoiceByte
; GLOBAL: UTIL 0x20aa2f8c
g_showValue DD ShowValueInt, ShowValueWord, ShowValueByte
; GLOBAL: UTIL 0x20aa2f98
g_showControl3 DD ShowControl3Int, ShowControl3Word, ShowControl3Byte

; Show the field with its callback or with the conversion of its format and clear the
; status. The two instructions for the address of the variable are unreachable.
SHOW_FIELD MACRO firstFormat, conversions
    LOCAL convert, finish
    cmp     ebx, FORMAT_CALLBACK
    jne     convert
    mov     edx, [esi].DialogField.variable
    CALL_FIELD ACTION_SHOW
    jmp     finish

convert:
    sub     ebx, firstFormat
    push    ecx
    push    dialog
    push    field
    call    conversions[ebx*4]
    pop     ecx
    jmp     finish
    mov     eax, [esi].DialogField.variable
    mov     [ecx].DialogControl.value, eax

finish:
ENDM

SHOW_VALUE MACRO load, size
    mov     edx, [esi].DialogField.variable
    load    ebx, size PTR [edx]
    mov     [ecx].DialogControl.value, ebx
    mov     [ecx].DialogControl.status, 0
ENDM

; Set the control to the state of one bit. EBX is the mask and part the register with the
; size of the variable.
SHOW_BIT MACRO target, part, size
    LOCAL isSet
    mov     edx, [esi].DialogField.variable
    and     part, size PTR [edx]
    jne     isSet
    mov     target, 0
    jmp     finish

isSet:
    mov     target, 1
ENDM

; Copy a DWORD, its address or let the callback do it. Unlike CALL_FIELD this does not
; keep ECX.
SHOW_BARE_VALUE MACRO
    LOCAL callback, address
    cmp     ebx, FORMAT_CALLBACK
    je      callback
    cmp     ebx, FORMAT_COPY
    je      address
    mov     eax, [edx]
    mov     DWORD PTR [ecx], eax
    jmp     done

callback:
    push    ACTION_SHOW
    push    dialog
    push    [esi].DialogField.control
    call    edx
    jmp     done

address:
    mov     DWORD PTR [ecx], edx
ENDM

; FUNCTION: UTIL 0x20aa2fa4
WriteDialogFields PROC USES ebx esi edi, fields:DWORD, count:DWORD, dialog:DWORD
    INVOKE  RelocateFields, fields, count
    mov     esi, fields
    cmp     count, 0
    je      done

next:
    mov     eax, [esi].DialogField.control
    push    dialog
    push    esi
    call    g_writeControls[eax*4]
    add     esi, SIZEOF DialogField
    dec     count
    jne     next

done:
    ret
WriteDialogFields ENDP

; Without reference in retail.
; FUNCTION: UTIL 0x20aa2fda
UnusedWriteStub PROC field:DWORD, dialog:DWORD
    mov     eax, field
    mov     eax, dialog
    ret
UnusedWriteStub ENDP

; FUNCTION: UTIL 0x20aa2fe7
WriteFlag PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD
    LOAD_CONTROL
    mov     ebx, [esi].DialogField.format
    cmp     ebx, FORMAT_BYTE_BIT
    jb      notBit
    push    ecx
    push    dialog
    push    field
    call    ShowBit
    pop     ecx
    jmp     done

notBit:
    SHOW_FIELD FORMAT_FLAG, g_showFlag

done:
    mov     esi, field
    mov     [ecx].DialogControl.status, 0
    ret
WriteFlag ENDP

; See StoreBit in read_fields.asm for the mask. The status is the remaining EAX if the mask
; is not a single bit.
; FUNCTION: UTIL 0x20aa3057
ShowBit PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD
    LOAD_CONTROL
    mov     ebx, [esi].DialogField.format
    sub     ebx, FORMAT_BYTE_BIT
    bsr     eax, ebx
    je      done
    bsf     edx, ebx
    cmp     edx, eax
    je      byteBit

    mov     ebx, [esi].DialogField.format
    sub     ebx, FORMAT_WORD_BIT
    bsr     eax, ebx
    je      done
    bsf     edx, ebx
    cmp     edx, eax
    je      wordBit

    mov     ebx, [esi].DialogField.format
    sub     ebx, FORMAT_DWORD_BIT
    bsr     eax, ebx
    je      done
    bsf     edx, ebx
    cmp     edx, eax
    jne     done
    SHOW_BIT [ecx].DialogControl.value, ebx, DWORD
    jmp     finish

wordBit:
    cmp     eax, 16
    jae     done
    SHOW_BIT [ecx].DialogControl.value, bx, WORD
    jmp     finish

byteBit:
    cmp     eax, 8
    jae     done
    SHOW_BIT [ecx].DialogControl.value, bl, BYTE

finish:
    mov     eax, 0
    jmp     done

done:
    mov     [ecx].DialogControl.status, eax
    ret
ShowBit ENDP

; FUNCTION: UTIL 0x20aa310f
WriteChoice PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD
    LOAD_CONTROL
    mov     ebx, [esi].DialogField.format
    SHOW_FIELD FORMAT_CHOICE, g_showChoice
    mov     esi, field
    mov     [ecx].DialogControl.status, 0
    ret
WriteChoice ENDP

; FUNCTION: UTIL 0x20aa3168
WriteValueControl PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD
    LOAD_CONTROL
    mov     ebx, [esi].DialogField.format
    SHOW_FIELD FORMAT_VALUE, g_showValue
    mov     esi, field
    mov     [ecx].DialogControl.status, 0
    ret
WriteValueControl ENDP

; FUNCTION: UTIL 0x20aa31c1
WriteControl3 PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD
    LOAD_CONTROL
    mov     ebx, [esi].DialogField.format
    SHOW_FIELD FORMAT_CONTROL3, g_showControl3
    mov     esi, field
    mov     [ecx].DialogControl.status, 0
    ret
WriteControl3 ENDP

; Write text into the buffer of an edit control.
; FUNCTION: UTIL 0x20aa321a
WriteEdit PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD
    LOAD_CONTROL
    mov     ebx, [esi].DialogField.format
    mov     edx, [esi].DialogField.variable
    cmp     ebx, FORMAT_TEXT
    je      copyText
    cmp     ebx, FORMAT_CALLBACK
    jne     formatNumber
    CALL_FIELD ACTION_SHOW
    jmp     done

copyText:
    push    ecx
    CALL_API string_copy, [ecx].DialogControl.value, edx
    pop     ecx
    jmp     done

formatNumber:
    sub     ebx, FORMAT_NUMBER
    push    ecx
    CALL_MODULE numeric, NumericLinkage, formatValue, edx, ebx, [ecx].DialogControl.value
    pop     ecx

done:
    mov     esi, field
    mov     [ecx].DialogControl.status, 0
    ret
WriteEdit ENDP

; The controls 5 to 8 have no status word. ECX points to the value itself.
; FUNCTION: UTIL 0x20aa32ba
WriteBareFlag PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD
    LOAD_CONTROL
    mov     ebx, [esi].DialogField.format
    mov     edx, [esi].DialogField.variable
    cmp     ebx, FORMAT_BYTE_BIT
    jb      notBit
    push    ecx
    push    dialog
    push    field
    call    ShowBareBit
    pop     ecx
    jmp     done

notBit:
    SHOW_BARE_VALUE

done:
    ret
WriteBareFlag ENDP

; FUNCTION: UTIL 0x20aa3312
WriteBareChoice PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD
    LOAD_CONTROL
    mov     ebx, [esi].DialogField.format
    mov     edx, [esi].DialogField.variable
    SHOW_BARE_VALUE

done:
    ret
WriteBareChoice ENDP

; FUNCTION: UTIL 0x20aa3353
WriteBareInt PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD
    LOAD_CONTROL
    mov     ebx, [esi].DialogField.format
    mov     edx, [esi].DialogField.variable
    SHOW_BARE_VALUE

done:
    ret
WriteBareInt ENDP

; ECX points to the address of a text buffer.
; FUNCTION: UTIL 0x20aa3394
WriteText PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD
    LOAD_CONTROL
    mov     ebx, [esi].DialogField.format
    mov     edx, [esi].DialogField.variable
    cmp     ebx, FORMAT_CALLBACK
    je      callback
    cmp     ebx, FORMAT_COPY
    je      copyText
    sub     ebx, FORMAT_NUMBER
    CALL_MODULE numeric, NumericLinkage, formatValue, edx, ebx, DWORD PTR [ecx]
    jmp     done

callback:
    push    ACTION_SHOW
    push    dialog
    push    [esi].DialogField.control
    call    edx
    jmp     done

copyText:
    CALL_API string_copy, DWORD PTR [ecx], edx

done:
    ret
WriteText ENDP

; FUNCTION: UTIL 0x20aa3423
ShowBareBit PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD
    LOAD_CONTROL
    mov     ebx, [esi].DialogField.format
    sub     ebx, FORMAT_BYTE_BIT
    bsr     eax, ebx
    je      done
    bsf     edx, ebx
    cmp     edx, eax
    je      byteBit

    mov     ebx, [esi].DialogField.format
    sub     ebx, FORMAT_WORD_BIT
    bsr     eax, ebx
    je      done
    bsf     edx, ebx
    cmp     edx, eax
    je      wordBit

    mov     ebx, [esi].DialogField.format
    sub     ebx, FORMAT_DWORD_BIT
    bsr     eax, ebx
    je      done
    bsf     edx, ebx
    cmp     edx, eax
    jne     done
    SHOW_BIT DWORD PTR [ecx], ebx, DWORD
    jmp     finish

wordBit:
    cmp     eax, 16
    jae     done
    SHOW_BIT DWORD PTR [ecx], bx, WORD
    jmp     finish

byteBit:
    cmp     eax, 8
    jae     done
    SHOW_BIT DWORD PTR [ecx], bl, BYTE

finish:
    mov     eax, 0
    jmp     done

done:
    ret
ShowBareBit ENDP

; FUNCTION: UTIL 0x20aa34d3
ShowFlagInt PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD
    LOAD_CONTROL
    SHOW_VALUE mov, DWORD
    ret
ShowFlagInt ENDP

; FUNCTION: UTIL 0x20aa34f9
ShowFlagWord PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD
    LOAD_CONTROL
    SHOW_VALUE movzx, WORD
    ret
ShowFlagWord ENDP

; FUNCTION: UTIL 0x20aa3520
ShowFlagByte PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD
    LOAD_CONTROL
    SHOW_VALUE movzx, BYTE
    ret
ShowFlagByte ENDP

; FUNCTION: UTIL 0x20aa3547
ShowChoiceInt PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD
    LOAD_CONTROL
    SHOW_VALUE mov, DWORD
    ret
ShowChoiceInt ENDP

; FUNCTION: UTIL 0x20aa356d
ShowChoiceWord PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD
    LOAD_CONTROL
    SHOW_VALUE movzx, WORD
    ret
ShowChoiceWord ENDP

; FUNCTION: UTIL 0x20aa3594
ShowChoiceByte PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD
    LOAD_CONTROL
    SHOW_VALUE movzx, BYTE
    ret
ShowChoiceByte ENDP

; FUNCTION: UTIL 0x20aa35bb
ShowValueInt PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD
    LOAD_CONTROL
    SHOW_VALUE mov, DWORD
    ret
ShowValueInt ENDP

; FUNCTION: UTIL 0x20aa35e1
ShowValueWord PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD
    LOAD_CONTROL
    SHOW_VALUE movzx, WORD
    ret
ShowValueWord ENDP

; FUNCTION: UTIL 0x20aa3608
ShowValueByte PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD
    LOAD_CONTROL
    SHOW_VALUE movzx, BYTE
    ret
ShowValueByte ENDP

; FUNCTION: UTIL 0x20aa362f
ShowControl3Int PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD
    LOAD_CONTROL
    SHOW_VALUE mov, DWORD
    ret
ShowControl3Int ENDP

; FUNCTION: UTIL 0x20aa3655
ShowControl3Word PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD
    LOAD_CONTROL
    SHOW_VALUE movzx, WORD
    ret
ShowControl3Word ENDP

; FUNCTION: UTIL 0x20aa367c
ShowControl3Byte PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD
    LOAD_CONTROL
    SHOW_VALUE movzx, BYTE
    ret
ShowControl3Byte ENDP

END
