; Files, hours and dates of the pilot logbooks.
;
; A logbook is a text file: title, empty line, header, empty line, one LogbookLine for every
; flight and a last line with the totals.

INCLUDE module\common.inc

LOGBOOK_DIRECTORY_TEXT EQU 9002h ; String of the language DLL
PATH_SIZE EQU 260
SOURCE_NUMBER EQU 3 ; For g_logbookModule

TITLE_LENGTH EQU 30
HOURS_LENGTH EQU 6 ; Characters of a time, "1234.5"
HOURS_DIGITS EQU 5
MAX_ENTERED_HOURS EQU 999 ; Tenths of an hour

CR EQU 0dh

LogbookLine STRUCT
    date DB 8 DUP (?) ; MM-DD-YY
    DB 3 DUP (?)
    aircraft DB 16 DUP (?) ; +0bh
    DB ?
    remarks DB 24 DUP (?) ; +1ch
    DB ?
    day DB HOURS_LENGTH DUP (?) ; +35h
    DB ?
    night DB HOURS_LENGTH DUP (?) ; +3ch
    DB ?
    instrument DB HOURS_LENGTH DUP (?) ; +43h
    DB ?
    total DB HOURS_LENGTH DUP (?) ; +4ah
    newline DB 2 DUP (?) ; +50h
LogbookLine ENDS

; Tenths of an hour
LogbookHours STRUCT
    day DD ?
    night DD ?
    instrument DD ?
    total DD ?
LogbookHours ENDS

ReadLogbookHours PROTO hours:DWORD, line:DWORD
ParseLogbookHours PROTO text:DWORD
CheckLogbookDate PROTO month:WORD, day:WORD, year:WORD

; Skips the text up to and including the CR. The caller limits the length with ECX.
; In:  ESI text, EBX offset in the file
; Out: both advanced, ZF set if the CR was found, AL destroyed
SkipLine MACRO
    LOCAL nextCharacter
nextCharacter:
    mov     al, [esi]
    inc     esi
    inc     ebx
    cmp     al, CR
    loopne  nextCharacter
ENDM

; Skips the LF and the empty line.
SkipEmptyLine MACRO
    add     esi, 3
    add     ebx, 3
ENDM

; Parses the time in a field of a line.
; In:  ESI line, EDI result
ReadHours MACRO field
    add     esi, LogbookLine.field
    push    edi
    INVOKE  ParseLogbookHours, esi
    pop     edi
    mov     [edi].LogbookHours.field, eax
ENDM

AddHours MACRO field
    mov     eax, [edi].LogbookHours.field
    add     [esi].LogbookHours.field, eax
ENDM

; Reads the digit at ESI into BX. Leaves for invalidDate if it is no digit or above the limit.
ReadDigit MACRO limit
    mov     al, [esi]
    cmp     al, '0'
    jl      invalidDate
    cmp     al, limit
    jg      invalidDate
    mov     bl, al
    and     bx, 0fh
ENDM

; Adds two digits at ESI to a variable. ESI ends at the second one.
ReadNumber MACRO number, firstLimit
    ReadDigit firstLimit
    mov     dl, bl
    shl     bl, 3
    add     bl, dl
    add     bl, dl
    add     number, bx
    inc     esi
    ReadDigit '9'
    add     number, bx
ENDM

SkipDash MACRO
    inc     esi
    mov     al, [esi]
    cmp     al, '-'
    jne     invalidDate
    inc     esi
ENDM

.data

PUBLIC g_logbookLoaded, g_logbookEntryOffset, g_logbookSize, g_logbookHandle, g_logbookBuffer
PUBLIC g_logbookDirectory, g_logbookFilename, g_logbookPath, g_logbookBytes, g_logbookModule

; Not used by the code, probably an example of a time.
    DB " 123.4"

; GLOBAL: MAIN 0x2094eeb6
g_logbookLoaded DB 0

; Offset of the first flight in the file, -1 if there is none. Only written.
; GLOBAL: MAIN 0x2094eeb7
g_logbookEntryOffset DD 0

; GLOBAL: MAIN 0x2094eebb
g_logbookSize DD 0

; GLOBAL: MAIN 0x2094eebf
g_logbookHandle DD 0

