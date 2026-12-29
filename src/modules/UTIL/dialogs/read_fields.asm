; Transfer from the controls of a dialog to variables. This is an object of its own in retail.

INCLUDE module\common.inc
INCLUDE dialogs\dialog_fields.inc

; Public for the symbols of the comparison
PUBLIC g_checkedValue, g_readControls, g_storeFlag, g_storeChoice, g_storeValue
PUBLIC g_storeControl3

.data
; Receives the number when only the text is checked.
; GLOBAL: UTIL 0x20aa81b0
g_checkedValue DB 32 DUP (0)

.code

; Handlers by control
; GLOBAL: UTIL 0x20aa28d0
g_readControls DD ReadFlag, ReadChoice, ReadValueControl, ReadControl3, ReadEdit
    DD IgnoreControl5, IgnoreControl6, IgnoreControl7, IgnoreControl8

; Conversions by format
; GLOBAL: UTIL 0x20aa28f4
g_storeFlag DD StoreFlagInt, StoreFlagWord, StoreFlagByte
; GLOBAL: UTIL 0x20aa2900
g_storeChoice DD StoreChoiceInt, StoreChoiceWord, StoreChoiceByte
; GLOBAL: UTIL 0x20aa290c
g_storeValue DD StoreValueInt, StoreValueWord, StoreValueByte
; GLOBAL: UTIL 0x20aa2918
g_storeControl3 DD StoreControl3Int, StoreControl3Word, StoreControl3Byte

; Give the field to its callback if it has one. The callback reports errors itself.
; Otherwise fall through.
STORE_BY_CALLBACK MACRO
    LOCAL check, convert
    cmp     ebx, FORMAT_CALLBACK
    jne     convert
    mov     edx, [esi].DialogField.variable
    cmp     checkOnly, 1
    je      check
    CALL_FIELD ACTION_STORE
    jmp     done

check:
    CALL_FIELD ACTION_CHECK
    jmp     done

convert:
ENDM

STORE_BY_FORMAT MACRO firstFormat, conversions
    sub     ebx, firstFormat
    push    checkOnly
    push    dialog
    push    field
    call    conversions[ebx*4]
    mov     [ecx].DialogControl.status, eax
ENDM

; Store the value of the control unless the dialog is only checked. Values have no errors.
STORE_VALUE MACRO source, size
    LOCAL finish
    mov     edx, [esi].DialogField.variable
    mov     eax, 0
    cmp     checkOnly, 1
    je      finish
    mov     ebx, [ecx].DialogControl.value
    mov     size PTR [edx], source

finish:
    mov     [ecx].DialogControl.status, eax
ENDM

IGNORE_CONTROL MACRO
    mov     eax, checkOnly
    mov     eax, field
    mov     eax, dialog
    mov     eax, 0
ENDM

; Replace offsets in GLOBAL by addresses. This changes the table of the caller once.
; FUNCTION: UTIL 0x20aa2924
RelocateFields PROC USES esi edi, fields:DWORD, count:DWORD
    cmp     count, 0
    je      done
    mov     edi, ImportTable.global.state
    mov     esi, fields

next:
    cmp     [esi].DialogField.global, 1
    jne     skip
    add     [esi].DialogField.variable, edi
    mov     [esi].DialogField.global, 0

skip:
    add     esi, SIZEOF DialogField
    dec     count
    jne     next

done:
    ret
RelocateFields ENDP

; Returns 1 if a field has an error. The status word of its control has the number.
; With checkOnly the variables stay unchanged, except for single bits and plain texts.
; FUNCTION: UTIL 0x20aa2956
ReadDialogFields PROC USES ebx esi edi, fields:DWORD, count:DWORD, dialog:DWORD, checkOnly:DWORD
    LOCAL errors:DWORD

    INVOKE  RelocateFields, fields, count
    mov     errors, 0
    mov     esi, fields
    cmp     count, 0
    je      finish

next:
    mov     eax, [esi].DialogField.control
    shl     eax, 2
    mov     ebx, checkOnly
    push    checkOnly
    push    dialog
    push    esi
    call    g_readControls[eax]
    or      errors, eax
    add     esi, SIZEOF DialogField
    dec     count
    jne     next

finish:
    cmp     errors, 0
    je      valid
    mov     eax, 1
    jmp     done

valid:
    mov     eax, 0

done:
    ret
