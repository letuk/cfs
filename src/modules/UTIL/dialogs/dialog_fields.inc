; Fields of dialogs. A field connects a control in the parameter block of a dialog with a
; variable. The C version of the structure is in dialog_fields.h.

DialogField STRUCT
    control DD ? ; Index into the tables of handlers.
    position DD ? ; Offset of the control in the block.
    format DD ? ; FORMAT_ constants
    variable DD ?
    global DD ? ; 1: variable is an offset in GLOBAL.
DialogField ENDS

; The controls 0 to 4 start with a status word, which is zero or the error of the field.
; The controls 5 to 8 consist of the value or the text pointer alone.
DialogControl STRUCT
    status DD ?
    value DD ? ; Number or address of the text
DialogControl ENDS

; Number format of NUMERIC.DLL plus this base
FORMAT_NUMBER EQU 1000h
FORMAT_COPY EQU 2000h
; The variable is a function (control, dialog, action).
FORMAT_CALLBACK EQU 2001h
; Every kind of control has three formats, for DWORD, WORD and BYTE variables.
FORMAT_FLAG EQU 2002h
FORMAT_CHOICE EQU 2005h
FORMAT_VALUE EQU 2008h
FORMAT_CONTROL3 EQU 200bh
FORMAT_TEXT EQU 200eh
; A single bit of a variable. The mask is added to the base.
FORMAT_BYTE_BIT EQU 41100000h
FORMAT_WORD_BIT EQU 42200000h
FORMAT_DWORD_BIT EQU 44400000h

; Third argument of callbacks
ACTION_SHOW EQU 0
ACTION_STORE EQU 1
ACTION_CHECK EQU 2

RelocateFields PROTO :DWORD, :DWORD

; ESI = field, ECX = its control in the block
LOAD_CONTROL MACRO
    mov     esi, field
    mov     ecx, [esi].DialogField.position
    add     ecx, dialog
ENDM

; Call the function in EDX that handles the field. The registers of the caller other than
; ECX need no protection, the functions keep them.
CALL_FIELD MACRO action
    push    ecx
    push    action
    push    dialog
    push    [esi].DialogField.control
    call    edx
    pop     ecx
ENDM
