; Decompression of texture files. This is an object of its own in retail.

INCLUDE module\common.inc

; Each 9-bit code selects a string. Every second code joins the last pair
; in the dictionary. Runs of pixels can span several strings.

PUBLIC s_file, s_output, s_bytesRead, s_filePosition, s_input, s_bitsLeft, s_bytesLeft
PUBLIC s_buffer, s_strings, s_lastString, s_firstCode, s_unknown2f46, s_unknown2f4f
PUBLIC s_runState, s_runLength

.data
; GLOBAL: FE 0x20741e20
s_file DD 0
; GLOBAL: FE 0x20741e24
s_output DD 0
    DB 2 DUP (0) ; not referenced
; GLOBAL: FE 0x20741e2a
s_bytesRead DD 0
; GLOBAL: FE 0x20741e2e
s_filePosition DD 0
; GLOBAL: FE 0x20741e32
s_input DD OFFSET s_buffer
; Unused bits of the byte at s_input.
; GLOBAL: FE 0x20741e36
s_bitsLeft DD 8
; GLOBAL: FE 0x20741e3a
s_bytesLeft DD 0
; Up to two bytes of the previous block precede the next one.
; GLOBAL: FE 0x20741e3e
s_buffer DB (BUFFER_SIZE + 2) DUP (0)
; GLOBAL: FE 0x20741f40
s_strings TextureString CODE_COUNT DUP (<>)
; GLOBAL: FE 0x20742f40
s_lastString DW LITERAL_COUNT - 1
; First code of a pair, -1 before it.
; GLOBAL: FE 0x20742f42
s_firstCode DD -1
; Cleared with the strings and not used otherwise.
; GLOBAL: FE 0x20742f46
s_unknown2f46 DB 0
    DB 8 DUP (0) ; not referenced
; GLOBAL: FE 0x20742f4f
s_unknown2f4f DB 0
; GLOBAL: FE 0x20742f50
s_runState DB RUN_CONTROL
; GLOBAL: FE 0x20742f51
s_runLength DB 0

.code

; Decompresses the texture at the current position of the file. The result points
; behind the last pixel.
; FUNCTION: FE 0x20736820
DecompressTexture PROC USES ebx esi edi, pixels:DWORD, file:DWORD
    mov     eax, pixels
    mov     s_output, eax
    mov     eax, file
    mov     s_file, eax
    mov     s_bytesLeft, 0
    mov     s_bitsLeft, 8
    call    InitializeTextureStrings
    mov     s_runState, RUN_CONTROL
    call    ExpandTexture

    ; Seek back over bytes belonging to the next texture.
    mov     ecx, s_bytesLeft
    or      ecx, ecx
    je      done
    CALL_API file_position_get, s_file, OFFSET s_filePosition
    mov     edx, s_filePosition
    sub     edx, s_bytesLeft
    CALL_API file_position_set, s_file, edx, POSITION_BEGINNING

done:
    mov     eax, s_output
    ret
DecompressTexture ENDP

; An undefined string of length 0, possible in a damaged file, runs through 2^32
; bytes as in retail.
; Uses the stream and output pointers in memory. Advances s_output and returns
; EAX = -1 with carry clear after the final comparison.
; FUNCTION: FE 0x207368db
ExpandTexture PROC

nextString:
    call    NextTextureString
    cmp     eax, -1
    je      returnTextureString
    mov     edi, s_output
    mov     esi, eax
    lodsb

    ; Both length tests fall through to the same loop.
    cmp     al, MAX_STRING + 1
    jae     startString
    or      al, al
    jne     startString

startString:
    xor     ecx, ecx
    mov     cl, al

nextByte:
    lodsb
    cmp     s_runState, RUN_LITERAL
    je      literalByte
    ja      repeatByte

    ; Bit 7 selects a repeated pixel. The low seven bits give the count.
    mov     ah, al
    and     ah, RUN_LENGTH_MASK
    mov     s_runLength, ah
    mov     s_runState, RUN_LITERAL
    cmp     al, ah
    jne     continueString
    inc     s_runState
    jmp     continueString

repeatByte:
    ; Keep the number of bytes left in the string across the fill.
    push    ecx
    xor     ecx, ecx
    mov     cl, s_runLength
    rep stosb
    pop     ecx
    jmp     endRun

literalByte:
    stosb
    dec     s_runLength
    jne     continueString

endRun:
    mov     s_runState, RUN_CONTROL

continueString:
    loop    nextByte

    mov     s_output, edi
    jmp     nextString
    ret
ExpandTexture ENDP

