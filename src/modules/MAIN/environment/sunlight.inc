; Brightness and color from the height of the sun.

; EDI points to GLOBAL. Set brightness, time of day, shadows and sky redness
; from the signed 1.15 vertical component. Clobbers AX, BX, DX.
; FUNCTION: MAIN 0x20938dc7
UpdateSunlight PROC
    ; Fade over the interval from -7000 to +7000, with a floor at night.
    mov     ax, ALL_WORD_BITS
    mov     dx, g_sunVertical
    cmp     dx, -TWILIGHT_LIMIT
    jle     setBrightness
    sub     dx, TWILIGHT_LIMIT
    jle     fade
    xor     dx, dx

fade:
    neg     dx
    xor     ax, ax
    mov     bx, 2 * TWILIGHT_LIMIT
    div     bx
    mov     bx, MOONLIGHT_MIN
    test    [edi].GLOBAL.moonlight_sky, ALL_WORD_BITS
    jne     clampBrightness
    mov     bx, NIGHT_MIN

clampBrightness:
    cmp     ax, bx
    jae     setBrightness
    mov     ax, bx

setBrightness:
    mov     [edi].GLOBAL.brightness, ax
    mov     dx, g_sunVertical
    cmp     dx, -TWILIGHT_LIMIT
    jle     setShadows
    mov     [edi].GLOBAL.time_of_day_master, TWILIGHT
    cmp     dx, -NIGHT_LIMIT
    jle     setShadows
    mov     [edi].GLOBAL.time_of_day_master, NIGHT

setShadows:
    mov     [edi].GLOBAL.shadow_draw_enable_master, 0
    cmp     dx, -SHADOW_LIMIT
    jge     setRedness
    mov     [edi].GLOBAL.shadow_draw_enable_master, 1

setRedness:
    ; Use positive elevation above the horizon for the red tint.
    neg     dx
    cmp     dx, -RED_PEAK_DEPTH
    jg      aboveHorizon
    sub     dx, -RED_DEPTH
    jle     noRedness
    mov     bx, RED_HEIGHT
    jmp     interpolate

aboveHorizon:
    sub     dx, RED_HEIGHT
    jge     noRedness
    neg     dx
    mov     bx, 2 * TWILIGHT_LIMIT

interpolate:
    xor     ax, ax

    ; At elevation -1000 the signed quotient overflows. COMBATFS.EXE
    ; continues with 32767.
    idiv    bx
    shr     ax, REDNESS_SHIFT
    jmp     storeRedness

noRedness:
    mov     ax, 0

storeRedness:
    mov     [edi].GLOBAL.sky_redness, ax
    ret
UpdateSunlight ENDP
