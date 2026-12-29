; Search for stations, markers, time zone and magnetic variation.

; Center the search box at the aircraft. Store whole meters and the high 32 bits of longitude.
; FUNCTION: MAIN 0x209440e4
RecordSearchPosition PROC USES eax ebx edi, area:DWORD
    mov     edi, ImportTable.global.state
    mov     ebx, area
    mov     eax, [edi].GLOBAL.plane0time.lla.lat.whole
    mov     [ebx].SearchArea.latitude, eax
    mov     eax, [edi].GLOBAL.plane0time.lla.lon.whole
    mov     [ebx].SearchArea.longitude, eax
    mov     eax, [edi].GLOBAL.plane0time.lla.alt.whole
    mov     [ebx].SearchArea.altitude, eax
    ret
RecordSearchPosition ENDP

; Retune both NAV receivers and send their Morse identifiers to SOUND.DLL.
; Preserve the NAV1 localizer conflict across the NAV2 search. All registers preserved.
; FUNCTION: MAIN 0x20944114
SearchVorStations PROC USES eax ebx ecx edx esi edi
    mov     edi, ImportTable.global.state
    and     [edi].GLOBAL.get_vor, NOT VOR_SEARCH_FLAGS
    CenterSearch g_vorArea

    ; Clear any signal left by the previous tuning.
    xor     eax, eax
    mov     [edi].GLOBAL.loc_conflict, 0
    mov     g_nav1.code, al
    mov     g_nav1.signalStrength, ax
    mov     g_nav2.code, al
    mov     g_nav2.signalStrength, ax
    push    g_nav1FieldsCount
    push    OFFSET g_nav1Fields
    PushWordSlot [edi].GLOBAL.nav1_freq
    call    TuneVorStation

    ; Only NAV1 determines the conflict state.
    push    [edi].GLOBAL.loc_conflict
    push    g_nav2FieldsCount
    push    OFFSET g_nav2Fields
    PushWordSlot [edi].GLOBAL.nav2_freq
    call    TuneVorStation
    pop     [edi].GLOBAL.loc_conflict

    ; The DME shares the station identifier. Both ORs leave unused flags.
    mov     ax, g_nav1.signalStrength
    mov     g_stationIdents[IDENT_NAV1 * SIZEOF StationIdent].signalStrength, ax
    mov     g_stationIdents[IDENT_DME1 * SIZEOF StationIdent].signalStrength, ax
    or      ax, ax
    PlayIdent IDENT_NAV1
    test    g_nav1.code, VOR_HAS_DME OR VOR_GLIDE_SLOPE_DME
    je      announceNav2
    PlayIdent IDENT_DME1

announceNav2:
    mov     ax, g_nav2.signalStrength
    mov     g_stationIdents[IDENT_NAV2 * SIZEOF StationIdent].signalStrength, ax
    mov     g_stationIdents[IDENT_DME2 * SIZEOF StationIdent].signalStrength, ax
    or      ax, ax
    PlayIdent IDENT_NAV2
    test    g_nav2.code, VOR_HAS_DME OR VOR_GLIDE_SLOPE_DME
    je      done
    PlayIdent IDENT_DME2

done:
    ret
SearchVorStations ENDP

; Find a VOR at the BCD frequency and unpack fieldCount entries from the transfer table.
; On failure the destination stays intact. Clobbers EAX, ECX, EDX, ESI, EDI.
; FUNCTION: MAIN 0x20944278
TuneVorStation PROC, frequency:DWORD, fields:DWORD, fieldCount:DWORD
    mov     edi, ImportTable.global.state
    lea     esi, [edi].GLOBAL.plane0time.lla
    ALIGN_STACK
    push    OFFSET g_vorRecord
    push    esi
    PushWordSlot WORD PTR frequency
    CALL_LINK facilities, FacilityLinkage, findVorStation
    RESTORE_STACK
    or      eax, eax
    je      done
    CALL_MODULE utilities, UtilityLinkage, transferFields, OFFSET g_vorRecord, fields, fieldCount

done:
    ret
TuneVorStation ENDP

