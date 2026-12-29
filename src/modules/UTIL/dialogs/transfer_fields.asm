; Copies the fields of packed records. This is an object of its own in retail.

INCLUDE module\common.inc

; The C version of the structure is in dialog_fields.h.
FieldTransfer STRUCT
    count DD ?
    sourceType DD ? ; 0 byte, 1 word, 2 dword, 3 packed 48-bit value
    targetType DD ? ; Column of the tables below
    target DD ?
FieldTransfer ENDS

; Public for the symbols of the comparison
PUBLIC g_copyValue, g_copyByte, g_copyWord, g_copyDword, g_copyFixed48

.data
; Copy procedures by the type of the source and then of the target. The targets are byte,
; signed byte, word, signed word, dword, signed dword, 48-bit value and string.
; GLOBAL: UTIL 0x20aa81d0
g_copyValue DD g_copyByte, g_copyWord, g_copyDword, g_copyFixed48
; GLOBAL: UTIL 0x20aa81e0
g_copyByte DD CopyByte, CopyByte, CopyByteToWord, CopySignedByteToWord
    DD CopyByteToDword, CopySignedByteToDword, CopyNothing, CopyString
; GLOBAL: UTIL 0x20aa8200
g_copyWord DD CopyWordToByte, CopyWordToByte, CopyWord, CopyWord
    DD CopyWordToDword, CopySignedWordToDword, CopyNothing, CopyNothing
; GLOBAL: UTIL 0x20aa8220
g_copyDword DD CopyDwordToByte, CopyDwordToByte, CopyDwordToWord, CopyDwordToWord
    DD CopyDword, CopyDword, CopyNothing, CopyNothing
; GLOBAL: UTIL 0x20aa8240
g_copyFixed48 DD CopyNothing, CopyNothing, CopyNothing, CopyNothing
    DD CopyNothing, CopyNothing, CopyFixed48, CopyNothing

.code

; Copy consecutive values of a record. Every entry of fields has its own target.
; FUNCTION: UTIL 0x20aa36b0
TransferFields PROC USES eax ebx ecx edx esi edi, source:DWORD, fields:DWORD, count:DWORD
    mov     edi, fields
    mov     edx, source
    cmp     count, 0
    je      done

nextField:
    mov     eax, [edi].FieldTransfer.sourceType
    mov     ebx, [edi].FieldTransfer.targetType
    shl     eax, 2
    shl     ebx, 2
    add     ebx, g_copyValue[eax]
    mov     ecx, [edi].FieldTransfer.count
    or      ecx, ecx
    je      skip
    mov     eax, [edi].FieldTransfer.target

nextValue:
    call    DWORD PTR [ebx]
    dec     ecx
    jne     nextValue

skip:
    add     edi, SIZEOF FieldTransfer
    dec     count
    jne     nextField

done:
    ret
TransferFields ENDP

; The copy procedures read from EDX, write to EAX and advance both, except for CopyNothing.
; FUNCTION: UTIL 0x20aa36f7
CopyNothing PROC
    ret
CopyNothing ENDP

; FUNCTION: UTIL 0x20aa36f8
CopyByte PROC USES ebx
    mov     bl, BYTE PTR [edx]
    mov     BYTE PTR [eax], bl
    inc     eax
    inc     edx
    ret
CopyByte ENDP

; FUNCTION: UTIL 0x20aa3701
CopyByteToWord PROC USES ebx
    movzx   bx, BYTE PTR [edx]
    mov     WORD PTR [eax], bx
    add     eax, 2
    inc     edx
    ret
CopyByteToWord ENDP

; FUNCTION: UTIL 0x20aa370f
CopySignedByteToWord PROC USES ebx
    movsx   bx, BYTE PTR [edx]
    mov     WORD PTR [eax], bx
    add     eax, 2
    inc     edx
    ret
CopySignedByteToWord ENDP

; FUNCTION: UTIL 0x20aa371d
CopyByteToDword PROC USES ebx
    movzx   bx, BYTE PTR [edx]
    movzx   ebx, bx
    mov     DWORD PTR [eax], ebx
    add     eax, 4
    inc     edx
    ret
CopyByteToDword ENDP

; FUNCTION: UTIL 0x20aa372d
CopySignedByteToDword PROC USES ebx
    movsx   bx, BYTE PTR [edx]
    movsx   ebx, bx
    mov     DWORD PTR [eax], ebx
    add     eax, 4
    inc     edx
    ret
CopySignedByteToDword ENDP

; FUNCTION: UTIL 0x20aa373d
CopyString PROC USES ebx

next:
    mov     bl, BYTE PTR [edx]
    mov     BYTE PTR [eax], bl
    inc     edx
    inc     eax
    or      bl, bl
    jne     next
    ret
CopyString ENDP

; FUNCTION: UTIL 0x20aa374a
CopyWordToByte PROC USES ebx
    mov     bx, WORD PTR [edx]
    mov     BYTE PTR [eax], bl
    inc     eax
    add     edx, 2
    ret
CopyWordToByte ENDP

; FUNCTION: UTIL 0x20aa3756
CopyWord PROC USES ebx
    mov     bx, WORD PTR [edx]
    mov     WORD PTR [eax], bx
    add     eax, 2
    add     edx, 2
    ret
CopyWord ENDP

; FUNCTION: UTIL 0x20aa3765
CopyWordToDword PROC USES ebx
    movzx   ebx, WORD PTR [edx]
    mov     DWORD PTR [eax], ebx
    add     eax, 4
    add     edx, 2
    ret
CopyWordToDword ENDP

; FUNCTION: UTIL 0x20aa3773
CopySignedWordToDword PROC USES ebx
    movsx   ebx, WORD PTR [edx]
    mov     DWORD PTR [eax], ebx
    add     eax, 4
    add     edx, 2
    ret
CopySignedWordToDword ENDP

; FUNCTION: UTIL 0x20aa3781
CopyDwordToByte PROC USES ebx
    mov     ebx, DWORD PTR [edx]
    mov     BYTE PTR [eax], bl
    inc     eax
    add     edx, 4
    ret
CopyDwordToByte ENDP

; FUNCTION: UTIL 0x20aa378c
CopyDwordToWord PROC USES ebx
    mov     ebx, DWORD PTR [edx]
    mov     WORD PTR [eax], bx
    add     eax, 2
    add     edx, 4
    ret
CopyDwordToWord ENDP

; FUNCTION: UTIL 0x20aa379a
CopyDword PROC USES ebx
    mov     ebx, DWORD PTR [edx]
    mov     DWORD PTR [eax], ebx
    add     eax, 4
    add     edx, 4
    ret
CopyDword ENDP

; The packed form has no filler in front of the fraction. The target keeps its filler.
; FUNCTION: UTIL 0x20aa37a7
CopyFixed48 PROC USES ebx
    mov     bx, WORD PTR [edx]
    mov     WORD PTR [eax+2], bx
    add     edx, 2
    mov     ebx, DWORD PTR [edx]
    mov     DWORD PTR [eax+4], ebx
    add     eax, 8
    add     edx, 4
    ret
CopyFixed48 ENDP

END