; GLOBAL: MAIN 0x2094eec3
g_logbookBuffer DD 0

; GLOBAL: MAIN 0x2094eec7
g_logbookDirectory DB PATH_SIZE DUP (0)

; Always empty
; GLOBAL: MAIN 0x2094efcb
g_logbookFilename DB PATH_SIZE DUP (0)

; GLOBAL: MAIN 0x2094f0cf
g_logbookPath DB PATH_SIZE DUP (0)

; Number of bytes that the last access moved. Only written.
; GLOBAL: MAIN 0x2094f1d3
g_logbookBytes DD 0

; Only written, most likely the number of this source for debugging.
; GLOBAL: MAIN 0x2094f1d7
g_logbookModule DD 0

; Not used by the code, the size of LogbookHours and an empty time.
    DD 4 DUP (0)
    DB HOURS_LENGTH DUP (' ')
    DB 7 DUP (0)

.code

; Loads a logbook and finds its flights. Returns nothing and leaves the results alone if a
; step fails or a logbook is loaded already. An error after the opening leaves the file open.
; FUNCTION: MAIN 0x2093fb90
ReadLogbookFile PROC USES ebx esi edi, filename:DWORD, lines:DWORD, count:DWORD
    cmp     g_logbookLoaded, 0
    jne     done
    mov     g_logbookModule, SOURCE_NUMBER
    mov     g_logbookEntryOffset, -1

    CALL_API resource_string_get, LOGBOOK_DIRECTORY_TEXT, OFFSET g_logbookDirectory, PATH_SIZE - 1
    CALL_API file_path_make, OFFSET g_logbookPath, 0, OFFSET g_logbookDirectory, filename
    CALL_API file_open, OFFSET g_logbookHandle, OFFSET g_logbookPath, TYPE_LOG, OPEN_READ
    cmp     eax, 0
    jne     done
    CALL_API file_size_get, g_logbookHandle, OFFSET g_logbookSize
    CALL_API memory_alloc, 1, g_logbookSize, OFFSET g_logbookBuffer, 0
    cmp     eax, 0
    jne     done
    mov     g_logbookLoaded, 1
    CALL_API file_read, g_logbookHandle, g_logbookBuffer, g_logbookSize, OFFSET g_logbookBytes
    cmp     eax, 0
    jne     done
    CALL_API file_close, g_logbookHandle

    ; Skip the title and the header. The test for the end of the file only sees the low word
    ; of the counter.
    mov     esi, g_logbookBuffer
    xor     ebx, ebx
    mov     ecx, TITLE_LENGTH
    SkipLine
    SkipEmptyLine
    mov     ecx, g_logbookSize
    sub     ecx, ebx
    SkipLine
    jcxz    noFlights
    SkipEmptyLine
    mov     g_logbookEntryOffset, ebx
    mov     eax, lines
    mov     [eax], esi

    ; Number of lines without the one for the totals
    mov     eax, g_logbookSize
    sub     eax, ebx
    sub     eax, SIZEOF LogbookLine
    jns     countLines
    xor     eax, eax
countLines:
    xor     edx, edx
    mov     ebx, SIZEOF LogbookLine
    div     ebx
    mov     ebx, count
    mov     [ebx], eax
    jmp     noFlights

noFlights:
    jmp     done

done:
    ret
ReadLogbookFile ENDP

; Creates a logbook with OPEN_WRITE or opens it with another mode, and writes the buffer. No
; step checks for errors. The path that it builds first is not used.
; FUNCTION: MAIN 0x2093fda5
WriteLogbookFile PROC USES ebx esi edi, path:DWORD, bufferSize:DWORD, mode:DWORD, buffer:DWORD
    mov     g_logbookModule, SOURCE_NUMBER
    CALL_API resource_string_get, LOGBOOK_DIRECTORY_TEXT, OFFSET g_logbookDirectory, PATH_SIZE - 1
    CALL_API file_path_make, OFFSET g_logbookPath, 0, OFFSET g_logbookDirectory, OFFSET g_logbookFilename

    mov     eax, mode
    cmp     mode, OPEN_WRITE
    jne     openFile
    CALL_API file_create, OFFSET g_logbookHandle, path, TYPE_LOG
    jmp     writeBuffer