; Uses s_input and s_bitsLeft. EAX holds the code with carry clear, or -1 with
; carry set and EDI pointing past the last pixel.
; FUNCTION: FE 0x20736951
ReadTextureCode PROC

    ; Keep the last byte when a code straddles the buffer boundary.
    cmp     s_bytesLeft, 2
    jae     extractCode
    mov     edi, OFFSET s_buffer
    mov     esi, edi
    xchg    s_input, esi
    mov     ecx, s_bytesLeft
    jcxz    refill
    rep movsb

refill:
    CALL_API file_read, s_file, edi, BUFFER_SIZE, OFFSET s_bytesRead
    mov     eax, s_bytesRead
    add     s_bytesLeft, eax

extractCode:
    xor     eax, eax
    mov     ebx, s_input

    ; Each code ends in the second byte of this big-endian word.
    mov     ax, [ebx]
    xchg    al, ah

    mov     ecx, s_bitsLeft
    add     ecx, 8
    sub     ecx, CODE_BITS
    jne     partialByte
    add     ebx, 2
    sub     s_bytesLeft, 2
    mov     s_bitsLeft, 8
    jmp     checkEnd

partialByte:
    mov     s_bitsLeft, ecx
    inc     ebx
    dec     s_bytesLeft
    shr     eax, cl

checkEnd:
    mov     s_input, ebx
    and     eax, CODE_COUNT - 1
    cmp     eax, CODE_END
    jae     endOfStream
    clc
    ret

endOfStream:
    ; Discard the rest of the byte containing the end code.
    cmp     s_bitsLeft, 8
    je      done
    dec     s_bytesLeft

done:
    mov     edi, s_output
    mov     eax, -1
    stc
    ret
ReadTextureCode ENDP

; Initialize the literal strings and reset the pair state. EAX returns the
; literal count, EBX the byte count, ECX zero. Carry is clear.
; FUNCTION: FE 0x20736a23
InitializeTextureStrings PROC
    xor     eax, eax
    xor     ebx, ebx
    mov     ecx, LITERAL_COUNT

nextLiteral:
    mov     s_strings[ebx].stringLength, 1
    mov     s_strings[ebx].bytes, al
    inc     eax
    add     ebx, SIZEOF TextureString
    loop    nextLiteral

    ; Restart allocation just past the single-byte strings.
    mov     s_lastString, LITERAL_COUNT - 1
    mov     s_firstCode, -1
    mov     s_unknown2f46, 0
    mov     s_unknown2f4f, 0
    ret
InitializeTextureStrings ENDP

; Reads a code from the stream. EAX points to its string, or is -1 with carry
; set at end of stream. On success carry reflects the final address addition.
; FUNCTION: FE 0x20736a61
NextTextureString PROC
    call    ReadTextureCode
    jb      returnTextureString
    mov     ebx, s_firstCode
    cmp     ebx, -1
    je      saveFirst
    push    eax
    cmp     s_lastString, CODE_END - 1
    jae     resetTable

    ; ESI points to the second string and EDI to the first.
    mov     ecx, SIZEOF TextureString
    mul     ecx
    mov     esi, OFFSET s_strings
    add     esi, eax
    mov     eax, SIZEOF TextureString
    mul     ebx
    mov     edi, OFFSET s_strings
    add     edi, eax
    mov     al, [esi].TextureString.stringLength
    add     al, [edi].TextureString.stringLength
    cmp     al, MAX_STRING + 1
    jae     endPair

    ; After a reset the destination can overlap either source.
    inc     s_lastString
    mov     eax, SIZEOF TextureString
    mul     s_lastString
    mov     ebx, OFFSET s_strings
    add     ebx, eax
    mov     al, [esi].TextureString.stringLength
    add     al, [edi].TextureString.stringLength
    mov     [ebx].TextureString.stringLength, al
    inc     ebx
    xor     ecx, ecx
    mov     cl, [edi].TextureString.stringLength
    inc     edi

copyFirst:
    mov     al, [edi]
    mov     [ebx], al
    inc     edi
    inc     ebx
    dec     ecx
    jne     copyFirst

    xor     ecx, ecx
    mov     cl, [esi].TextureString.stringLength
    inc     esi

copySecond:
    mov     al, [esi]
    mov     [ebx], al
    inc     esi
    inc     ebx
    dec     ecx
    jne     copySecond
    jmp     endPair

resetTable:
    ; Reuse the slots above the literals on the next pair.
    mov     s_lastString, LITERAL_COUNT - 1

endPair:
    mov     s_firstCode, -1
    pop     eax
    jmp     lookupString

saveFirst:
    mov     s_firstCode, eax

lookupString:
    mov     ebx, SIZEOF TextureString
    mul     ebx
    add     eax, OFFSET s_strings

returnTextureString::
    ret
NextTextureString ENDP

END