ReadDialogFields ENDP

; FUNCTION: UTIL 0x20aa29b3
ReadFlag PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD, checkOnly:DWORD
    LOAD_CONTROL
    mov     ebx, [esi].DialogField.format
    cmp     ebx, FORMAT_BYTE_BIT
    jb      notBit
    push    ecx
    push    checkOnly
    push    dialog
    push    field
    call    StoreBit
    pop     ecx
    jmp     done

notBit:
    STORE_BY_CALLBACK
    STORE_BY_FORMAT FORMAT_FLAG, g_storeFlag

done:
    ret
ReadFlag ENDP

; Set or clear one bit. The mask is what remains of the format after subtracting the base of
; its size. BSR and BSF agree if it has a single bit. Retail ignores checkOnly here.
; FUNCTION: UTIL 0x20aa2a2b
StoreBit PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD, checkOnly:DWORD
    LOAD_CONTROL
    mov     eax, checkOnly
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
    mov     edx, [esi].DialogField.variable
    cmp     [ecx].DialogControl.value, 1
    je      setDword
    not     ebx
    and     DWORD PTR [edx], ebx
    jmp     done

setDword:
    or      DWORD PTR [edx], ebx
    jmp     done

wordBit:
    cmp     eax, 16
    jae     done
    mov     edx, [esi].DialogField.variable
    cmp     [ecx].DialogControl.value, 1
    je      setWord
    not     ebx
    and     WORD PTR [edx], bx
    jmp     done

setWord:
    or      WORD PTR [edx], bx
    jmp     done

byteBit:
    cmp     eax, 8
    jae     done
    mov     edx, [esi].DialogField.variable
    cmp     [ecx].DialogControl.value, 1
    je      setByte
    not     ebx
    and     BYTE PTR [edx], bl
    jmp     done

setByte:
    or      BYTE PTR [edx], bl
    jmp     done

done:
    mov     eax, 0
    mov     [ecx].DialogControl.status, eax
    ret
StoreBit ENDP

; FUNCTION: UTIL 0x20aa2ad1
ReadChoice PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD, checkOnly:DWORD
    LOAD_CONTROL
    mov     ebx, [esi].DialogField.format
    STORE_BY_CALLBACK
    STORE_BY_FORMAT FORMAT_CHOICE, g_storeChoice

done:
    ret
ReadChoice ENDP

; FUNCTION: UTIL 0x20aa2b2f
ReadValueControl PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD, checkOnly:DWORD
    LOAD_CONTROL
    mov     ebx, [esi].DialogField.format
    STORE_BY_CALLBACK
    STORE_BY_FORMAT FORMAT_VALUE, g_storeValue

done:
    ret
ReadValueControl ENDP

; FUNCTION: UTIL 0x20aa2b8d
ReadControl3 PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD, checkOnly:DWORD
    LOAD_CONTROL
    mov     ebx, [esi].DialogField.format
    STORE_BY_CALLBACK
    STORE_BY_FORMAT FORMAT_CONTROL3, g_storeControl3

done:
    ret
ReadControl3 ENDP

; Edit controls hold text. NUMERIC.DLL parses numbers and returns the error for the status.
; FUNCTION: UTIL 0x20aa2beb
ReadEdit PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD, checkOnly:DWORD
    LOAD_CONTROL
    mov     ebx, [esi].DialogField.format
    mov     edx, [esi].DialogField.variable
    cmp     ebx, FORMAT_TEXT
    je      copyText
    cmp     ebx, FORMAT_CALLBACK
    jne     parseNumber
    cmp     checkOnly, 1
    je      check
    CALL_FIELD ACTION_STORE
    jmp     done

check:
    CALL_FIELD ACTION_CHECK
    jmp     done

copyText:
    ; Retail stores the text even if the dialog is only checked.
    push    ecx
    CALL_API string_copy, edx, [ecx].DialogControl.value
    pop     ecx
    mov     [ecx].DialogControl.status, 0
    mov     eax, 0
    jmp     done

parseNumber:
    sub     ebx, FORMAT_NUMBER
    cmp     checkOnly, 0
    je      parse
    mov     edx, OFFSET g_checkedValue

parse:
    push    ecx
    CALL_MODULE numeric, NumericLinkage, parseValue, [ecx].DialogControl.value, ebx, edx
    pop     ecx
    mov     [ecx].DialogControl.status, eax

done:
    ret
