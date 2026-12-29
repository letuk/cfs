; Handlers, sky and the drawing of the far layers.

; Register the frame and 1 Hz handlers and initialize the weather.
; EAX returns the random high word with status 8 in AX. Clobbers ECX, EDX.
; FUNCTION: MAIN 0x20936a10
InitializeEnvironment PROC USES ebx esi edi
    CALL_MODULE events, EventLinkage, addHandler, CHAIN_FRAME, OFFSET EnvironmentFrame
    CALL_MODULE events, EventLinkage, addHandler, CHAIN_1_HZ, OFFSET UpdateCloudSeeds
    call    UpdateCloudTextures
    CALL_MODULE utilities, UtilityLinkage, random
    mov     edi, ImportTable.global.state
    mov     [edi].GLOBAL.weather_deviation, ax
    mov     g_resetCumulus, 1

    ; The carry from random can take the branch to the same return.
    ; The block number in BX is discarded by the epilogue.
    mov     bx, CUMULUS_BLOCK
    mov     ax, ENVIRONMENT_READY
    jb      initialized

initialized:
    ret
InitializeEnvironment ENDP

; Remove both weather handlers. Clobbers EAX, ECX, EDX.
; FUNCTION: MAIN 0x20936ab0
ShutdownEnvironment PROC USES ebx esi edi
    CALL_MODULE events, EventLinkage, removeHandler, CHAIN_FRAME, OFFSET EnvironmentFrame
    CALL_MODULE events, EventLinkage, removeHandler, CHAIN_1_HZ, OFFSET UpdateCloudSeeds
    ret
ShutdownEnvironment ENDP

; Classify the view altitude in meters and draw the sky. Store the fraction
; of sunlight transmitted by the layers in unsigned Q16. Clobbers EAX, ECX, EDX, BP.
; FUNCTION: MAIN 0x20936b09
DrawSky PROC USES ebx esi edi
    mov     edi, ImportTable.global.state
    mov     [edi].GLOBAL.preferred_span, 0
    mov     [edi].GLOBAL.texture_flag, 0
    mov     g_cloudTransparency, ALL_WORD_BITS

    ; The weather gives the midpoint. Keep the high word of each base.
    mov     ax, [edi].GLOBAL.visual_cloud_1.altitude
    mov     bx, [edi].GLOBAL.visual_cloud_1.height
    shr     bx, 1
    sub     ax, bx
    mov     WORD PTR g_lowerCloud.alt.whole, ax
    mov     ax, [edi].GLOBAL.visual_cloud_2.altitude
    mov     bx, [edi].GLOBAL.visual_cloud_2.height
    shr     bx, 1
    sub     ax, bx
    mov     WORD PTR g_upperCloud.alt.whole, ax

    ; High quality uses finer detail outside the central bank range.
    ; The range runs from -1/16 turn inclusive to +1/16 exclusive.
    mov     g_skyDetail, NORMAL_DETAIL
    cmp     [edi].GLOBAL.image_quality, HIGH_QUALITY
    jne     chooseDetail
    mov     ax, WORD PTR [edi].GLOBAL.visual_time.pbh.bank[2]
    add     ax, BANK_LIMIT
    cmp     ax, 2 * BANK_LIMIT
    jb      chooseDetail
    mov     g_skyDetail, HIGH_DETAIL

chooseDetail:
    ; An inactive lower layer bypasses both layers.
    test    [edi].GLOBAL.visual_cloud_1.active, ALL_WORD_BITS
    je      clearAbove
    mov     bx, WORD PTR [edi].GLOBAL.visual_time.lla.alt.whole
    mov     g_viewAltitude, bx
    mov     bx, WORD PTR g_lowerCloud.alt.whole

    test    [edi].GLOBAL.visual_cloud_2.active, ALL_WORD_BITS
    jne     bothLayers
    cmp     g_viewAltitude, bx
    jge     checkLowerTop
    xor     bp, bp

lowerTransmission:
    mov     si, [edi].GLOBAL.visual_cloud_1.density
    not     si
    jmp     setRegion

checkLowerTop:
    add     bx, [edi].GLOBAL.visual_cloud_1.height
    cmp     g_viewAltitude, bx
    jg      clearAbove
    mov     bp, IN_LOWER_CLOUD
    jmp     lowerTransmission

bothLayers:
    xor     bp, bp
    cmp     g_viewAltitude, bx
    jge     checkGap

combinedTransmission:
    ; Below or inside the lower layer, multiply both clear fractions.
    mov     ax, [edi].GLOBAL.visual_cloud_1.density
    not     ax
    mov     dx, [edi].GLOBAL.visual_cloud_2.density
    not     dx
    mul     dx
    mov     si, dx
    jmp     setRegion

checkGap:
    inc     bp
    add     bx, [edi].GLOBAL.visual_cloud_1.height
    cmp     g_viewAltitude, bx
    jg      checkUpper
    jmp     combinedTransmission

checkUpper:
    inc     bp
    mov     bx, WORD PTR g_upperCloud.alt.whole
    cmp     g_viewAltitude, bx
    jge     checkUpperTop

