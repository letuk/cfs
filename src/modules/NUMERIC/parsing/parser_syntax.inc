; Validate unsigned integer input, then advance the cursor and write signed 48.16. EAX returns status.
; FUNCTION: NUMERIC 0x20a23a45
ParseUnsignedInteger PROC USES esi, cursor:DWORD, result:DWORD
    mov     esi, cursor
    mov     esi, DWORD PTR [esi]
    ValidateText CheckNumberSyntax
    ValidateText RejectDecimalPoint
    ValidateText RejectMinus
    push    result
    push    cursor
    call    ParseDecimal
    cmp     eax, PARSE_OK
    jne     done

done:
    ret
ParseUnsignedInteger ENDP

; Validate signed integer input, then advance the cursor and write signed 48.16. EAX returns status.
; FUNCTION: NUMERIC 0x20a23a84
ParseSignedInteger PROC USES esi, cursor:DWORD, result:DWORD
    mov     esi, cursor
    mov     esi, DWORD PTR [esi]
    ValidateText CheckNumberSyntax
    ValidateText RejectDecimalPoint
    push    result
    push    cursor
    call    ParseDecimal
    cmp     eax, PARSE_OK
    jne     done

done:
    ret
ParseSignedInteger ENDP

; Validate unsigned decimal input, then advance the cursor and write signed 48.16. EAX returns status.
; FUNCTION: NUMERIC 0x20a23ab8
ParseUnsignedDecimal PROC USES esi, cursor:DWORD, result:DWORD
    mov     esi, cursor
    mov     esi, DWORD PTR [esi]
    ValidateText CheckNumberSyntax
    ValidateText RejectMinus
    push    result
    push    cursor
    call    ParseDecimal
    cmp     eax, PARSE_OK
    jne     done

done:
    ret
ParseUnsignedDecimal ENDP

; Validate signed decimal input, then advance the cursor and write signed 48.16. EAX returns status.
; FUNCTION: NUMERIC 0x20a23aec
ParseSignedDecimal PROC USES esi, cursor:DWORD, result:DWORD
    mov     esi, cursor
    mov     esi, DWORD PTR [esi]
    ValidateText CheckNumberSyntax
    push    result
    push    cursor
    call    ParseDecimal
    cmp     eax, PARSE_OK
    jne     done

done:
    ret
ParseSignedDecimal ENDP

; Check signs, decimal point and spacing before the format-specific restrictions. EAX returns the first error.
; FUNCTION: NUMERIC 0x20a23b15
CheckNumberSyntax PROC USES esi, text:DWORD
    LOCAL sawSign:DWORD, unusedPlusFlag:DWORD, sawPoint:DWORD, sawDigit:DWORD, trailingSpace:DWORD

    mov     sawSign, 0
    mov     unusedPlusFlag, 0
    mov     sawPoint, 0
    mov     sawDigit, 0
    mov     trailingSpace, 0
    mov     esi, text

nextCharacter:
    mov     al, BYTE PTR [esi]
    inc     esi
    or      al, al
    je      NEAR PTR endOfText
    cmp     al, '9'
    ja      invalid
    cmp     al, '0'
    jb      checkPunctuation
    cmp     trailingSpace, 1
    je      invalid
    mov     sawDigit, 1
    jmp     nextCharacter

checkPunctuation:
    cmp     al, '-'
    je      minusSign
    cmp     al, '+'
    je      plusSign
    cmp     al, BYTE PTR g_decimalPoint
    je      decimalPoint
    cmp     al, ' '
    je      blank
    cmp     al, TAB_CHAR
    je      blank

invalid:
    mov     eax, ERR_CHARACTER
    jmp     done

blank:
    cmp     sawDigit, 1
    jne     nextCharacter
    mov     trailingSpace, 1
    jmp     nextCharacter

minusSign:
    ; Retail tests a flag that is never set. Repeated minus signs and a plus followed by a minus pass.
    cmp     unusedPlusFlag, 1
    je      misplaced
    cmp     sawDigit, 1
    je      misplaced
    mov     sawSign, 1
    jmp     nextCharacter

plusSign:
    cmp     sawSign, 1
    je      misplaced
    cmp     sawDigit, 1
    je      misplaced
    mov     sawSign, 1
    jmp     nextCharacter

decimalPoint:
    cmp     sawPoint, 1
    je      misplaced
    mov     sawPoint, 1
    jmp     NEAR PTR nextCharacter

misplaced:
    mov     eax, ERR_MISPLACED
    jmp     done

endOfText:
    cmp     sawDigit, 1
    je      valid
    mov     eax, ERR_NO_DIGITS
    jmp     done

valid:
    mov     eax, PARSE_OK

done:
    ret
CheckNumberSyntax ENDP

; EAX reports a decimal point in integer input.
; FUNCTION: NUMERIC 0x20a23bec
RejectDecimalPoint PROC USES esi, text:DWORD
    mov     esi, text

nextCharacter:
    mov     al, BYTE PTR [esi]
    inc     esi
    or      al, al
    je      valid
    cmp     al, BYTE PTR g_decimalPoint
    jne     nextCharacter
    mov     eax, ERR_DECIMAL_POINT
    jmp     done

valid:
    mov     eax, PARSE_OK

done:
    ret
RejectDecimalPoint ENDP

; EAX reports a minus sign anywhere in unsigned input.
; FUNCTION: NUMERIC 0x20a23c13
RejectMinus PROC USES esi, text:DWORD
    mov     esi, text

nextCharacter:
    mov     al, BYTE PTR [esi]
    inc     esi
    or      al, al
    je      valid
    cmp     al, '-'
    jne     nextCharacter
    mov     eax, ERR_MINUS_OR_SYMBOL
    jmp     done

valid:
    mov     eax, PARSE_OK

done:
    ret
RejectMinus ENDP

; EAX reports an invalid character for anything outside 0 through 7, including spaces.
; FUNCTION: NUMERIC 0x20a23c36
CheckOctalDigits PROC USES esi, text:DWORD
    mov     esi, text

nextCharacter:
    mov     al, BYTE PTR [esi]
    inc     esi
    or      al, al
    je      valid
    cmp     al, '0'
    jb      invalid
    cmp     al, '7'
    ja      invalid
    jmp     nextCharacter

valid:
    mov     eax, PARSE_OK
    jmp     done

invalid:
    mov     eax, ERR_CHARACTER

done:
    ret
CheckOctalDigits ENDP