ReadEdit ENDP

; Without reference in retail.
; FUNCTION: UTIL 0x20aa2cb0
UnusedReadStub PROC
    ret
UnusedReadStub ENDP

; The controls 5 to 8 only show values.
; FUNCTION: UTIL 0x20aa2cb1
IgnoreControl5 PROC USES ecx esi, field:DWORD, dialog:DWORD, checkOnly:DWORD
    IGNORE_CONTROL
    ret
IgnoreControl5 ENDP

; FUNCTION: UTIL 0x20aa2cca
IgnoreControl6 PROC USES ecx esi, field:DWORD, dialog:DWORD, checkOnly:DWORD
    IGNORE_CONTROL
    ret
IgnoreControl6 ENDP

; FUNCTION: UTIL 0x20aa2ce3
IgnoreControl7 PROC USES ecx esi, field:DWORD, dialog:DWORD, checkOnly:DWORD
    IGNORE_CONTROL
    ret
IgnoreControl7 ENDP

; FUNCTION: UTIL 0x20aa2cfc
IgnoreControl8 PROC USES ecx esi, field:DWORD, dialog:DWORD, checkOnly:DWORD
    IGNORE_CONTROL
    ret
IgnoreControl8 ENDP

; FUNCTION: UTIL 0x20aa2d15
StoreFlagInt PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD, checkOnly:DWORD
    LOAD_CONTROL
    STORE_VALUE ebx, DWORD
    ret
StoreFlagInt ENDP

; FUNCTION: UTIL 0x20aa2d42
StoreFlagWord PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD, checkOnly:DWORD
    LOAD_CONTROL
    STORE_VALUE bx, WORD
    ret
StoreFlagWord ENDP

; FUNCTION: UTIL 0x20aa2d70
StoreFlagByte PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD, checkOnly:DWORD
    LOAD_CONTROL
    STORE_VALUE bl, BYTE
    ret
StoreFlagByte ENDP

; FUNCTION: UTIL 0x20aa2d9d
StoreChoiceInt PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD, checkOnly:DWORD
    LOAD_CONTROL
    STORE_VALUE ebx, DWORD
    ret
StoreChoiceInt ENDP

; FUNCTION: UTIL 0x20aa2dca
StoreChoiceWord PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD, checkOnly:DWORD
    LOAD_CONTROL
    STORE_VALUE bx, WORD
    ret
StoreChoiceWord ENDP

; FUNCTION: UTIL 0x20aa2df8
StoreChoiceByte PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD, checkOnly:DWORD
    LOAD_CONTROL
    STORE_VALUE bl, BYTE
    ret
StoreChoiceByte ENDP

; FUNCTION: UTIL 0x20aa2e25
StoreValueInt PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD, checkOnly:DWORD
    LOAD_CONTROL
    mov     eax, [esi].DialogField.format
    STORE_VALUE ebx, DWORD
    ret
StoreValueInt ENDP

; FUNCTION: UTIL 0x20aa2e55
StoreValueWord PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD, checkOnly:DWORD
    LOAD_CONTROL
    mov     eax, [esi].DialogField.format
    STORE_VALUE bx, WORD
    ret
StoreValueWord ENDP

; FUNCTION: UTIL 0x20aa2e86
StoreValueByte PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD, checkOnly:DWORD
    LOAD_CONTROL
    mov     eax, [esi].DialogField.format
    STORE_VALUE bl, BYTE
    ret
StoreValueByte ENDP

; FUNCTION: UTIL 0x20aa2eb6
StoreControl3Int PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD, checkOnly:DWORD
    LOAD_CONTROL
    mov     eax, [esi].DialogField.format
    STORE_VALUE ebx, DWORD
    ret
StoreControl3Int ENDP

; FUNCTION: UTIL 0x20aa2ee6
StoreControl3Word PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD, checkOnly:DWORD
    LOAD_CONTROL
    mov     eax, [esi].DialogField.format
    STORE_VALUE bx, WORD
    ret
StoreControl3Word ENDP

; FUNCTION: UTIL 0x20aa2f17
StoreControl3Byte PROC USES ebx ecx edx esi, field:DWORD, dialog:DWORD, checkOnly:DWORD
    LOAD_CONTROL
    mov     eax, [esi].DialogField.format
    STORE_VALUE bl, BYTE
    ret
StoreControl3Byte ENDP

END