upperTransmission:
    mov     si, [edi].GLOBAL.visual_cloud_2.density
    not     si
    jmp     setRegion

checkUpperTop:
    inc     bp
    add     bx, [edi].GLOBAL.visual_cloud_2.height
    cmp     g_viewAltitude, bx
    jle     upperTransmission

clearAbove:
    mov     bp, ABOVE_CLOUDS
    mov     si, ALL_WORD_BITS

setRegion:
    mov     [edi].GLOBAL.inside_clouds, bp
    mov     g_cloudTransparency, si
    call    DrawSkyScenery
    ret
DrawSky ENDP

; Selector 0 draws cumulus and checks contact. Selectors 1 and 2 draw the lower
; and upper planes from below. Selector 3 draws the upper plane from above.
; Larger selectors draw the lower plane from above. Clobbers EAX, ECX, EDX, BP.
; FUNCTION: MAIN 0x20936c79
DrawClouds PROC USES ebx esi edi, layer:DWORD
    LOCAL planeCommands:DWORD
    cmp     layer, UPPER_FROM_ABOVE
    ja      lowerAbove
    je      upperAbove
    cmp     layer, LOWER_FROM_BELOW
    je      lowerBelow
    ja      upperBelow
    mov     edi, ImportTable.global.state
    test    [edi].GLOBAL.map_view, ALL_WORD_BITS
    jne     finishFrame

    call    DrawCumulus
    call    UpdateCloudVisibility

finishFrame:
    mov     [edi].GLOBAL.texture_flag, 0
    ret

lowerBelow:
    mov     planeCommands, OFFSET g_lowerCloudsBelow

placeLower:
    PlaceCloudPlane g_lowerCloudView, g_lowerCloud

drawPlane:
    CALL_MODULE graphics3d, Graphics3DLinkage, drawScenery, planeCommands
    ret

upperBelow:
    mov     planeCommands, OFFSET g_upperCloudsBelow

placeUpper:
    PlaceCloudPlane g_upperCloudView, g_upperCloud
    jmp     drawPlane

lowerAbove:
    mov     planeCommands, OFFSET g_lowerCloudsAbove
    jmp     placeLower

upperAbove:
    mov     planeCommands, OFFSET g_upperCloudsAbove
    jmp     placeUpper
DrawClouds ENDP

; Advance clouds and daylight, then select the color table.
; The frame event supplies two unused DWORDs. Clobbers EAX, ECX, EDX.
; FUNCTION: MAIN 0x20936db5
EnvironmentFrame PROC USES ebx esi edi ebp, eventValue:DWORD, eventData:DWORD
    ; The second event value replaces the first. Neither is used.
    mov     eax, eventValue
    mov     eax, eventData

    call    AdvanceCloudTextures
    call    MoveCumulus
    mov     edi, ImportTable.global.state

    ; The saved AX discards the contact flags immediately.
    push    ax
    mov     ax, [edi].GLOBAL.inside_a_cloud
    pop     ax
    mov     edi, ImportTable.global.state
    mov     [edi].GLOBAL.clodb1, 0

    call    UpdateDaylight

    ALIGN_STACK
    PushWordSlot g_denseCloud
    CALL_LINK graphics2d, Graphics2DLinkage, selectColorTable
    RESTORE_STACK
    ret
EnvironmentFrame ENDP

; Rebuild textures when the high byte of density changes. Set the haze height
; in meters even with texturing disabled. Clobbers EAX, ECX, EDX.
; FUNCTION: MAIN 0x20936e25
UpdateCloudTextures PROC USES ebx esi edi ebp
    mov     edi, ImportTable.global.state
    test    [edi].GLOBAL.sky_textured, ALL_DWORD_BITS
    je      setHaze
    cmp     [edi].GLOBAL.visual_cloud_1.active, 0
    je      updateUpper
    mov     ax, [edi].GLOBAL.visual_cloud_1.density
    and     ax, DENSITY_MASK
    cmp     ax, g_cloudTexture.lower
    je      updateUpper
    push    eax
    mov     eax, LOWER_LAYER
    mov     bx, [edi].GLOBAL.visual_cloud_1.density
    call    GenerateCloudTexture
    pop     eax
    jb      updateUpper

    ; Cache only a successful write.
    mov     g_cloudTexture.lower, ax

updateUpper:
    ; A failed lower write leaves EDI on the pixels. The upper test and
    ; the haze store then use that buffer as GLOBAL.
    test    [edi].GLOBAL.visual_cloud_2.active, ALL_WORD_BITS
    je      setHaze
    mov     ax, [edi].GLOBAL.visual_cloud_2.density
    and     ax, DENSITY_MASK
    cmp     ax, g_cloudTexture.upper
    je      setHaze
    push    eax
    mov     ax, UPPER_LAYER
    mov     bx, [edi].GLOBAL.visual_cloud_2.density
    call    GenerateCloudTexture
    pop     eax
    jb      setHaze
    mov     g_cloudTexture.upper, ax

