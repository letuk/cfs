; Startup, shutdown and the two event handlers.

; Terminate the fixed-width station strings, publish the receivers and install both timers.
; The first DME1 reading is due on the next instrument update. Clobbers EAX, ECX, EDX.
; FUNCTION: MAIN 0x20943ebe
InitializeNavigation PROC USES ebx esi edi
    mov     edi, ImportTable.global.state
    mov     g_nav1.ident[IDENT_LENGTH], 0
    mov     g_nav1.stationName[NAME_LENGTH], 0
    mov     g_nav2.ident[IDENT_LENGTH], 0
    mov     g_nav2.stationName[NAME_LENGTH], 0
    mov     g_adf.ident[IDENT_LENGTH], 0
    mov     g_adf.stationName[NAME_LENGTH], 0
    CALL_MODULE events, EventLinkage, addHandler, CHAIN_1_HZ, OFFSET SearchStations
    CALL_MODULE events, EventLinkage, addHandler, CHAIN_6_HZ, OFFSET UpdateNavigationInstruments
    mov     [edi].GLOBAL.vor_info_ptr, OFFSET g_receivers
    mov     [edi].GLOBAL.dme1_update, 1
    ret
InitializeNavigation ENDP

; Remove the station and instrument handlers. Clobbers EAX, ECX, EDX.
; FUNCTION: MAIN 0x20943f58
ShutdownNavigation PROC USES ebx esi edi
    CALL_MODULE events, EventLinkage, removeHandler, CHAIN_1_HZ, OFFSET SearchStations
    CALL_MODULE events, EventLinkage, removeHandler, CHAIN_6_HZ, OFFSET UpdateNavigationInstruments
    ret
ShutdownNavigation ENDP

; Handle the 1 Hz event every other second. Both event arguments are read and discarded.
; Clobbers EAX, ECX, EDX.
; FUNCTION: MAIN 0x20943fb1
SearchStations PROC USES ebx esi edi, eventCode:DWORD, eventData:DWORD
    mov     eax, eventCode
    mov     eax, eventData
    mov     edi, ImportTable.global.state
    inc     g_searchTick
    test    g_searchTick, SEARCH_EVERY_OTHER_TICK
    je      checkRequests
    ret

checkRequests:
    ; A database refresh repeats every search, including the time zone.
    test    [edi].GLOBAL.database_reinterrogate, REQUEST_SEARCH
    je      checkVor
    and     [edi].GLOBAL.database_reinterrogate, NOT REQUEST_SEARCH
    call    SearchCommunicationStation
    call    SearchAdfStation
    call    SearchVorStations
    call    UpdateMagneticVariation
    call    SearchMarkerBeacons
    PushWordSlot [edi].GLOBAL.zulu_day
    push    0
    call    UpdateTimeZone

checkVor:
    test    [edi].GLOBAL.get_vor, REQUEST_SEARCH
    je      checkAdf
    call    SearchVorStations

checkAdf:
    test    [edi].GLOBAL.get_adf, REQUEST_SEARCH
    je      checkVariation
    call    SearchAdfStation

checkVariation:
    cmp     [edi].GLOBAL.get_magvar, 0
    je      checkCom
    call    UpdateMagneticVariation

checkCom:
    cmp     [edi].GLOBAL.get_com, 0
    je      checkMovement
    call    SearchCommunicationStation

checkMovement:
    ; A requested search has already moved its box to the aircraft.
    CheckArea g_comArea
    CheckArea g_adfArea
    CheckArea g_vorArea
    CheckArea g_markerArea
    CheckArea g_magvarArea
    CheckArea g_timeZoneArea
    ret
SearchStations ENDP

; Handle the 6 Hz event. Both event arguments are read and discarded.
; Clobbers EAX, ECX, EDX.
; FUNCTION: MAIN 0x20944094
UpdateNavigationInstruments PROC USES ebx esi edi, eventCode:DWORD, eventData:DWORD
    mov     eax, eventCode
    mov     eax, eventData
    mov     edi, ImportTable.global.state
    call    UpdateNav1
    call    UpdateNav2

    ; Update the ADF at most once per rendered frame.
    mov     eax, [edi].GLOBAL.frame_count
    cmp     eax, g_adfFrame
    je      checkMarkers
    mov     g_adfFrame, eax
    call    UpdateAdfNeedle

checkMarkers:
    ; A signed underflow schedules the next one-second marker scan.
    sub     g_markerTick, 1
    jns     done
    mov     g_markerTick, MARKER_RELOAD
    call    UpdateMarkerBeacons

done:
    ret
UpdateNavigationInstruments ENDP
