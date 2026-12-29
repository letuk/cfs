; Direction of the sun.

; Compute the sun direction from UTC and aircraft position. The high words
; of the light vector hold signed 1.15 components. Clobbers EAX, ECX, EDX.
; FUNCTION: MAIN 0x20937ffe
UpdateDaylight PROC USES ebx esi edi
    mov     edi, ImportTable.global.state
    mov     [edi].GLOBAL.shadow_density, 1
    mov     [edi].GLOBAL.time_of_day_master, DAYLIGHT

    ; Convert minutes since midnight to BAM16 and add the longitude.
    mov     al, BYTE PTR [edi].GLOBAL.zulu_hour
    mov     bl, MINUTES_PER_HOUR
    mul     bl
    mov     dl, BYTE PTR [edi].GLOBAL.zulu_minute
    xor     dh, dh
    add     dx, ax
    xor     ax, ax
    mov     bx, MINUTES_PER_DAY
    div     bx
    mov     bx, ax
    add     bx, WORD PTR [edi].GLOBAL.plane0time.lla.lon.whole[2]
    AngleSinCos g_hourSine, g_hourCosine
    mov     edi, ImportTable.global.state

    ; The year fraction overflows on days 365 and 366. COMBATFS.EXE
    ; continues with the largest unsigned quotient.
    mov     dx, [edi].GLOBAL.zulu_day
    xor     ax, ax
    mov     bx, DAYS_PER_YEAR
    div     bx
    add     ax, SEASON_OFFSET
    mov     bx, ax
    sub     bx, BAM_QUARTER_TURN
    AngleSinCos g_seasonSine, g_seasonCosine

    ; Project the seasonal angle onto the tilted axis.
    mov     ax, g_seasonSine
    neg     ax
    mov     cx, TILT_SINE
    MultiplyFraction cx
    mov     bx, dx
    AngleSinCos g_declinationSine, g_declinationCosine
    mov     edi, ImportTable.global.state

    ; Convert latitude in meters to BAM16 and subtract a quarter turn.
    mov     dx, WORD PTR [edi].GLOBAL.plane0time.lla.lat.whole[2]
    mov     ax, WORD PTR [edi].GLOBAL.plane0time.lla.lat.whole
    mov     bx, METERS_PER_LAT_UNIT
    idiv    bx
    sar     ax, 1
    mov     bx, ax
    add     bx, -BAM_QUARTER_TURN
    AngleSinCos g_latitudeSine, g_latitudeCosine

    ; Resolve the declination and hour angle into the local north,
    ; vertical and east components. Negative Y places the sun above the horizon.
    mov     ax, g_declinationCosine
    MultiplyFraction g_hourCosine
    mov     ax, dx
    MultiplyFraction g_latitudeCosine
    mov     bx, dx
    mov     ax, g_declinationSine
    MultiplyFraction g_latitudeSine
    add     dx, bx
    neg     dx
    mov     edi, ImportTable.global.state
    mov     WORD PTR [edi].GLOBAL.light_source_z[2], dx
    mov     ax, g_declinationCosine
    MultiplyFraction g_hourCosine
    mov     ax, dx
    MultiplyFraction g_latitudeSine
    mov     bx, dx
    mov     ax, g_declinationSine
    MultiplyFraction g_latitudeCosine
    sub     dx, bx
    mov     WORD PTR [edi].GLOBAL.light_source_y[2], dx
    mov     ax, g_declinationCosine
    MultiplyFraction g_hourSine
    neg     dx
    mov     WORD PTR [edi].GLOBAL.light_source_x[2], dx

    ; Keep the vertical component for twilight even below the horizon.
    mov     dx, WORD PTR [edi].GLOBAL.light_source_y[2]
    mov     g_sunVertical, dx
    or      dx, dx
    js      checkShadow
    mov     WORD PTR [edi].GLOBAL.light_source_x[2], 0
    mov     WORD PTR [edi].GLOBAL.light_source_y[2], 0
    mov     WORD PTR [edi].GLOBAL.light_source_z[2], 0

checkShadow:
    cmp     WORD PTR [edi].GLOBAL.light_source_y[2], -SHADOW_CUTOFF
    jl      setBrightness
    mov     [edi].GLOBAL.shadow_density, 0

setBrightness:
    call    UpdateSunlight

    ; Dense clouds replace the sun direction with vertical diffuse light.
    mov     ax, ALL_WORD_BITS
    cmp     g_cloudTransparency, DIFFUSE_LIMIT
    jae     scaleLight
    mov     WORD PTR [edi].GLOBAL.light_source_x[2], 0
    mov     WORD PTR [edi].GLOBAL.light_source_y[2], -HALF_INTENSITY
    mov     WORD PTR [edi].GLOBAL.light_source_z[2], 0

scaleLight:
    ; Scale all three components by half the unsigned brightness.
    mul     [edi].GLOBAL.brightness
    shr     dx, 1
    mov     bx, dx
    ScaleLight light_source_x
    ScaleLight light_source_y
    ScaleLight light_source_z
    ret
UpdateDaylight ENDP