setHaze:
    xor     ax, ax
    cmp     [edi].GLOBAL.visual_cloud_1.active, 0
    je      storeHaze
    mov     ax, [edi].GLOBAL.visual_cloud_1.altitude
    cmp     [edi].GLOBAL.average_visib.visib, CLEAR_VISIBILITY
    jb      storeHaze
    cmp     ax, MAX_HAZE_HEIGHT
    jle     storeHaze
    mov     ax, MAX_HAZE_HEIGHT

storeHaze:
    mov     [edi].GLOBAL.haze_height, ax
    ret
UpdateCloudTextures ENDP

; Set up the horizon, ground and cloud planes for the current view.
; Clobbers EAX, ECX, EDX, EDI and the registers used by scenery callbacks.
; FUNCTION: MAIN 0x20936ee2
DrawSkyScenery PROC
    mov     groundColor.value, COLOR_GROUND
    mov     edi, ImportTable.global.state
    mov     g_skyMode, SKY_VIEW
    test    [edi].GLOBAL.map_view, ALL_WORD_BITS
    je      orientSky
    mov     ax, WORD PTR [edi].GLOBAL.gndcol
    mov     groundColor.value, ax
    mov     g_skyMode, SKY_MAP

orientSky:
    mov     edi, ImportTable.global.state
    mov     eax, [edi].GLOBAL.visual_time.pbh.heading
    mov     g_skyAttitude.heading, eax
    mov     g_skyAttitude.pitch, 0
    mov     g_skyAttitude.bank, 0
    xor     eax, eax
    mov     [edi].GLOBAL.visual_position.x, eax
    mov     [edi].GLOBAL.visual_position.y, eax
    mov     [edi].GLOBAL.visual_position.z, eax
    mov     [edi].GLOBAL.rbias, eax
    mov     ax, [edi].GLOBAL.xfrm_zoom_c
    mov     [edi].GLOBAL.xfrm_zoom, ax

    mov     g_scenery, OFFSET g_skyScenery
    CALL_MODULE graphics3d, Graphics3DLinkage, runScenery, g_scenery
    mov     edi, ImportTable.global.state
    test    [edi].GLOBAL.map_view, ALL_WORD_BITS
    jne     drawGround
    test    [edi].GLOBAL.generate_horizon, ALL_DWORD_BITS
    jne     chooseClouds

drawGround:
    mov     ax, WORD PTR [edi].GLOBAL.seed8_scale
    mov     WORD PTR groundPosition.metersPerUnit, ax
    mov     g_scenery, OFFSET g_groundScenery
    CALL_MODULE graphics3d, Graphics3DLinkage, drawScenery, g_scenery

chooseClouds:
    mov     g_scenery, OFFSET g_clearSkyScenery
    mov     edi, ImportTable.global.state
    cmp     [edi].GLOBAL.inside_clouds, IN_UPPER_CLOUD
    jae     drawSelected
    cmp     [edi].GLOBAL.inside_clouds, BELOW_CLOUDS
    jne     checkUpperLayer
    mov     g_scenery, OFFSET g_lowerCloudScenery
    test    [edi].GLOBAL.visual_cloud_2.active, ALL_WORD_BITS
    je      drawSelected

    ; Draw the distant layer first, then the lower layer over it.
    mov     g_scenery, OFFSET g_upperBehindLowerScenery
    CALL_MODULE graphics3d, Graphics3DLinkage, drawScenery, g_scenery
    mov     g_scenery, OFFSET g_lowerOverUpperScenery
    jmp     drawSelected

checkUpperLayer:
    test    [edi].GLOBAL.visual_cloud_2.active, ALL_WORD_BITS
    je      drawSelected
    mov     g_scenery, OFFSET g_upperCloudScenery

drawSelected:
    CALL_MODULE graphics3d, Graphics3DLinkage, drawScenery, g_scenery
    ret
DrawSkyScenery ENDP

; Draw the lower texture when close enough. Clear the texture flag.
; Clobbers EDI and the registers used by DrawCloudTexture.
; FUNCTION: MAIN 0x209370ab
DrawLowerCloudTexture PROC
    test    g_nearCloud.lower, ALL_WORD_BITS
    je      lowerDone
    mov     ax, LOWER_LAYER
    call    DrawCloudTexture

lowerDone:
    mov     edi, ImportTable.global.state
    mov     [edi].GLOBAL.texture_flag, 0
    ret
DrawLowerCloudTexture ENDP

; Draw the upper texture when close enough. Clear the texture flag.
; Clobbers EDI and the registers used by DrawCloudTexture.
; FUNCTION: MAIN 0x209370cf
DrawUpperCloudTexture PROC
    test    g_nearCloud.upper, ALL_WORD_BITS
    je      upperDone
    mov     ax, UPPER_LAYER
    call    DrawCloudTexture

upperDone:
    mov     edi, ImportTable.global.state
    mov     [edi].GLOBAL.texture_flag, 0
    ret
DrawUpperCloudTexture ENDP