; Tune the ADF at the current BCD frequency and announce the NDB.
; Clobbers EAX, ECX, EDX, ESI, EDI.
; FUNCTION: MAIN 0x209442eb
SearchAdfStation PROC
    mov     edi, ImportTable.global.state
    and     [edi].GLOBAL.get_adf, ADF_KEEP_FLAGS
    CenterSearch g_adfArea

    ; FE.DLL takes the extension in the low byte of a full argument slot.
    mov     cx, [edi].GLOBAL.adf_ext_freq
    PackAdfExtension
    lea     esi, [edi].GLOBAL.plane0time.lla
    ALIGN_STACK
    push    OFFSET g_adfRecord
    push    esi
    mov     al, cl
    push    eax
    PushWordSlot [edi].GLOBAL.adf_freq
    CALL_LINK facilities, FacilityLinkage, findNdbStation
    RESTORE_STACK
    or      eax, eax
    jne     unpackStation

    ; A failed search clears the signal but leaves the previous Morse code playing.
    mov     g_adf.signalStrength, 0
    jmp     done

unpackStation:
    UnpackStation OFFSET g_adfRecord, g_adfFields
    mov     ax, g_adf.signalStrength
    mov     g_stationIdents[IDENT_ADF * SIZEOF StationIdent].signalStrength, ax
    PlayIdent IDENT_ADF

done:
    ret
SearchAdfStation ENDP

; Collect up to MAX_MARKERS beacons within the scenery search bounds.
; Clobbers EAX, EBX, ECX, EDX, ESI, EDI.
; FUNCTION: MAIN 0x209443c2
SearchMarkerBeacons PROC
    mov     edi, ImportTable.global.state
    CenterSearch g_markerArea
    lea     esi, [edi].GLOBAL.plane0time.lla
    mov     edx, MARKER_SEARCH_METERS
    lea     ebx, [edi].GLOBAL.far_scan_bound.N
    CALL_MODULE facilities, FacilityLinkage, setSearchBounds, esi, edx, ebx

    ; Retail clears only the low byte of each list terminator.
    mov     BYTE PTR g_markers.beaconType, MARKER_NONE
    mov     g_nextMarker, OFFSET g_markers
    xor     cx, cx

readRecord:
    ReadSceneryRecord cx, g_markerRecord, g_markerRecordSize
    or      ax, ax
    je      done
    mov     ebx, g_markerRecord
    mov     al, [ebx].MarkerRecord.beaconType
    cmp     al, MARKER_INNER
    jl      advance
    cmp     al, MARKER_OUTER
    jg      advance
    cmp     g_nextMarker, OFFSET g_markers[MAX_MARKERS * SIZEOF MarkerBeacon]
    jge     advance

    ; Append a decoded position and direction in 256 units per turn.
    mov     esi, g_nextMarker
    mov     al, [ebx].MarkerRecord.beaconType
    movzx   eax, al
    mov     [esi].MarkerBeacon.beaconType, eax
    mov     al, [ebx].MarkerRecord.direction
    movzx   eax, al
    mov     [esi].MarkerBeacon.direction, eax
    mov     BYTE PTR [esi + SIZEOF MarkerBeacon].MarkerBeacon.beaconType, MARKER_NONE
    mov     ebx, g_markerRecord
    add     ebx, MarkerRecord.position
    ExpandPosition ebx, ADDR [esi].MarkerBeacon.position
    add     g_nextMarker, SIZEOF MarkerBeacon

advance:
    mov     ecx, NEXT_RECORD
    jmp     readRecord

done:
    ret
SearchMarkerBeacons ENDP

; Select the highest-level time zone at the aircraft and reconcile local time and UTC.
; localChanged is nonzero for a local clock adjustment. dayOfYear is a 16-bit day number.
; Clobbers EAX, ECX, EDX.
; FUNCTION: MAIN 0x209444ca
UpdateTimeZone PROC USES ebx esi edi, localChanged:DWORD, dayOfYear:DWORD
    mov     edi, ImportTable.global.state

    ; Default to half-hour longitude bins, converted to a signed UTC offset in whole hours.
    mov     g_timeZoneFound, 0
    mov     eax, [edi].GLOBAL.plane0time.lla.lon.whole
    shr     eax, WORD_BITS
    mov     dx, 0
    mov     bx, BAM_PER_HALF_HOUR
    div     bx
    cmp     ax, ZONE_WRAP_BIN
    jb      useLongitude
    sub     ax, HALF_HOURS_PER_DAY