openFile:
    CALL_API file_open, OFFSET g_logbookHandle, path, TYPE_LOG, mode

writeBuffer:
    CALL_API file_write, g_logbookHandle, buffer, bufferSize, OFFSET g_logbookBytes
    CALL_API file_close, g_logbookHandle
    ret
WriteLogbookFile ENDP

; FUNCTION: MAIN 0x2093fef3
ReleaseLogbookFile PROC USES ebx esi edi
    cmp     g_logbookLoaded, 0
    je      done
    CALL_API memory_free, OFFSET g_logbookBuffer
    mov     g_logbookLoaded, 0
done:
    ret
ReleaseLogbookFile ENDP

; Adds up the hours of all lines.
; FUNCTION: MAIN 0x2093ff34
SumLogbookHours PROC USES ebx esi edi, totals:DWORD, lines:DWORD, count:DWORD
    LOCAL hours:LogbookHours

    mov     g_logbookModule, SOURCE_NUMBER
    mov     esi, totals
    lea     edi, hours
    xor     eax, eax
    mov     [esi].LogbookHours.day, eax
    mov     [esi].LogbookHours.night, eax
    mov     [esi].LogbookHours.instrument, eax
    mov     [esi].LogbookHours.total, eax

    mov     ecx, count
    cmp     ecx, 0
    je      done
nextLine:
    push    esi
    push    edi
    push    ecx
    INVOKE  ReadLogbookHours, edi, lines
    pop     ecx
    pop     edi
    pop     esi
    AddHours day
    AddHours night
    AddHours instrument
    AddHours total
    add     lines, SIZEOF LogbookLine
    loop    nextLine
done:
    ret
SumLogbookHours ENDP

; Writes tenths of an hour as "1234.5" without a terminator. Leading zeros become spaces,
; except for the last digit in front of the point.
; FUNCTION: MAIN 0x2093ff94
FormatLogbookHours PROC USES ebx esi edi, hours:DWORD, text:DWORD
    mov     g_logbookModule, SOURCE_NUMBER
    mov     esi, text
    mov     eax, hours

    ; Push the digits, the first one ends on top of the stack.
    mov     ebx, 10
    mov     ecx, HOURS_DIGITS
nextDigit:
    xor     edx, edx
    div     ebx
    or      dl, '0'
    push    edx
    loop    nextDigit

    mov     ecx, HOURS_DIGITS
skipZeros:
    cmp     ecx, 1
    je      writeZero
    pop     ebx
    cmp     bl, '0'
    jne     writeDigits
    mov     BYTE PTR [esi], ' '
    inc     esi
    loop    skipZeros

writeDigits:
    mov     [esi], bl
    inc     esi
    dec     ecx
    cmp     ecx, 1
    je      writeTenths
    pop     ebx
    jmp     writeDigits

writeZero:
    mov     BYTE PTR [esi-1], '0'

writeTenths:
    mov     BYTE PTR [esi], '.'
    inc     esi
    pop     ebx
    mov     [esi], bl
    ret
FormatLogbookHours ENDP

; Reads the four times of a line.
; FUNCTION: MAIN 0x2093fff2
ReadLogbookHours PROC USES ebx esi edi, hours:DWORD, line:DWORD
    mov     g_logbookModule, SOURCE_NUMBER
    mov     edi, hours
    mov     esi, line
    push    esi
    ReadHours day
    pop     esi
    push    esi
    ReadHours night
    pop     esi
    push    esi
    ReadHours instrument
    pop     esi
    ReadHours total
    ret
ReadLogbookHours ENDP

; Returns the tenths of an hour of a text with six characters. A text without a fraction is
; moved to the left in place and gets one: "  1234" and " 1234." become "1234.0". Characters
; other than digits count as 0.
; FUNCTION: MAIN 0x2094004c
ParseLogbookHours PROC USES ebx esi edi, text:DWORD
    mov     ecx, HOURS_LENGTH
    xor     ebx, ebx
    mov     esi, text
findPoint:
    cmp     BYTE PTR [esi], '.'
    je      pointFound
    inc     ebx
    inc     esi
    loop    findPoint

    mov     ecx, HOURS_LENGTH - 2
    mov     esi, text
