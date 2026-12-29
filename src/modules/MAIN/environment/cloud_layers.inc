; Cloud layers without textures.

; Draw the lower untextured layer at the level 8 seed.
; Clobbers EAX, EBX, ECX, EDX, EDI, SI, BP.
; FUNCTION: MAIN 0x2093858d
DrawLowerCloudLayer PROC
    mov     edi, ImportTable.global.state
    mov     ax, WORD PTR [edi].GLOBAL.seed8_lat.whole
    mov     dx, WORD PTR [edi].GLOBAL.seed8_lat.whole[2]
    mov     bx, WORD PTR [edi].GLOBAL.seed8_lon.whole
    mov     cx, WORD PTR [edi].GLOBAL.seed8_lon.whole[2]
    mov     bp, [edi].GLOBAL.visual_cloud_1.density
    mov     si, WORD PTR g_lowerCloud.alt.whole
    mov     di, WORD PTR g_lowerCloud.alt.whole[2]
    mov     overcastBrightness.value, LOWER_BRIGHTNESS
    call    DrawLayer
    ret
DrawLowerCloudLayer ENDP

; Offset the upper untextured layer from the level 8 seed.
; Clobbers EAX, EBX, ECX, EDX, EDI, SI, BP.
; FUNCTION: MAIN 0x209385d3
DrawUpperCloudLayer PROC
    mov     edi, ImportTable.global.state
    mov     ax, WORD PTR [edi].GLOBAL.seed8_lat.whole
    mov     dx, WORD PTR [edi].GLOBAL.seed8_lat.whole[2]
    mov     bx, WORD PTR [edi].GLOBAL.seed8_lon.whole
    mov     cx, WORD PTR [edi].GLOBAL.seed8_lon.whole[2]
    mov     si, WORD PTR g_upperCloud.alt.whole

    ; DI overwrites the low half of EDI before the density read. The
    ; damaged pointer lands in zero padding. The upper layer never
    ; uses the overcast branch.
    mov     di, WORD PTR g_upperCloud.alt.whole[2]
    mov     bp, [edi].GLOBAL.visual_cloud_2.density
    add     cx, UPPER_LON_OFFSET SHR FRACTION_BITS
    add     ax, UPPER_LAT_OFFSET
    adc     dx, 0
    mov     overcastBrightness.value, BGL_FULL_BRIGHTNESS
    call    DrawLayer
    ret
DrawUpperCloudLayer ENDP

; DX:AX is latitude in meters, CX:BX longitude in BAM32, DI:SI altitude
; in meters and BP unsigned Q16 density. Draw a sheet or nine tiles.
; Clobbers EAX, EBX, ECX, EDX, EDI, SI, BP.
; FUNCTION: MAIN 0x20938626
DrawLayer PROC
    mov     g_layerAltitudeHigh, di
    mov     edi, ImportTable.global.state
    test    [edi].GLOBAL.map_view, ALL_WORD_BITS
    je      placeTiles
    ret

placeTiles:
    ; Center the longitude on half a level 8 cell.
    add     cx, CELL_LONGITUDE SHR (FRACTION_BITS + 1)
    mov     WORD PTR g_layerLatitude, ax
    mov     WORD PTR g_layerLatitude[2], dx
    mov     WORD PTR g_layerLongitude, bx
    mov     WORD PTR g_layerLongitude[2], cx
    mov     g_layerAltitude, si
    cmp     bp, OVERCAST_DENSITY
    jae     drawOvercast

    ; The patch commands use half the density as their threshold.
    shr     bp, 1
    mov     g_halfDensity, bp
    mov     g_cloudLatitudeStep.whole, CELL_LONGITUDE
    mov     g_cloudLatitudeStep.fraction, 0
    CALL_MODULE utilities, UtilityLinkage, longitudeToMeters, \
                OFFSET g_cloudLatitudeStep, ADDR [edi].GLOBAL.plane0time.lla, OFFSET g_cloudLongitudeStep
    mov     ax, WORD PTR g_cloudLongitudeStep.whole
    mov     dx, WORD PTR g_cloudLongitudeStep.whole[2]
    mov     WORD PTR g_layerLatitudeStep, ax
    mov     WORD PTR g_layerLatitudeStep[2], dx

    ; Center the latitude on half the corresponding distance in meters.
    shr     dx, 1
    rcr     ax, 1
    add     WORD PTR g_layerLatitude, ax
    adc     WORD PTR g_layerLatitude[2], dx

    ; Draw the center, the four side neighbors and then the diagonals.
    DrawTile <add>, <adc>, 0, <add>, <adc>, 0
    DrawTile <add>, <adc>, g_layerLatitudeStep, <add>, <adc>, 0
    DrawTile <add>, <adc>, 0, <add>, <adc>, g_layerLongitudeStep
    DrawTile <sub>, <sbb>, g_layerLatitudeStep, <sub>, <sbb>, 0
    DrawTile <sub>, <sbb>, 0, <sub>, <sbb>, g_layerLongitudeStep
    DrawTile <add>, <adc>, g_layerLatitudeStep, <add>, <adc>, g_layerLongitudeStep
    DrawTile <sub>, <sbb>, g_layerLatitudeStep, <sub>, <sbb>, g_layerLongitudeStep
    DrawTile <add>, <adc>, g_layerLatitudeStep, <sub>, <sbb>, g_layerLongitudeStep
    DrawTile <sub>, <sbb>, g_layerLatitudeStep, <add>, <adc>, g_layerLongitudeStep
    ret
DrawLayer ENDP

; DX:AX and CX:BX give latitude in meters and longitude in BAM32.
; DI:SI gives altitude in meters. The shared overcast entry reloads DI.
; Clobbers EAX, ECX, EDX, EDI and scenery callback registers.
; FUNCTION: MAIN 0x20938966
DrawLayerTile PROC
    mov     WORD PTR g_layerPosition.lat.whole, ax
    mov     WORD PTR g_layerPosition.lat.whole[2], dx
    mov     WORD PTR g_layerPosition.lon.whole, bx
    mov     WORD PTR g_layerPosition.lon.whole[2], cx
    mov     WORD PTR g_layerPosition.alt.whole, si
    mov     WORD PTR g_layerPosition.alt.whole[2], di
    mov     edi, ImportTable.global.state
    mov     ax, WORD PTR [edi].GLOBAL.seed8_scale
    mov     WORD PTR layerTilePosition.metersPerUnit, ax
    mov     g_scenery, OFFSET g_layerTileScenery
    CALL_MODULE graphics3d, Graphics3DLinkage, runScenery, g_scenery
    ret

drawOvercast::
    mov     WORD PTR g_layerPosition.lat.whole, ax
    mov     WORD PTR g_layerPosition.lat.whole[2], dx
    mov     WORD PTR g_layerPosition.lon.whole, bx
    mov     WORD PTR g_layerPosition.lon.whole[2], cx
    mov     WORD PTR g_layerPosition.alt.whole, si

    ; DrawLayer jumps here instead of calling DrawLayerTile. DI now holds
    ; the low word of the state pointer. Recover the high altitude word.
    mov     di, g_layerAltitudeHigh
    mov     WORD PTR g_layerPosition.alt.whole[2], di
    mov     g_scenery, OFFSET g_overcastScenery
    CALL_MODULE graphics3d, Graphics3DLinkage, runScenery, g_scenery
    ret
DrawLayerTile ENDP
