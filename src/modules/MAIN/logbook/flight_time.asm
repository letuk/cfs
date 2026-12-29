; Flight time for the pilot logbook.

INCLUDE module\common.inc

; The time counts in tenths of an hour. A counter overflows after six steps of one minute.
MINUTE_STEP EQU 20h
FIRST_STEP EQU 40h

TIME_NIGHT EQU 4 ; GLOBAL.time_of_day_master
WINDOW_VISIBLE EQU 80000000h

.data

PUBLIC g_dayTicks, g_instrumentTicks, g_nightTicks, g_logbookWindows, g_logbookWindowCount

; GLOBAL: MAIN 0x2094eea0
g_dayTicks DB FIRST_STEP

; GLOBAL: MAIN 0x2094eea1
g_instrumentTicks DB FIRST_STEP

; GLOBAL: MAIN 0x2094eea2
g_nightTicks DB FIRST_STEP

; Array of pointers to AWIND, only valid inside of UpdateFlightTime.
; GLOBAL: MAIN 0x2094eea3
g_logbookWindows DD 0

; GLOBAL: MAIN 0x2094eea7
g_logbookWindowCount DD 0

.code

; Adds one minute to the day or night time of the flight and to the instrument time. The
; time counts as instrument time in clouds and if no view to the outside is visible.
; FUNCTION: MAIN 0x2093fa40
UpdateFlightTime PROC USES ebx esi edi
    mov     edi, ImportTable.global.state
    CALL_MODULE windows, WindowLinkage, listWindows, \
                OFFSET g_logbookWindows, OFFSET g_logbookWindowCount, WINDOW_TYPE_VIEW
    cmp     [edi].GLOBAL.logflag, 0
    je      freeWindows

    test    [edi].GLOBAL.time_of_day_master, TIME_NIGHT
    je      countDay
    add     g_nightTicks, MINUTE_STEP
    jne     checkInstruments
    inc     [edi].GLOBAL.logbook_time_night
    mov     g_nightTicks, FIRST_STEP
    jmp     checkInstruments

countDay:
    add     g_dayTicks, MINUTE_STEP
    jne     checkInstruments
    mov     g_dayTicks, FIRST_STEP
    inc     [edi].GLOBAL.logbook_time_day

    ; Combine the flags of all windows that show a normal view.
checkInstruments:
    cmp     g_logbookWindowCount, 0
    je      countInstruments
    xor     eax, eax
    xor     ecx, ecx
    mov     esi, g_logbookWindows
nextWindow:
    push    esi
    mov     esi, [esi]
    mov     ebx, [esi].AWIND.viewblock
    mov     ebx, [ebx].VIEWBLOCK.view_type
    cmp     ebx, VIEW_TYPE_NORMAL
    jne     skipWindow
    or      eax, [esi].AWIND.window_flags
skipWindow:
    pop     esi
    add     esi, SIZEOF DWORD
    inc     ecx
    cmp     ecx, g_logbookWindowCount
    jne     nextWindow
    and     eax, WINDOW_VISIBLE
    je      countInstruments

    ; Compare the altitude in meters with both layers. A layer without limits is absent.
    mov     ax, [edi].GLOBAL.average_clouds.low_cloud_bot
    or      ax, [edi].GLOBAL.average_clouds.low_cloud_top
    mov     eax, [edi].GLOBAL.plane0time.lla.alt.whole
    je      checkUpperLayer
    cmp     ax, [edi].GLOBAL.average_clouds.low_cloud_top
    jg      checkUpperLayer
    cmp     ax, [edi].GLOBAL.average_clouds.low_cloud_bot
    jg      countInstruments

checkUpperLayer:
    mov     bx, [edi].GLOBAL.average_clouds.up_cloud_bot
    or      bx, [edi].GLOBAL.average_clouds.up_cloud_top
    je      freeWindows
    cmp     ax, [edi].GLOBAL.average_clouds.up_cloud_top
    jg      freeWindows
    cmp     ax, [edi].GLOBAL.average_clouds.up_cloud_bot
    jle     freeWindows

countInstruments:
    add     g_instrumentTicks, MINUTE_STEP
    jne     freeWindows
    mov     g_instrumentTicks, FIRST_STEP
    inc     [edi].GLOBAL.logbook_time_instrument

freeWindows:
    CALL_API memory_free, OFFSET g_logbookWindows
    ret
UpdateFlightTime ENDP

END