moveByTwo:
    mov     al, [esi+2]
    mov     [esi], al
    inc     esi
    loop    moveByTwo
    mov     BYTE PTR [esi], '.'
    inc     esi
    mov     BYTE PTR [esi], '0'
    jmp     parseHours

pointFound:
    cmp     ebx, HOURS_LENGTH - 1
    jne     parseHours
    mov     ecx, HOURS_LENGTH - 1
    mov     esi, text
moveByOne:
    mov     al, [esi+1]
    mov     [esi], al
    inc     esi
    loop    moveByOne
    mov     BYTE PTR [esi], '0'

    ; Hours in front of the point
parseHours:
    mov     ecx, HOURS_LENGTH
    xor     ebx, ebx
    xor     eax, eax
    mov     esi, text
nextHoursDigit:
    mov     bl, [esi]
    cmp     bl, ' '
    je      skipSpace
    cmp     bl, '.'
    je      parseFraction
    mov     edx, 10
    mul     edx
    sub     bl, '0'
    cmp     bl, 9
    jbe     addHoursDigit
    xor     bl, bl
addHoursDigit:
    add     eax, ebx
skipSpace:
    inc     esi
    loop    nextHoursDigit

    ; Fraction, which counts as 0 if it has more than one digit
parseFraction:
    mov     edi, eax
    xor     eax, eax
    inc     esi
    dec     ecx
    jle     combine
nextFractionDigit:
    mov     bl, [esi]
    cmp     bl, ' '
    je      combine
    mov     edx, 10
    mul     edx
    sub     bl, '0'
    cmp     bl, 9
    jbe     addFractionDigit
    xor     bl, bl
addFractionDigit:
    add     eax, ebx
    inc     esi
    loop    nextFractionDigit

combine:
    xchg    eax, ebx
    cmp     ebx, 9
    jbe     addFraction
    xor     ebx, ebx
addFraction:
    mov     eax, 10
    mul     edi
    add     eax, ebx
    ret
ParseLogbookHours ENDP

; Returns 0 for a valid date in the form MM-DD-YY, otherwise -1.
; FUNCTION: MAIN 0x20940101
ValidateLogbookDate PROC USES ebx esi edi, date:DWORD
    LOCAL day:WORD
    LOCAL month:WORD
    LOCAL year:WORD
    LOCAL unused:WORD

    mov     esi, date
    xor     ebx, ebx
    mov     day, bx
    mov     month, bx
    mov     year, bx
    ReadNumber month, '1'
    SkipDash
    ReadNumber day, '3'
    SkipDash
    ReadNumber year, '9'

    INVOKE  CheckLogbookDate, month, day, year
    cmp     eax, -1
    je      invalidDate
    mov     eax, 0
    jmp     done
invalidDate:
    mov     eax, -1
done:
    ret
ValidateLogbookDate ENDP

; Returns 0 if the day exists, otherwise -1. Every fourth year is a leap year.
; FUNCTION: MAIN 0x2094020f
CheckLogbookDate PROC USES ebx esi edi, month:WORD, day:WORD, year:WORD
    cmp     day, 0
    je      invalid
    cmp     day, 31
    jg      invalid
    cmp     month, 0
    je      invalid
    cmp     month, 12
    jg      invalid
    cmp     month, 2
    je      february
    cmp     month, 4
    je      shortMonth
    cmp     month, 6
    je      shortMonth
    cmp     month, 9
    je      shortMonth
    cmp     month, 11
    je      shortMonth
    jmp     valid

shortMonth:
    cmp     day, 30
    jg      invalid
    jmp     valid

february:
    mov     ax, year
    and     ax, 3
    jne     noLeapYear
    cmp     day, 29
    jg      invalid
    jmp     valid
noLeapYear:
    cmp     day, 28
    jg      invalid

valid:
    mov     eax, 0
    ret
invalid:
    mov     eax, -1
    ret
CheckLogbookDate ENDP

; Checks a time that the user entered, writes it back in the form "  12.3" and stores the
; tenths of an hour. Returns 0, or -1 for other characters than digits, spaces and one point,
; and for more than 99.9 hours. The buffer needs seven characters.
; FUNCTION: MAIN 0x20940291
ValidateLogbookHours PROC USES ebx esi edi, text:DWORD, hours:DWORD
    LOCAL point:DWORD ; Address, then index of the decimal point

    mov     esi, text
    xor     ecx, ecx
    mov     point, ecx
    mov     ecx, HOURS_LENGTH