useLongitude:
    neg     ax
    sar     ax, 1
    mov     bx, MINUTES_PER_HOUR
    mul     bx
    mov     g_timeZoneOffset, ax
    mov     g_timeZoneLevel, 0
    mov     g_daylightRule, 0
    mov     [edi].GLOBAL.dst_active_flag, 0

    ; Search a small area around the aircraft for a more specific rule.
    CenterSearch g_timeZoneArea
    ; Build the search radius in EDX from the two words.
    mov     ax, ZONE_SEARCH_METERS
    mov     dx, 0
    shl     edx, WORD_BITS
    mov     dx, ax
    CALL_MODULE facilities, FacilityLinkage, setSearchBounds, \
                ADDR [edi].GLOBAL.plane0time.lla, edx, ADDR [edi].GLOBAL.far_scan_bound.N
    xor     eax, eax
    jmp     readZone

nextZone:
    mov     eax, NEXT_RECORD

readZone:
    ReadSceneryRecord ax, g_timeZoneRecord, g_timeZoneRecordSize
    or      eax, eax
    je      applyDaylight
    mov     esi, g_timeZoneRecord
    mov     al, [esi].TimeZoneRecord.recordType
    cmp     al, SCENERY_TIME_ZONE
    jne     nextZone
    mov     g_timeZoneFound, 1
    mov     al, [esi].TimeZoneRecord.level
    cmp     al, g_timeZoneLevel
    jbe     nextZone
    mov     ax, [esi].TimeZoneRecord.utcOffset
    mov     g_timeZoneOffset, ax
    mov     al, [esi].TimeZoneRecord.level
    mov     g_timeZoneLevel, al
    mov     al, [esi].TimeZoneRecord.daylightRule
    mov     g_daylightRule, al
    jmp     nextZone

applyDaylight:
    mov     [edi].GLOBAL.dst_active_flag, 0

    ; The signed rule number is one-based. Zero means standard time.
    mov     al, g_daylightRule
    cmp     al, 0
    jle     setOffset
    cmp     al, g_daylightRuleCount
    jg      setOffset
    dec     al
    mov     bl, SIZEOF DaylightRule
    mul     bl
    movzx   ebx, ax
    lea     eax, dayOfYear
    mov     ax, [eax]
    cmp     ax, g_daylightRules[ebx].firstDay
    jl      setOffset
    cmp     ax, g_daylightRules[ebx].endDay
    jge     setOffset
    mov     [edi].GLOBAL.dst_active_flag, 1
    mov     dx, g_daylightRules[ebx].minutes
    sub     g_timeZoneOffset, dx

setOffset:
    mov     ax, g_timeZoneOffset
    mov     [edi].GLOBAL.time_zone_ofs, ax

    ; Once a zone is known, UTC remains the reference until local time changes.
    cmp     g_timeZoneKnown, 0
    je      fromLocal
    cmp     localChanged, 0
    jne     fromLocal
    mov     bl, MINUTES_PER_HOUR
    mov     al, bl
    mul     BYTE PTR [edi].GLOBAL.zulu_hour
    add     al, BYTE PTR [edi].GLOBAL.zulu_minute
    adc     ah, 0
    sub     ax, [edi].GLOBAL.time_zone_ofs
    PushWordSlot ax
    call    SplitDayMinutes
    mov     [edi].GLOBAL.clock_minute, ah
    mov     [edi].GLOBAL.clock_hour, al
    jmp     rememberZone

fromLocal:
    mov     bl, MINUTES_PER_HOUR
    mov     al, bl
    mul     [edi].GLOBAL.clock_hour
    add     al, [edi].GLOBAL.clock_minute
    adc     ah, 0
    add     ax, [edi].GLOBAL.time_zone_ofs
    PushWordSlot ax
    call    SplitDayMinutes

    ; Only the low bytes of the UTC fields are written.
    mov     BYTE PTR [edi].GLOBAL.zulu_minute, ah
    mov     BYTE PTR [edi].GLOBAL.zulu_hour, al

rememberZone:
    cmp     g_timeZoneFound, 0
    je      done
    mov     g_timeZoneKnown, 1

done:
    ret
UpdateTimeZone ENDP

