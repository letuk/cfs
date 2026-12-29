; Clock of the simulator. The compiled part in clock_advance.c carries the seconds over.

INCLUDE module\common.inc

DATETIME STRUCT
    year DW ?
    month DW ?
    day DW ?
    hour DW ?
    minute DW ?
    second DW ?
DATETIME ENDS

SEASON_MASK EQU 3 ; The days behind the last limit are winter again.
ASCII_DIGITS EQU 3030h ; Two characters
NORMAL_FRACTION_STEP EQU 65536 / 18

NormalizeClock PROTO ; clock\clock_advance.c

; Writes AL as two digits. Clobbers AX.
WriteReadout MACRO value, position
    mov     al, [edi].GLOBAL.value
    aam
    xchg    ah, al
    add     ax, ASCII_DIGITS
    mov     WORD PTR [edi].GLOBAL.clock_readout[position], ax
ENDM

.data

PUBLIC g_clockFraction, g_clockFractionStep, g_systemTime, g_daysInMonth, g_daysInLeapMonth
PUBLIC g_seasonStart

; Part of a second with 16 bits, and its step for one tick of 18 Hz at the normal rate.
; GLOBAL: MAIN 0x20950a30
g_clockFraction DW 0

; GLOBAL: MAIN 0x20950a32
g_clockFractionStep DW NORMAL_FRACTION_STEP + 1

; GLOBAL: MAIN 0x20950a34
g_systemTime DATETIME <0, 0, 0, 0, 0, 0>

; GLOBAL: MAIN 0x20950a40
g_daysInMonth DW 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31

; GLOBAL: MAIN 0x20950a58
g_daysInLeapMonth DW 31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31

; First day of the year of spring, summer, fall and winter. AdvanceClock can read the zeros
; behind the table.
; GLOBAL: MAIN 0x20950a70
g_seasonStart DW 80, 172, 264, 355, 0ffffh
    DW 3 DUP (0)

.code

; Sets the clock, the date and the season of the simulator to the system time, if the
; preferences ask for it. An invalid month reads past the table.
; FUNCTION: MAIN 0x20942ff0
InitializeClock PROC USES ebx esi edi
    mov     edi, ImportTable.global.state
    test    [edi].GLOBAL.sysclock_check, 0ffffh
    je      done
    CALL_API application_date_time_get, OFFSET g_systemTime
    mov     edi, ImportTable.global.state

    ; Day of the year from the days of the months before
    mov     cx, g_systemTime.year
    mov     [edi].GLOBAL.zulu_year, cx
    mov     ebx, OFFSET g_daysInMonth
    test    cx, 3
    jne     sumMonths
    mov     ebx, OFFSET g_daysInLeapMonth
sumMonths:
    mov     ax, 0
    xor     ecx, ecx
    mov     cx, g_systemTime.month
    xor     ch, ch
    dec     cx
    je      addDay
nextMonth:
    add     ax, [ebx]
    add     ebx, SIZEOF WORD
    loop    nextMonth
addDay:
    mov     dx, g_systemTime.day
    xor     dh, dh
    add     ax, dx
    mov     [edi].GLOBAL.zulu_day, ax

    xor     ebx, ebx
nextSeason:
    cmp     ax, g_seasonStart[ebx]
    jb      seasonFound
    add     ebx, SIZEOF WORD
    jmp     nextSeason
seasonFound:
    shr     ebx, 1
    and     ebx, SEASON_MASK
    mov     [edi].GLOBAL.season_cycl, bx

    mov     edi, ImportTable.global.state
    mov     ch, 10
    mov     ax, g_systemTime.hour
    mov     [edi].GLOBAL.clock_hour, al
    mov     ebx, 0
    call    WriteClockDigits
    mov     ax, g_systemTime.minute
    mov     ebx, 3
    mov     [edi].GLOBAL.clock_minute, al
    call    WriteClockDigits
    mov     ax, g_systemTime.second
    mov     [edi].GLOBAL.clock_second, al
    mov     ebx, 6
    call    WriteClockDigits
done:
    ret
InitializeClock ENDP

; Writes two digits into the text HH:MM:SS.
; In:  AL value, CH 10, EBX position in the text
; Out: EDI shared state, AX destroyed
; FUNCTION: MAIN 0x209430ec
WriteClockDigits PROC
    mov     edi, ImportTable.global.state
    xor     ah, ah
    div     ch
    add     ax, ASCII_DIGITS
    mov     WORD PTR [edi+ebx].GLOBAL.clock_readout, ax
    ret
WriteClockDigits ENDP

; Handler of the 18 Hz chain. Advances the clock by the simulation rate, which has 8
; fraction bits. The seconds are a byte and wrap at the highest rates.
; The event and its data are loaded into EAX and not used.
; FUNCTION: MAIN 0x20943103
HandleClockTick PROC USES ebx esi edi, event:DWORD, eventData:DWORD
    mov     edi, ImportTable.global.state
    inc     [edi].GLOBAL.tick18
    cmp     [edi].GLOBAL.pause_flag, 0
    jne     done
    cmp     [edi].GLOBAL.fs_clamp, 0
    jne     done

    mov     ax, [edi].GLOBAL.sim_speed
    mul     g_clockFractionStep
    mov     al, ah
    mov     ah, dl
    add     g_clockFraction, ax
    adc     dh, 0
    je      done
    add     [edi].GLOBAL.clock_second, dh
    call    NormalizeClock
done:
    mov     eax, event
    mov     eax, eventData
    ret
HandleClockTick ENDP

; Writes the local time into the text HH:MM:SS.
; FUNCTION: MAIN 0x2094315e
UpdateClockReadout PROC USES ebx esi edi
    mov     edi, ImportTable.global.state
    WriteReadout clock_second, 6
    WriteReadout clock_minute, 3
    WriteReadout clock_hour, 0
    mov     edi, ImportTable.global.state
    ret
UpdateClockReadout ENDP

END