checkCharacter:
    cmp     BYTE PTR [esi], '9'
    jg      invalidText
    cmp     BYTE PTR [esi], '0'
    jl      checkOther
    jmp     nextCharacter
checkOther:
    cmp     BYTE PTR [esi], ' '
    je      nextCharacter
    cmp     BYTE PTR [esi], '.'
    jne     checkEnd
    cmp     point, 0
    jne     invalidText
    mov     point, esi
    jmp     nextCharacter
checkEnd:
    cmp     BYTE PTR [esi], 0
    je      cutFraction
    jmp     invalidText
nextCharacter:
    inc     esi
    loop    checkCharacter
    cmp     BYTE PTR [esi], cl
    jne     invalidText

    ; Keep one digit behind the point. This writes behind the end of a text that ends with
    ; the point.
cutFraction:
    cmp     point, 0
    je      findEnd
    mov     esi, point
    mov     ecx, text
    sub     point, ecx
    cmp     point, 3
    jg      findEnd
    inc     esi
    inc     esi
    xor     ecx, ecx
    mov     BYTE PTR [esi], cl

    ; ECX counts the missing characters.
findEnd:
    mov     esi, text
    mov     ecx, HOURS_LENGTH
nextPosition:
    cmp     BYTE PTR [esi], 0
    je      alignRight
    inc     esi
    dec     ecx
    jmp     nextPosition

    ; Move the text to the right and fill the front with spaces. An empty text becomes one
    ; space first.
alignRight:
    cmp     ecx, 0
    jb      invalidText
    je      removeZeros
    cmp     ecx, HOURS_LENGTH
    jne     moveText
    mov     BYTE PTR [esi], ' '
    inc     esi
    mov     BYTE PTR [esi], 0
    dec     ecx
moveText:
    mov     edx, esi
    mov     esi, text
    mov     ebx, ecx
    mov     ecx, HOURS_LENGTH
    dec     ebx
moveCharacter:
    mov     al, [edx]
    mov     [esi+ecx], al
    dec     edx
    dec     ecx
    cmp     ecx, ebx
    jne     moveCharacter
fillFront:
    mov     BYTE PTR [esi+ecx], ' '
    cmp     ecx, 0
    je      frontFilled
    loop    fillFront
frontFilled:
    mov     BYTE PTR [esi], ' '

    ; Replace leading zeros, but not the one in front of the point.
removeZeros:
    mov     esi, text
    mov     ecx, HOURS_LENGTH
checkZero:
    cmp     BYTE PTR [esi], ' '
    je      nextZero
    cmp     BYTE PTR [esi], '0'
    jne     fillEmpty
    cmp     BYTE PTR [esi+1], '.'
    je      fillEmpty
    mov     BYTE PTR [esi], ' '
nextZero:
    inc     esi
    loop    checkZero

    ; Nothing left means 0.0.
fillEmpty:
    mov     esi, text
    mov     ecx, HOURS_LENGTH
findText:
    cmp     BYTE PTR [esi], ' '
    jne     addZero
    inc     esi
    loop    findText
    mov     esi, text
    mov     BYTE PTR [esi+3], '0'
    mov     BYTE PTR [esi+4], '.'
    mov     BYTE PTR [esi+5], '0'
    mov     BYTE PTR [esi+6], 0
addZero:
    cmp     BYTE PTR [esi], '.'
    jne     parseText
    dec     esi
    mov     BYTE PTR [esi], '0'

parseText:
    mov     esi, text
    mov     ecx, HOURS_LENGTH
    INVOKE  ParseLogbookHours, text
    cmp     eax, MAX_ENTERED_HOURS
    jg      tooLarge
    cmp     eax, 0
    jl      tooLarge
    mov     esi, hours
    mov     [esi], eax
    mov     eax, 0
    jmp     done

tooLarge:
    mov     esi, hours
    mov     [esi], eax
    mov     eax, -1
    jmp     done

invalidText:
    mov     esi, hours
    xor     ecx, ecx
    mov     [esi], ecx
    mov     eax, -1
done:
    ret
ValidateLogbookHours ENDP

END