; Refresh the zone for the current UTC day after leaving the search box.
; Clobbers EAX, ECX, EDX, EDI.
; FUNCTION: MAIN 0x209446d2
RefreshTimeZone PROC
    mov     edi, ImportTable.global.state
    PushWordSlot [edi].GLOBAL.zulu_day
    push    0
    call    UpdateTimeZone
    ret
RefreshTimeZone ENDP

; Wrap signed minutes by one day. BL holds minutes per hour.
; Returns the hour in AL and minute in AH.
; FUNCTION: MAIN 0x209446ea
SplitDayMinutes PROC USES ebx ecx, dayMinutes:DWORD
    mov     ax, WORD PTR dayMinutes
    or      ax, ax
    mov     cx, MINUTES_PER_DAY
    jns     checkEnd
    add     ax, cx

checkEnd:
    cmp     ax, cx
    jl      split
    sub     ax, cx

split:
    div     bl
    ret
SplitDayMinutes ENDP

; Read the magnetic variation at the aircraft in BAM16. Clobbers EAX, ECX, EDX.
; FUNCTION: MAIN 0x2094470f
UpdateMagneticVariation PROC USES ebx esi edi
    mov     edi, ImportTable.global.state
    mov     [edi].GLOBAL.get_magvar, 0
    CenterSearch g_magvarArea
    lea     esi, [edi].GLOBAL.plane0time.lla
    CALL_MODULE facilities, FacilityLinkage, getMagneticVariation, esi
    mov     [edi].GLOBAL.magvar, ax
    ret
UpdateMagneticVariation ENDP

; Post the scenery record of the tuned COM station when found. All registers preserved.
; FUNCTION: MAIN 0x20944760
SearchCommunicationStation PROC USES eax ebx ecx edx esi edi
    LOCAL comRecord:DWORD

    mov     edi, ImportTable.global.state
    mov     [edi].GLOBAL.get_com, 0
    CenterSearch g_comArea
    mov     cx, [edi].GLOBAL.com_freq
    lea     esi, [edi].GLOBAL.plane0time.lla
    ALIGN_STACK
    lea     eax, comRecord
    push    eax
    push    esi
    PushWordSlot cx
    CALL_LINK facilities, FacilityLinkage, findComStation
    RESTORE_STACK
    or      eax, eax
    je      done
    CALL_MODULE events, EventLinkage, postEvent, CHAIN_COM_STATION, COM_STATION_FOUND, comRecord

done:
    ret
SearchCommunicationStation ENDP

; Run the area callback at or beyond any face of the search box.
; The horizontal and vertical limits are in meters. Clobbers EAX, ECX, EDX.
; FUNCTION: MAIN 0x209447f1
CheckSearchArea PROC USES ebx esi edi, area:DWORD
    LOCAL longitudeDelta:FIXED48
    LOCAL eastMeters:FIXED48

    mov     edi, ImportTable.global.state
    mov     ebx, area
    mov     eax, [ebx].SearchArea.latitude
    sub     eax, [edi].GLOBAL.plane0time.lla.lat.whole
    jns     checkLatitude
    neg     eax

checkLatitude:
    sub     eax, [ebx].SearchArea.horizontalRange
    jns     refresh

    ; Convert the wrapped longitude difference at the aircraft latitude.
    mov     eax, [ebx].SearchArea.longitude
    sub     eax, [edi].GLOBAL.plane0time.lla.lon.whole
    mov     longitudeDelta.whole, eax
    xor     edx, edx
    mov     longitudeDelta.fraction, dx
    lea     ecx, longitudeDelta
    lea     edx, [edi].GLOBAL.plane0time.lla
    lea     esi, eastMeters
    CALL_MODULE utilities, UtilityLinkage, longitudeToMeters, ecx, edx, esi
    mov     eax, eastMeters.whole
    or      eax, eax
    jns     checkLongitude
    neg     eax

checkLongitude:
    sub     eax, [ebx].SearchArea.horizontalRange
    jns     refresh
    mov     eax, [ebx].SearchArea.altitude
    sub     eax, [edi].GLOBAL.plane0time.lla.alt.whole
    jns     checkAltitude
    neg     eax

checkAltitude:
    sub     eax, [ebx].SearchArea.verticalRange
    js      done

refresh:
    mov     eax, [ebx].SearchArea.update
    call    eax

done:
    ret
CheckSearchArea ENDP
