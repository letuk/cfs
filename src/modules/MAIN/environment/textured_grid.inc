; Drawing of the grid of a layer.

; Draw the 33 by 33 grid around the viewer. AX selects the lower or upper layer.
; Skip map views and missing textures. Clobber EAX, EBX, ECX, EDX, ESI, EDI and EBP.
; FUNCTION: MAIN 0x20939562
DrawCloudTexture PROC
    mov     edi, ImportTable.global.state
    test    [edi].GLOBAL.map_view, ALL_WORD_BITS
    je      sampleLayer

skipLayer:
    ret

sampleLayer:
    push    eax
    call    SetCloudThreshold
    pop     eax
    call    SampleCloud
    or      ah, ah
    je      skipLayer

    ; Use the unshifted cell for placement and the shifted cell for density.
    mov     g_textureCell.x, cl
    mov     g_textureCell.z, ch
    mov     g_textureCell.cell, bx
    mov     edi, ImportTable.global.state
    mov     eax, [edi].GLOBAL.txtr_seg
    CALL_MODULE graphics2d, Graphics2DLinkage, lockTexture, eax, 0, 0
    mov     g_textureMap, eax

    cmp     g_textureCloud, UPPER_LAYER
    je      upperLayer
    PrepareCloudGrid 0, visual_cloud_1, LOWER_CLOUD_SCALE
    jmp     placeGrid

upperLayer:
    PrepareCloudGrid SIZEOF CloudTextureOffset, visual_cloud_2, UPPER_CLOUD_SCALE

placeGrid:
    ; Advance the layer origin by the signed number of texture repeats.
    mov     ebx, g_textureOrigin
    movsx   eax, g_textureCell.latitude
    imul    g_cellLatitude.whole
    add     eax, [ebx].LATLONALT.lat.whole
    mov     g_texturePosition.lat.whole, eax
    mov     ax, [ebx].LATLONALT.lon.fraction
    mov     g_texturePosition.lon.fraction, ax
    mov     eax, [ebx].LATLONALT.lon.whole
    mov     g_texturePosition.lon.whole, eax

    ; Convert that spacing at the viewer's latitude to a longitude step.
    mov     edi, ImportTable.global.state
    lea     ebx, [edi].GLOBAL.visual_time.lla
    CALL_MODULE utilities, UtilityLinkage, metersToLongitude, \
                OFFSET g_cellLatitude, ebx, OFFSET g_cellLongitude

    ; Walk the signed longitude count in 48-bit steps.
    mov     ax, g_cellLongitude.fraction
    mov     cx, WORD PTR g_cellLongitude.whole
    mov     dx, WORD PTR g_cellLongitude.whole[2]
    mov     bx, g_textureCell.longitude
    or      bx, bx
    je      transformGrid
    js      subtractLongitude

addLongitude:
    add     g_texturePosition.lon.fraction, ax
    adc     WORD PTR g_texturePosition.lon.whole, cx
    adc     WORD PTR g_texturePosition.lon.whole[2], dx
    dec     bx
    jne     addLongitude
    jmp     transformGrid

subtractLongitude:
    sub     g_texturePosition.lon.fraction, ax
    sbb     WORD PTR g_texturePosition.lon.whole, cx
    sbb     WORD PTR g_texturePosition.lon.whole[2], dx
    inc     bx
    jne     subtractLongitude

transformGrid:
    xor     ax, ax
    mov     al, g_textureCell.x
    mov     gridOrigin.x, ax
    mov     al, g_textureCell.z
    mov     gridOrigin.z, ax

    ; Points 0 to 3 give the origin and the three transformed unit axes.
    ; If G3D rejects the position, the callback returns without updating
    ; the points. This code still reads them.
    CALL_MODULE graphics3d, Graphics3DLinkage, runScenery, OFFSET g_textureScenery
    mov     edi, ImportTable.global.state
    mov     ax, WORD PTR [edi].GLOBAL.visual_position.y[2]
    mov     g_viewHeight, ax
    CALL_MODULE graphics3d, Graphics3DLinkage, getVertices
    mov     esi, eax

    LoadPoint 0, eax, ebx, ecx
    GridStep 1, g_columnStep
    GridSpan g_columnSpan
    GridStep 3, g_rowStep
    GridSpan g_rowSpan
    GridStep 2, g_cellHeight

    ; Multiply the Q16 scale by the layer height in meters. Keep the
    ; complete unsigned product in EBX for the height vectors and limits.
    mov     ax, WORD PTR gridPosition.metersPerUnit
    mov     bx, g_textureHeight
    mul     bx
    shl     edx, FRACTION_BITS
    mov     dx, ax
    mov     ebx, edx

    ScaleHeight x
    ScaleHeight y
    ScaleHeight z

    ; Apply the same cuts to the unrotated thickness.
    mov     g_heightLimits[MAX_CLOUD_LEVEL * TYPE g_heightLimits], ebx
    mov     g_heightLimits[2 * TYPE g_heightLimits], ebx
    mov     g_heightLimits[TYPE g_heightLimits], ebx
    mov     g_heightLimits, ebx
    mov     eax, ebx
    SetHeightCuts g_heightLimits, g_heightLimits[TYPE g_heightLimits], \
                  g_heightLimits[2 * TYPE g_heightLimits]

    LoadPoint 4, edx, edi, ebp
    StoreVector g_layerOrigin, edx, edi, ebp

    ; Draw the two halves from their outer edges toward the viewer.
    ; Save the column count because both row passes use BP.
    mov     g_cellFaces.trailingColumn, 0
    mov     g_cellFaces.leadingColumn, 1
    mov     bp, GRID_RADIUS
    LoadVector eax, ecx, edx, g_layerOrigin
    SubtractVector eax, ecx, edx, g_columnSpan
    mov     bx, g_textureCell.cell
    sub     bl, GRID_RADIUS

forwardColumn:
    push    ebp
    call    DrawForwardRows
    call    DrawReverseRows
    AddVector eax, ecx, edx, g_columnStep
    inc     bl
    pop     ebp
    dec     bp
    jg      forwardColumn

    mov     g_cellFaces.trailingColumn, 1
    mov     g_cellFaces.leadingColumn, 0
    mov     bp, GRID_RADIUS
    LoadVector eax, ecx, edx, g_layerOrigin
    AddVector eax, ecx, edx, g_columnSpan
    mov     bx, g_textureCell.cell
    add     bl, GRID_RADIUS

reverseColumn:
    push    ebp
    call    DrawForwardRows
    call    DrawReverseRows
    SubtractVector eax, ecx, edx, g_columnStep
    dec     bl
    pop     ebp
    dec     bp
    jge     reverseColumn

    ; The null test only guards the unlock. The cell loop assumes a valid map.
    mov     eax, g_textureMap
    test    eax, eax
    je      done
    mov     edi, ImportTable.global.state
    CALL_MODULE graphics2d, Graphics2DLinkage, unlockTexture, [edi].GLOBAL.txtr_seg, 0
    mov     g_textureMap, 0

done:
    ret
DrawCloudTexture ENDP
